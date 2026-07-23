// freestanding stubs: libc.a is compiled with -fstack-protector-strong
// but we have no runtime to provide these symbols
void *__stack_chk_guard = (void *)0xDEAD;
void __stack_chk_fail(void);

typedef long ssize_t;
typedef unsigned long size_t;
typedef int pid_t;
typedef long long off_t;

ssize_t read(int fd, void *buf, size_t count);
ssize_t write(int fd, const void *buf, size_t count);
void _exit(int status) __attribute__((noreturn));
pid_t fork(void);
int execve(const char *path, char *const argv[], char *const envp[]);
pid_t waitpid(pid_t pid, int *status, int options);
int chdir(const char *path);
int open(const char *path, int flags, ...);
int close(int fd);
int fcntl(int fd, int cmd, ...);
ssize_t getdirentries64(int fd, char *buf, ssize_t nbytes, off_t *basep);

size_t strlen(const char *s);
int strcmp(const char *a, const char *b);

void __stack_chk_fail(void) { _exit(99); }

#define O_RDONLY    0
#define O_DIRECTORY 0x00100000
#define F_GETPATH   50

#define DT_DIR  4
#define DT_LNK 10

struct darwin_dirent {
    unsigned long long d_ino;
    unsigned long long d_seekoff;
    unsigned short d_reclen;
    unsigned short d_namlen;
    unsigned char d_type;
    char d_name[1024];
};

static ssize_t readline(int fd, char *buf, size_t max) {
    size_t i = 0;
    while (i < max - 1) {
        char c;
        ssize_t n = read(fd, &c, 1);
        if (n <= 0) return i > 0 ? (ssize_t)i : -1;
        if (c == '\n') break;
        buf[i++] = c;
    }
    buf[i] = '\0';
    return (ssize_t)i;
}

static void puts_fd(int fd, const char *s) {
    write(fd, s, strlen(s));
}

static int parse_args(char *line, char **argv, int max) {
    int argc = 0;
    char *p = line;
    while (*p && argc < max - 1) {
        while (*p == ' ' || *p == '\t') p++;
        if (!*p) break;
        argv[argc++] = p;
        while (*p && *p != ' ' && *p != '\t') p++;
        if (*p) *p++ = '\0';
    }
    argv[argc] = (char *)0;
    return argc;
}

static void cmd_cd(int argc, char **argv) {
    const char *dir = argc > 1 ? argv[1] : "/";
    if (chdir(dir) < 0) {
        puts_fd(2, "cd: ");
        puts_fd(2, dir);
        puts_fd(2, ": no such directory\n");
    }
}

// naive pwd: uses fcntl(F_GETPATH) on "." instead of SYS___getcwd,
// which is missing from the macOS SDK syscall.h
static void cmd_pwd(void) {
    char buf[1024];
    int fd = open(".", O_RDONLY);
    if (fd < 0 || fcntl(fd, F_GETPATH, buf) < 0) {
        puts_fd(1, "???\n");
        if (fd >= 0) close(fd);
        return;
    }
    close(fd);
    puts_fd(1, buf);
    write(1, "\n", 1);
}

static void cmd_cat(int argc, char **argv) {
    if (argc < 2) {
        puts_fd(2, "usage: cat file...\n");
        return;
    }
    for (int i = 1; i < argc; i++) {
        int fd = open(argv[i], O_RDONLY);
        if (fd < 0) {
            puts_fd(2, "cat: ");
            puts_fd(2, argv[i]);
            puts_fd(2, ": cannot open\n");
            continue;
        }
        char buf[4096];
        ssize_t n;
        while ((n = read(fd, buf, sizeof(buf))) > 0)
            write(1, buf, n);
        close(fd);
    }
}

static void cmd_ls(int argc, char **argv) {
    const char *dir = argc > 1 ? argv[1] : ".";
    int fd = open(dir, O_RDONLY | O_DIRECTORY);
    if (fd < 0) {
        puts_fd(2, "ls: ");
        puts_fd(2, dir);
        puts_fd(2, ": cannot open\n");
        return;
    }
    char buf[4096];
    off_t basep = 0;
    ssize_t nbytes;
    while ((nbytes = getdirentries64(fd, buf, sizeof(buf), &basep)) > 0) {
        ssize_t off = 0;
        while (off < nbytes) {
            struct darwin_dirent *de = (struct darwin_dirent *)(buf + off);
            if (de->d_name[0] != '.') {
                if (de->d_type == DT_DIR)
                    puts_fd(1, "\033[1;34m");
                else if (de->d_type == DT_LNK)
                    puts_fd(1, "\033[1;36m");
                puts_fd(1, de->d_name);
                if (de->d_type == DT_DIR || de->d_type == DT_LNK)
                    puts_fd(1, "\033[0m");
                if (de->d_type == DT_DIR)
                    write(1, "/", 1);
                write(1, "\n", 1);
            }
            off += de->d_reclen;
        }
    }
    close(fd);
}

static void cmd_echo(int argc, char **argv) {
    for (int i = 1; i < argc; i++) {
        if (i > 1) write(1, " ", 1);
        puts_fd(1, argv[i]);
    }
    write(1, "\n", 1);
}

static void cmd_help(void) {
    puts_fd(1,
        "builtins: cd pwd ls cat echo help exit\n"
        "anything else runs via fork+execve\n"
    );
}

static void cmd_exec(int argc, char **argv) {
    pid_t pid = fork();
    if (pid < 0) {
        puts_fd(2, "fork failed\n");
        return;
    }
    if (pid == 0) {
        char *envp[] = {(char *)0};
        execve(argv[0], argv, envp);
        puts_fd(2, "exec: ");
        puts_fd(2, argv[0]);
        puts_fd(2, ": not found\n");
        _exit(127);
    }
    int status = 0;
    waitpid(pid, &status, 0);
}

void start(void) {
    char buf[512];

    puts_fd(1,
        "\n"
        "  ____                  _      \n"
        " |  _ \\  __ _ _ __ _ __ (_)_  __\n"
        " | | | |/ _` | '__| '_ \\| \\ \\/ /\n"
        " | |_| | (_| | |  | | | | |>  < \n"
        " |____/ \\__,_|_|  |_| |_|_/_/\\_\\\n"
        "\n"
    );

    for (;;) {
        puts_fd(1, "$ ");
        ssize_t n = readline(0, buf, sizeof(buf));
        if (n < 0) break;
        if (buf[0] == '\0') continue;

        char *argv[32];
        int argc = parse_args(buf, argv, 32);
        if (argc == 0) continue;

        if (strcmp(argv[0], "exit") == 0 || strcmp(argv[0], "q") == 0) {
            puts_fd(1, "bye\n");
            _exit(0);
        }
        if (strcmp(argv[0], "cd") == 0)    { cmd_cd(argc, argv); continue; }
        if (strcmp(argv[0], "pwd") == 0)   { cmd_pwd(); continue; }
        if (strcmp(argv[0], "ls") == 0)    { cmd_ls(argc, argv); continue; }
        if (strcmp(argv[0], "cat") == 0)   { cmd_cat(argc, argv); continue; }
        if (strcmp(argv[0], "echo") == 0)  { cmd_echo(argc, argv); continue; }
        if (strcmp(argv[0], "help") == 0)  { cmd_help(); continue; }

        cmd_exec(argc, argv);
    }

    _exit(0);
}
