/* Run against M2libc; creates and removes a temporary file. */
#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>

int main(void)
{
	char* name = "stdio-buffered-position.tmp";
	FILE* f = fopen(name, "w");
	if(NULL == f) return 1;
	int i;
	for(i = 0; i < 10000; i = i + 1) fputc(i % 251, f);
	if(fclose(f) != 0) return 2;

	int fd = open(name, O_RDONLY, 0);
	if(fd < 0) return 3;
	if(lseek(fd, 37, SEEK_SET) != 37) return 4;
	f = fdopen(fd, "r");
	if(NULL == f) return 5;
	if(ftell(f) != 37 || lseek(fd, 0, SEEK_CUR) != 37) return 6;
	if(fgetc(f) != 37 || ftell(f) != 38) return 7;

	/* A failed end-relative seek must not move the descriptor to EOF.
	 * Read across the refill boundary to catch stale kernel positions. */
	int pos = lseek(fd, 0, SEEK_CUR);
	if(pos != 37 + BUFSIZ) return 8;
	int status = fseek(f, -10001, SEEK_END);
	if(status >= 0) return 9;
	if(lseek(fd, 0, SEEK_CUR) != pos || ftell(f) != 38) return 10;
	/* Subtracting the unread bytes directly would wrap on 32-bit. */
	status = fseek(f, -2147483647, SEEK_CUR);
	if(status >= 0 || ftell(f) != 38) return 23;
	for(i = 38; i <= pos; i = i + 1)
	{
		if(fgetc(f) != i % 251) return 11;
	}
	status = fseek(f, -2, SEEK_CUR);
	if(status < 0) return 12;
	if(fgetc(f) != (pos - 1) % 251) return 13;
	status = fseek(f, 4095, SEEK_SET);
	if(status < 0) return 14;
	if(fgetc(f) != 4095 % 251 || ftell(f) != 4096) return 15;
	status = fseek(f, -1, SEEK_END);
	if(status < 0) return 16;
	if(fgetc(f) != 9999 % 251 || fgetc(f) != EOF) return 17;
	status = fseek(f, -1, SEEK_SET);
	if(status >= 0 || fclose(f) != 0) return 18;

	fd = open(name, O_WRONLY, 0);
	if(fd < 0 || lseek(fd, 37, SEEK_SET) != 37) return 19;
	f = fdopen(fd, "w");
	if(NULL == f) return 20;
	if(ftell(f) != 37) return 21;
	fputc('X', f);
	if(ftell(f) != 38 || fclose(f) != 0) return 22;
	return unlink(name);
}
