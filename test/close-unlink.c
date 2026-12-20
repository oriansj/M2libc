/* Run against M2libc. The ARMv7 wrappers used the argument's address. */
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>

int main(void)
{
	char* name = "close-unlink.tmp";
	int fd = open(name, O_CREAT | O_WRONLY | O_TRUNC, 00600);
	if(fd < 0) return 1;
	if(close(fd) != 0) return 2;
	if(unlink(name) != 0) return 3;
	if(open(name, O_RDONLY, 0) >= 0) return 4;
	return 0;
}
