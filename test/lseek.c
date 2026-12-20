/* Exercise the RISC-V32 _llseek wrapper without stdio buffering. */
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>

int main(void)
{
	char* name = "lseek.tmp";
	int fd = open(name, O_CREAT | O_WRONLY | O_TRUNC, 00600);
	if(fd < 0) return 1;
	if(write(fd, "abc", 3) != 3) return 2;
	/* Unlike -1, -2 and its sign extension have different bit patterns. */
	if(lseek(fd, -2, SEEK_END) != 1) return 3;
	if(lseek(fd, 2, SEEK_SET) != 2) return 4;
	if(lseek(fd, -1, SEEK_CUR) != 1) return 5;
	if(lseek(fd, -1, SEEK_SET) >= 0) return 6;
	if(lseek(fd, 0, SEEK_CUR) != 1) return 7;
#if __riscv && __riscv_xlen==32
	/* 3 + INT_MAX cannot be returned by M2libc's 32-bit lseek. */
	if(lseek(fd, 2147483647, SEEK_END) >= 0) return 8;
	if(lseek(fd, 0, SEEK_CUR) != 1) return 9;
#endif
	if(close(fd) != 0) return 10;
	return unlink(name);
}
