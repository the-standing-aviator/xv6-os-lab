#include "kernel/types.h"
#include "user/user.h"
#include "kernel/fcntl.h"

// 数字分隔符集合
const char *separators = " -\r\t\n./,";

static void
process_file(const char *filename)
{
    int fd;
    char buf[1];
    int current_num = 0;
    int in_number = 0;
    int valid_number = 0;
    int prev_is_sep = 1; // 文件开头视为分隔符

    if ((fd = open(filename, O_RDONLY)) < 0) {
        fprintf(2, "sixfive: cannot open %s\n", filename);
        return;
    }

    while (read(fd, buf, 1) == 1) {
        char c = buf[0];
        if (c >= '0' && c <= '9') {
            if (!in_number) {
                // 数字序列开头，有效性由前一个字符是否为分隔符决定
                valid_number = prev_is_sep;
                in_number = 1;
                current_num = c - '0';
            } else {
                current_num = current_num * 10 + (c - '0');
            }
            prev_is_sep = 0;
        } else {
            int cur_is_sep = (strchr(separators, c) != 0);
            if (in_number) {
                // 数字序列结束，仅当前字符是分隔符时才处理
                if (valid_number && cur_is_sep) {
                    if (current_num % 5 == 0 || current_num % 6 == 0) {
                        printf("%d\n", current_num);
                    }
                }
                in_number = 0;
                current_num = 0;
            }
            prev_is_sep = cur_is_sep;
        }
    }

    // 文件结尾视为分隔符，处理最后一个数字序列
    if (in_number && valid_number) {
        if (current_num % 5 == 0 || current_num % 6 == 0) {
            printf("%d\n", current_num);
        }
    }

    close(fd);
}

int
main(int argc, char *argv[])
{
    int i;

    if (argc < 2) {
        fprintf(2, "Usage: sixfive <file1> [file2 ...]\n");
        exit(1);
    }

    for (i = 1; i < argc; i++) {
        process_file(argv[i]);
    }

    exit(0);
}