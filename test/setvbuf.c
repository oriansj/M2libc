/* Run against M2libc. Check buffering by observing the underlying fd. */
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>

int main(void)
{
	char* name = "setvbuf.tmp";
	char buf[4];
	char storage[8];
	char* data = storage;
	int fd = open(name, O_CREAT | O_WRONLY | O_TRUNC, 00600);
	if(fd < 0) return 1;
	FILE* f = fdopen(fd, "w");
	if(NULL == f) return 2;
	if(setvbuf(f, buf, _IOLBF, 4) != 0) return 3;
	if(setvbuf(f, NULL, 99, 4) == 0) return 4;
	fputc('a', f);
	if(lseek(fd, 0, SEEK_CUR) != 0) return 5;
	fputc('\n', f);
	if(lseek(fd, 0, SEEK_CUR) != 2) return 6;
	fputs("bcde", f);
	if(lseek(fd, 0, SEEK_CUR) != 6) return 7;
	fputc(255, f);
	if(fclose(f) != 0) return 8;

	fd = open(name, O_RDONLY, 0);
	if(fd < 0) return 9;
	f = fdopen(fd, "r");
	if(NULL == f) return 10;
	if(setvbuf(f, buf, _IOFBF, 3) != 0) return 11;
	if(fread(data, 0, 1, f) != 0 || fread(data, 1, 0, f) != 0) return 12;
	if(lseek(fd, 0, SEEK_CUR) != 0) return 13;
	if(fgetc(f) != 'a' || lseek(fd, 0, SEEK_CUR) != 3) return 14;
	if(ungetc('a', f) != 'a' || ftell(f) != 0) return 15;
	if(fread(data, 2, 4, f) != 3) return 16;
	if(data[0] != 'a' || data[1] != '\n' || data[2] != 'b') return 17;
	if(data[3] != 'c' || data[4] != 'd' || data[5] != 'e') return 18;
	if(ftell(f) != 7 || fgetc(f) != EOF) return 19;
	int status = fseek(f, -1, SEEK_END);
	if(status < 0) return 20;
	if(fgetc(f) != 255 || fgetc(f) != EOF) return 21;
	if(fclose(f) != 0) return 22;

	fd = open(name, O_RDONLY, 0);
	if(fd < 0) return 23;
	f = fdopen(fd, "r");
	if(NULL == f) return 24;
	setbuf(f, NULL);
	if(fgetc(f) != 'a' || lseek(fd, 0, SEEK_CUR) != 1) return 25;
	if(fclose(f) != 0) return 26;
	return unlink(name);
}
