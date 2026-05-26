// Minimal static init — portable across aarch64-darwin and x86_64-darwin.
// Links against LLVM libc's read(), write(), and _exit().
// Implements a tiny serial echo shell: type a line, see it echoed back.
// Type "q" + enter to exit.

typedef long ssize_t;
typedef unsigned long size_t;

ssize_t read(int fd, void *buf, size_t count);
ssize_t write(int fd, const void *buf, size_t count);
void _exit(int status) __attribute__((noreturn));

static void puts_fd(int fd, const char *s) {
    const char *p = s;
    while (*p) p++;
    write(fd, s, p - s);
}

static int streq(const char *a, const char *b) {
    while (*a && *b && *a == *b) { a++; b++; }
    return *a == *b;
}

void start(void) {
    char buf[256];

    puts_fd(1, "LLVM libc init — read/write/_exit\n");
    puts_fd(1, "Type lines to echo. \"q\" to exit.\n");

    for (;;) {
        puts_fd(1, "> ");
        ssize_t n = read(0, buf, sizeof(buf) - 1);
        if (n <= 0)
            break;
        buf[n] = 0;

        // strip trailing newline for comparison
        if (n > 0 && buf[n - 1] == '\n')
            buf[n - 1] = 0;

        if (streq(buf, "q")) {
            puts_fd(1, "bye\n");
            _exit(0);
        }

        // echo back with newline
        if (n > 0 && buf[n - 1] == 0)
            buf[n - 1] = '\n';
        write(1, buf, n);
    }

    _exit(1);
}
