#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/fs.h"
#include "kernel/fcntl.h"
#include "kernel/param.h"

static char *target;
static int exec_mode = 0;
static char *exec_argv[MAXARG];
static int exec_argc = 0;

// 对单个文件执行指定命令
static void
exec_cmd(char *filepath)
{
    int pid;
    char *argv[MAXARG];
    int i;

    // 复制命令原有参数
    for (i = 0; i < exec_argc; i++) {
        argv[i] = exec_argv[i];
    }
    // 追加文件路径，argv必须以NULL结尾
    argv[exec_argc] = filepath;
    argv[exec_argc + 1] = 0;

    pid = fork();
    if (pid < 0) {
        fprintf(2, "find: fork failed\n");
        return;
    }

    if (pid == 0) {
        // 子进程：执行命令
        exec(argv[0], argv);
        fprintf(2, "find: exec %s failed\n", argv[0]);
        exit(1);
    } else {
        // 父进程：等待子进程结束，回收资源
        wait(0);
    }
}

static void
find(char *path)
{
    char buf[512];
    int fd;
    struct dirent de;
    struct stat st;

    if ((fd = open(path, O_RDONLY)) < 0) {
        fprintf(2, "find: cannot open %s\n", path);
        return;
    }

    if (fstat(fd, &st) < 0) {
        fprintf(2, "find: cannot stat %s\n", path);
        close(fd);
        return;
    }

    if (st.type != T_DIR) {
        close(fd);
        return;
    }

    while (read(fd, &de, sizeof(de)) == sizeof(de)) {
        if (de.inum == 0)
            continue;
        if (strcmp(de.name, ".") == 0 || strcmp(de.name, "..") == 0)
            continue;

        if (strlen(path) + 1 + strlen(de.name) + 1 > sizeof(buf)) {
            fprintf(2, "find: path too long\n");
            continue;
        }
        strcpy(buf, path);
        char *p = buf + strlen(buf);
        *p++ = '/';
        strcpy(p, de.name);

        if (stat(buf, &st) < 0) {
            fprintf(2, "find: cannot stat %s\n", buf);
            continue;
        }

        if (st.type == T_DIR) {
            find(buf);
        } else if (st.type == T_FILE) {
            if (strcmp(de.name, target) == 0) {
                if (exec_mode) {
                    exec_cmd(buf);
                } else {
                    printf("%s\n", buf);
                }
            }
        }
    }

    close(fd);
}

int
main(int argc, char *argv[])
{
    int i;

    if (argc < 3) {
        fprintf(2, "Usage: find <directory> <filename> [-exec cmd ...]\n");
        exit(1);
    }

    // 查找-exec参数位置
    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-exec") == 0) {
            break;
        }
    }

    if (i < argc) {
        exec_mode = 1;
        if (i != 3) {
            fprintf(2, "find: invalid arguments\n");
            exit(1);
        }
        target = argv[2];
        exec_argc = argc - i - 1;
        for (int j = 0; j < exec_argc; j++) {
            exec_argv[j] = argv[i + 1 + j];
        }
    } else {
        target = argv[2];
    }

    find(argv[1]);
    exit(0);
}