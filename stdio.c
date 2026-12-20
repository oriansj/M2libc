/* Copyright (C) 2016 Jeremiah Orians
 * This file is part of M2-Planet.
 *
 * M2-Planet is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * M2-Planet is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with M2-Planet.  If not, see <http://www.gnu.org/licenses/>.
 */

#include <stdarg.h>
#include <stddef.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdlib.h>

/* Required constants */
/* For file I/O*/
#define EOF 0xFFFFFFFF
#define BUFSIZ 0x1000

/* For lseek */
#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2

/* Required variables */
FILE* stdin;
FILE* stdout;
FILE* stderr;
FILE* __list;

/* Configure the buffer before the first I/O operation. Only buffers
 * allocated here belong to the stream. */
int setvbuf(FILE* stream, char* buffer, int mode, size_t size)
{
	if(mode == _IONBF)
	{
		buffer = NULL;
		size = 1;
	}
	else if((mode != _IOFBF) && (mode != _IOLBF)) return -1;
	if((size == 0) || (size > 2147483647)) return -1;

	int owned = (NULL == buffer);
	if(owned)
	{
		buffer = malloc(size);
		if(NULL == buffer) return -1;
	}
	if(stream->owns_buffer) free(stream->buffer);
	stream->buffer = buffer;
	stream->owns_buffer = owned;
	stream->capacity = size;
	stream->buffering = mode;
	return 0;
}

void setbuf(FILE* stream, char* buffer)
{
	if(NULL == buffer) setvbuf(stream, NULL, _IONBF, 0);
	else setvbuf(stream, buffer, _IOFBF, BUFSIZ);
}

void __init_io()
{
	__list = NULL;
	stdin = calloc(1, sizeof(FILE));
	stdin->fd = STDIN_FILENO;
	stdin->bufmode = O_RDONLY;
	setbuf(stdin, NULL);

	stdout = calloc(1, sizeof(FILE));
	stdout->fd = STDOUT_FILENO;
	stdout->bufmode = O_WRONLY;
	setvbuf(stdout, NULL, _IOLBF, 512);

	stderr = calloc(1, sizeof(FILE));
	stderr->fd = STDERR_FILENO;
	stderr->bufmode = O_WRONLY;
	setvbuf(stderr, NULL, _IOLBF, 512);
}


/* Flush all IO on exit */
int fflush(FILE* stream);
void __kill_io()
{
	fflush(NULL);
}

/* Standard C functions */
/* Getting */
int read(int fd, char* buf, unsigned count);
size_t fread(void* buffer, size_t size, size_t count, FILE* stream)
{
	if(0 == size || 0 == count) return 0;
	if(O_WRONLY == stream->bufmode) return 0;

	size_t n = size * count;
	if(n / size != count) return 0;
	char* p = buffer;
	size_t i = 0;
	while(i < n)
	{
		if(stream->bufpos == stream->buflen)
		{
			int len = stream->capacity;
			/* Do not read ahead into the next line. */
			if(stream->buffering == _IOLBF) len = 1;
			len = read(stream->fd, stream->buffer, len);
			if(len <= 0) break;
			stream->bufpos = 0;
			stream->buflen = len;
		}
		p[i] = stream->buffer[stream->bufpos];
		stream->bufpos = stream->bufpos + 1;
		i = i + 1;
	}
	return i / size;
}

int fgetc(FILE* f)
{
	char c;
	if(1 != fread(&c, 1, 1, f)) return EOF;
	return c & 0xFF;
}

int getchar()
{
	return fgetc(stdin);
}


char* fgets(char* str, int count, FILE* stream)
{
	int i = 0;
	int ch;
	if(count <= 0) return NULL;
	while(i < count - 1)
	{
		ch = fgetc(stream);
		if(EOF == ch) {
			/* Return null if EOF is first char read */
			if (i == 0) return NULL;
			break;
		}

		str[i] = ch;
		i = i + 1;

		if('\n' == ch) break;
	}

	str[i] = 0;
	return str;
}

/* Putting */
void fputc(char s, FILE* f)
{
	/* Only write on write buffers */
	if(O_RDONLY == f->bufmode) return;

	/* Add to buffer */
	f->buffer[f->bufpos] = s;
	f->bufpos = f->bufpos + 1;

	/* Flush if full or '\n' */
	if(f->bufpos == f->capacity) fflush(f);
	else if(('\n' == s) && (_IOLBF == f->buffering)) fflush(f);
}

size_t fwrite(void const* buffer, size_t size, size_t count, FILE* stream )
{
	long n = size * count;
	if(0 == n) return 0;

	char* p = buffer;
	int c;
	long i;
	for(i=0; i < n; i = i + 1)
	{
		c = p[i];
		fputc(c, stream);
	}

	return (i/size);
}

void putchar(char s)
{
	fputc(s, stdout);
}


int fputs(char const* str, FILE* stream)
{
	while(0 != str[0])
	{
		fputc(str[0], stream);
		str = str + 1;
	}
	return 0;
}


int puts(char const* str)
{
	fputs(str, stdout);
	fputc('\n', stdout);
	return 0;
}


int lseek(int fd, int offset, int whence);
int close(int fd);
/* File management */
FILE* fdopen(int fd, char const* mode)
{
	if(fd < 0) return NULL;
	FILE* fi = calloc(1, sizeof(FILE));
	if(NULL == fi) return NULL;
	if(setvbuf(fi, NULL, _IOFBF, BUFSIZ) != 0)
	{
		free(fi);
		return NULL;
	}

	fi->fd = fd;
	if('w' == mode[0] || 'a' == mode[0]) fi->bufmode = O_WRONLY;
	else fi->bufmode = O_RDONLY;

	fi->next = __list;
	if(NULL != __list) __list->prev = fi;
	__list = fi;
	return fi;
}

FILE* fopen(char const* filename, char const* mode)
{
	int f;
	if('w' == mode[0]) f = open(filename, O_WRONLY|O_CREAT|O_TRUNC, 00600);
	else if('a' == mode[0]) f = open(filename, O_WRONLY|O_CREAT|O_APPEND, 00600);
	else f = open(filename, 0, 0); /* Everything else is a read */
	if(f < 0) return NULL;

	FILE* fi = fdopen(f, mode);
	if(NULL == fi) close(f);
	return fi;
}


int write(int fd, char* buf, unsigned count);
int fflush(FILE* stream)
{
	/* A null pointer flushes every output stream (ISO C 7.21.5.2) */
	if(NULL == stream)
	{
		FILE* i;
		int ret;
		ret = 0;
		/* Skip a null stdout or stderr, which would recurse into this branch */
		if(NULL != stdout)
		{
			if(0 > fflush(stdout)) ret = EOF;
		}
		if(NULL != stderr)
		{
			if(0 > fflush(stderr)) ret = EOF;
		}

		/* Walk a copy so __list itself survives */
		i = __list;
		while(NULL != i)
		{
			if(0 > fflush(i)) ret = EOF;
			i = i->next;
		}
		return ret;
	}

	/* We only need to flush on writes */
	if(O_RDONLY == stream->bufmode) return 0;

	/* If nothing to flush */
	if(0 ==stream->bufpos) return 0;

	/* The actual flushing */
	int error = write(stream->fd, stream->buffer, stream->bufpos);

	stream->bufpos = 0;

	return error;
}


int fclose(FILE* stream)
{
	/* Deal with STDIN, STDOUT and STDERR */
	/* No close for you */
	if(2 >= stream->fd) return 0;

	/* We only need to flush on writes */
	if(O_WRONLY == stream->bufmode)
	{
		fflush(stream);
	}

	/* Need to keep the File Descriptor for a moment */
	int fd = stream->fd;

	/* Remove from __list */
	if(NULL != stream->prev) stream->prev->next = stream->next;
	if(NULL != stream->next) stream->next->prev = stream->prev;
	/* Deal with special case of first node in __list */
	if (__list == stream) __list = __list->next;

	/* Free up the buffer and struct used for FILE */
	if(stream->owns_buffer) free(stream->buffer);
	free(stream);

	/* Do the actual closing */
	return close(fd);
}


int unlink(char* filename);
/* File Removal */
int remove(char *pathname)
{
	return unlink(pathname);
}


/* File Positioning */
int ungetc(int ch, FILE* stream)
{
	/* Deal with STDIN, STDOUT and STDERR */
	/* No ungetc for you */
	if(2 >= stream->fd) return EOF;

	/* You can't unget on a write stream! */
	if(O_WRONLY == stream->bufmode) return EOF;

	/* Don't underflow */
	if(0 == stream->bufpos) return EOF;

	/* Don't let crap be shoved into read stream */
	if(stream->buffer[stream->bufpos - 1] != ch) return EOF;

	stream->bufpos = stream->bufpos - 1;

	return ch;
}


long ftell(FILE* stream)
{
	long pos = lseek(stream->fd, 0, SEEK_CUR);
	if(pos < 0) return -1;
	if(O_WRONLY == stream->bufmode) return pos + stream->bufpos;
	return pos - (stream->buflen - stream->bufpos);
}


int fseek(FILE* f, long offset, int whence)
{
	if((whence != SEEK_SET) && (whence != SEEK_CUR) && (whence != SEEK_END)) return -1;
	if(O_WRONLY == f->bufmode)
	{
		int status = fflush(f);
		if(status < 0) return -1;
	}
	else if(SEEK_CUR == whence)
	{
		/* The descriptor has already advanced past the unread bytes.
		 * For a negative offset, adding the logical position avoids
		 * underflow when subtracting the read-ahead from LONG_MIN. */
		if(offset < 0)
		{
			long here = ftell(f);
			if(here < 0) return -1;
			offset = here + offset;
			whence = SEEK_SET;
		}
		else offset = offset - (f->buflen - f->bufpos);
	}

	/* Pass SEEK_END directly to the kernel. Only discard buffered
	 * input after the descriptor has reached the requested position. */
	int pos = lseek(f->fd, offset, whence);
	if(pos < 0) return -1;
	f->bufpos = 0;
	f->buflen = 0;
	return pos;
}


void rewind(FILE* f)
{
	fseek(f, 0, SEEK_SET);
}

char* __unsigned_integer_to_string(unsigned int value, int base, int uppercase)
{
	static char buf[60];

	char* digits = "0123456789abcdef";
	if(uppercase)
	{
		digits = "0123456789ABCDEF";
	}

	char* ptr = buf + 59;
	*ptr = '\0';

	do
	{
		--ptr;
		*ptr = digits[value % base];
		value /= base;
	}
	while(value != 0);

	return ptr;
}

char* __integer_to_string(int value)
{
	static char buf[60];

	char* digits = "0123456789abcdef";

	char* ptr = buf + 59;
	*ptr = '\0';

	do
	{
		--ptr;
		*ptr = digits[value % 10];
		value /= 10;
	}
	while(value != 0);

	return ptr;
}

int __vsnprintf_string_offset;
va_list __vsnprintf_ap;
/* One line since M2-Mesoplanet doesn't support multi line macros */
#define INLINE_STRSCPY str_i = 0; while(str[str_i] != '\0' && output < n - 1) { s[output++] = str[str_i++]; }
int vsnprintf(char* s, size_t n, const char* format, va_list arg)
{
	int i = 0;
	int output = 0;
	int str_i;
	char* str;

	__vsnprintf_string_offset = 0;

	if(0 == n) return 0;
	while(format[i] != '\0' && output < n - 1)
	{
		if(format[i] == '%')
		{
			++i;

			if(format[i] == 's')
			{
				str = va_arg(arg, char*);
				INLINE_STRSCPY
			}
			else if(format[i] == 'u' || format[i] == 'x' || format[i] == 'X' || format[i] == 'o')
			{
				int uppercase = 0;
				int base = 10;
				if(format[i] == 'x')
				{
					base = 16;
				}
				else if(format[i] == 'X')
				{
					uppercase = 1;
					base = 16;
				}
				else if(format[i] == 'o')
				{
					base = 8;
				}

				unsigned int value = va_arg(arg, unsigned int);
				str = __unsigned_integer_to_string(value, base, uppercase);
				INLINE_STRSCPY
			}
			else if(format[i] == 'd' || format[i] == 'i')
			{
				int value = va_arg(arg, int);
				if(value < 0)
				{
					if(output < n - 1) s[output++] = '-';
					value = -value;
				}
				str = __integer_to_string(value);
				INLINE_STRSCPY
			}
			else if(format[i] == 'c')
			{
				char value = va_arg(arg, char);
				if(output < n - 1) s[output++] = value;
			}
			else if(format[i] == '%')
			{
				if(output < n - 1) s[output++] = '%';
			}

			++i;
		}
		else
		{
			if(output < n - 1) s[output++] = format[i];
			i = i + 1;
		}
	}

	__vsnprintf_string_offset = i;
	__vsnprintf_ap = arg;

	if(output < n)
	{
		/* Null terminator doesn't count */
		s[output] = '\0';
	}

	return output;
}
#undef INLINE_STRSCPY

#define PRINTF_BUFFER_SIZE 4096
/* Add one to always have a null terminator */
char printf_buf[PRINTF_BUFFER_SIZE + 1];
int vfprintf(FILE* stream, char* format, va_list arg)
{
	int output = 0;
	va_list ap = arg;

	do
	{
		output += vsnprintf(printf_buf, PRINTF_BUFFER_SIZE, format, ap);
		format += __vsnprintf_string_offset;
		ap = __vsnprintf_ap;
		fputs(printf_buf, stream);
	}
	while(__vsnprintf_string_offset != 0);

	return output;
}
#undef PRINTF_BUFFER_SIZE

int vsprintf(char* s, const char* format, va_list arg)
{
	/* M2-Planet doesn't handle large literals that well. */
	return vsnprintf(s, 2147483647, format, arg);
}

int sprintf(char* s, char* format, ...)
{
	va_list ap;
	va_start(ap, format);
	return vsprintf(s, format, ap);
}

int fprintf(FILE* stream, char* format, ...)
{
	va_list ap;
	va_start(ap, format);
	return vfprintf(stream, format, ap);
}

int printf(char* format, ...)
{
	va_list ap;
	va_start(ap, format);
	return vfprintf(stdout, format, ap);
}

int vprintf(const char * format, va_list arg)
{
	return vfprintf(stdout, format, arg);
}

int snprintf(char* s, size_t n, const char* format, ...)
{
	va_list ap;
	va_start(ap, format);
	return vsnprintf(s, n, format, ap);
}
