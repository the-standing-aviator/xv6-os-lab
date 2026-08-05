#include "kernel/types.h"
#include "kernel/fcntl.h"
#include "user/user.h"
#include "kernel/riscv.h"

int
main(int argc, char *argv[])
{
    // 分配大量内存，确保拿到 secret 进程释放的物理页
    int npages = 128;
    char *mem = sbrk(npages * PGSIZE);

    // 在分配的内存中搜索 "This may help." 标记
    // secret 进程在 data[0] 处写入了这个标记，密钥在 data[16] 处
    for (char *p = mem; p < mem + npages * PGSIZE - 30; p++) {
        if (p[0] == 'T' && p[1] == 'h' && p[2] == 'i' && p[3] == 's' &&
            p[4] == ' ' && p[5] == 'm' && p[6] == 'a' && p[7] == 'y' &&
            p[8] == ' ' && p[9] == 'h' && p[10] == 'e' && p[11] == 'l' &&
            p[12] == 'p' && p[13] == '.') {
            // 密钥在标记后 16 字节处，输出 8 字节到标准错误
            write(2, p + 16, 8);
            exit(0);
        }
    }

    exit(0);
}