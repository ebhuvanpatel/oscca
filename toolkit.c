#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

static volatile sig_atomic_t usr1_received = 0;
static volatile sig_atomic_t term_received = 0;

static void handle_sigusr1(int sig) {
    (void)sig;
    usr1_received = 1;
}

static void handle_sigterm(int sig) {
    (void)sig;
    term_received = 1;
}

static void print_demo_header(const char *syscall_name, const char *purpose) {
    printf("\n----------------------------------------\n");
    printf("System call: %s\n", syscall_name);
    printf("Purpose : %s\n", purpose);
    printf("Result  :\n");
}

/*
 * Reads a bounded integer menu choice using fgets() + strtol().
 * Returns the chosen integer in [min, max], -1 on invalid input, or -2 on EOF.
 */
static int read_menu_choice(const char *prompt, int min, int max) {
    char buf[64];
    char *endptr = NULL;
    long val = 0;

    printf("%s", prompt);
    fflush(stdout);

    if (fgets(buf, sizeof(buf), stdin) == NULL) {
        printf("\nEOF reached. Exiting.\n");
        return -2;
    }

    if (strchr(buf, '\n') == NULL) {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
        }
        printf("Input too long. Please enter a number between %d and %d.\n", min, max);
        return -1;
    }

    errno = 0;
    val = strtol(buf, &endptr, 10);
    if (endptr == buf) {
        printf("Invalid input. Please enter a number between %d and %d.\n", min, max);
        return -1;
    }

    while (*endptr == ' ' || *endptr == '\t') {
        endptr++;
    }
    if (*endptr != '\n' && *endptr != '\0') {
        printf("Invalid input. Please enter a number between %d and %d.\n", min, max);
        return -1;
    }

    if (errno == ERANGE || val < min || val > max) {
        printf("Choice out of range. Please enter a number between %d and %d.\n", min, max);
        return -1;
    }

    return (int)val;
}

static pid_t wait_for_child(int *status) {
    pid_t w;
    do {
        w = wait(status);
    } while (w < 0 && errno == EINTR);
    return w;
}

static void demo_fork(void) {
    print_demo_header(
        "fork(), getpid(), getppid(), wait()",
        "Create a child process and display parent/child PID relationships."
    );

    fflush(stdout);
    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        return;
    }

    if (pid == 0) {
        printf("[Child ] PID = %ld, Parent PID = %ld\n",
               (long)getpid(), (long)getppid());
        fflush(stdout);
        exit(0);
    } else {
        int status = 0;
        pid_t w = wait_for_child(&status);
        if (w < 0) {
            perror("wait");
            return;
        }
        printf("[Parent] PID = %ld, Child PID = %ld\n",
               (long)getpid(), (long)pid);
        if (WIFEXITED(status)) {
            printf("[Parent] Reaped child PID %ld (exit status = %d)\n",
                   (long)w, WEXITSTATUS(status));
        }
    }
}

static void demo_exec(void) {
    print_demo_header(
        "fork(), execlp(), wait()",
        "Replace child process image with 'ls -l' and collect its exit status."
    );

    fflush(stdout);
    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        return;
    }

    if (pid == 0) {
        execlp("ls", "ls", "-l", (char *)NULL);
        perror("execlp");
        _exit(127);
    } else {
        int status = 0;
        pid_t w = wait_for_child(&status);
        if (w < 0) {
            perror("wait");
            return;
        }
        if (WIFEXITED(status)) {
            printf("[Parent] Child PID %ld exited with status %d\n",
                   (long)w, WEXITSTATUS(status));
        } else if (WIFSIGNALED(status)) {
            printf("[Parent] Child PID %ld terminated by signal %d\n",
                   (long)w, WTERMSIG(status));
        }
    }
}

static void demo_exit(void) {
    print_demo_header(
        "fork(), exit(), wait()",
        "Terminate a child process with exit(7) and inspect the status in parent."
    );

    fflush(stdout);
    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        return;
    }

    if (pid == 0) {
        printf("[Child ] PID = %ld calling exit(7)\n", (long)getpid());
        fflush(stdout);
        exit(7);
    } else {
        int status = 0;
        pid_t w = wait_for_child(&status);
        if (w < 0) {
            perror("wait");
            return;
        }
        if (WIFEXITED(status)) {
            printf("[Parent] Collected child PID %ld with exit status %d\n",
                   (long)w, WEXITSTATUS(status));
        }
    }
}

static void menu_process_creation(void) {
    for (;;) {
        printf("\n--- 1. Process Creation ---\n");
        printf("1. fork()\n");
        printf("2. exec()\n");
        printf("3. exit()\n");
        printf("0. Back to Main Menu\n");

        int choice = read_menu_choice("Select an option (0-3): ", 0, 3);
        if (choice == -2 || choice == 0) {
            return;
        }
        if (choice == -1) {
            continue;
        }

        switch (choice) {
            case 1:
                demo_fork();
                break;
            case 2:
                demo_exec();
                break;
            case 3:
                demo_exit();
                break;
            default:
                break;
        }
    }
}

static void demo_open_write(void) {
    const char *filename = "sample.txt";
    const char *text = "Linux system call demonstration\n";

    print_demo_header(
        "open(), write(), close()",
        "Create/truncate 'sample.txt' (0644) and write 32 bytes in a loop."
    );

    int fd = open(filename, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) {
        perror("open");
        return;
    }
    printf("Opened '%s' with file descriptor: %d\n", filename, fd);

    size_t total = strlen(text);
    size_t written = 0;
    while (written < total) {
        ssize_t n = write(fd, text + written, total - written);
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            perror("write");
            close(fd);
            return;
        }
        written += (size_t)n;
    }

    printf("Bytes written to '%s': %zu\n", filename, written);

    if (close(fd) < 0) {
        perror("close");
    }
}

static void demo_open_read(void) {
    const char *filename = "sample.txt";
    char buf[256];

    print_demo_header(
        "open(), read(), close()",
        "Open 'sample.txt' read-only, read into a buffer, and display contents."
    );

    int fd = open(filename, O_RDONLY);
    if (fd < 0) {
        perror("open");
        return;
    }
    printf("Opened '%s' with file descriptor: %d\n", filename, fd);

    size_t total_read = 0;
    while (total_read < sizeof(buf) - 1) {
        ssize_t n = read(fd, buf + total_read, (sizeof(buf) - 1) - total_read);
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            perror("read");
            close(fd);
            return;
        }
        if (n == 0) {
            break;
        }
        total_read += (size_t)n;
    }
    buf[total_read] = '\0';

    printf("Bytes read: %zu\n", total_read);
    printf("Content   : %s", buf);
    if (total_read == 0 || buf[total_read - 1] != '\n') {
        printf("\n");
    }

    if (close(fd) < 0) {
        perror("close");
    }
}

static void demo_missing_file(void) {
    print_demo_header(
        "open()",
        "Attempt to open missing file 'no_such_file.txt' and report error via perror()."
    );

    int fd = open("no_such_file.txt", O_RDONLY);
    if (fd < 0) {
        perror("open");
    } else {
        printf("Unexpectedly opened 'no_such_file.txt' (fd = %d)\n", fd);
        close(fd);
    }
}

static void menu_file_operations(void) {
    for (;;) {
        printf("\n--- 2. File Operations ---\n");
        printf("1. open()+write()\n");
        printf("2. open()+read()\n");
        printf("3. Missing file error\n");
        printf("0. Back to Main Menu\n");

        int choice = read_menu_choice("Select an option (0-3): ", 0, 3);
        if (choice == -2 || choice == 0) {
            return;
        }
        if (choice == -1) {
            continue;
        }

        switch (choice) {
            case 1:
                demo_open_write();
                break;
            case 2:
                demo_open_read();
                break;
            case 3:
                demo_missing_file();
                break;
            default:
                break;
        }
    }
}

static void demo_process_sync(void) {
    int spawned = 0;

    print_demo_header(
        "fork(), sleep(), exit(), wait()",
        "Spawn 2 children that sleep(i) and exit(i), then collect both in parent."
    );

    for (int i = 1; i <= 2; i++) {
        fflush(stdout);
        pid_t pid = fork();
        if (pid < 0) {
            perror("fork");
            break;
        }
        if (pid == 0) {
            printf("[Child %d] PID = %ld sleeping for %d second(s)...\n",
                   i, (long)getpid(), i);
            fflush(stdout);
            sleep((unsigned int)i);
            exit(i);
        }
        printf("[Parent] Spawned child %d with PID %ld\n", i, (long)pid);
        spawned++;
    }

    for (int collected = 0; collected < spawned; collected++) {
        int status = 0;
        pid_t w = wait_for_child(&status);
        if (w < 0) {
            perror("wait");
            break;
        }
        if (WIFEXITED(status)) {
            printf("[Parent] Collected child PID %ld with exit status %d\n",
                   (long)w, WEXITSTATUS(status));
        } else if (WIFSIGNALED(status)) {
            printf("[Parent] Child PID %ld terminated by signal %d\n",
                   (long)w, WTERMSIG(status));
        }
    }
}

static void demo_signal_self(void) {
    struct sigaction sa;
    struct sigaction old_sa;

    print_demo_header(
        "sigaction(), kill(), getpid()",
        "Install a SIGUSR1 handler, send SIGUSR1 to self, and verify execution."
    );

    usr1_received = 0;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = handle_sigusr1;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;

    if (sigaction(SIGUSR1, &sa, &old_sa) < 0) {
        perror("sigaction");
        return;
    }

    if (kill(getpid(), SIGUSR1) < 0) {
        perror("kill");
        sigaction(SIGUSR1, &old_sa, NULL);
        return;
    }

    if (usr1_received) {
        printf("SIGUSR1 delivered to PID %ld; handler ran (flag = %d).\n",
               (long)getpid(), (int)usr1_received);
    } else {
        printf("SIGUSR1 handler was not triggered.\n");
    }

    if (sigaction(SIGUSR1, &old_sa, NULL) < 0) {
        perror("sigaction");
    }
}

static void demo_kill_child(void) {
    print_demo_header(
        "fork(), pause(), kill(), wait()",
        "Fork a child blocked in pause(), send SIGKILL (9), and verify termination."
    );

    fflush(stdout);
    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        return;
    }

    if (pid == 0) {
        for (;;) {
            pause();
        }
        _exit(0);
    } else {
        printf("[Parent] Spawned child PID %ld; sending SIGKILL...\n", (long)pid);
        if (kill(pid, SIGKILL) < 0) {
            perror("kill");
        }

        int status = 0;
        pid_t w = wait_for_child(&status);
        if (w < 0) {
            perror("wait");
            return;
        }
        if (WIFSIGNALED(status)) {
            printf("[Parent] Child PID %ld terminated by signal %d\n",
                   (long)w, WTERMSIG(status));
        } else if (WIFEXITED(status)) {
            printf("[Parent] Child PID %ld exited with status %d\n",
                   (long)w, WEXITSTATUS(status));
        }
    }
}

static void demo_sigterm(void) {
    struct sigaction sa;
    struct sigaction dfl;
    sigset_t block_mask;
    sigset_t orig_mask;

    print_demo_header(
        "sigaction(), kill(), wait(), exit()",
        "Catch SIGTERM in child to exit(0) gracefully, then restore SIG_DFL."
    );

    term_received = 0;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = handle_sigterm;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;

    if (sigaction(SIGTERM, &sa, NULL) < 0) {
        perror("sigaction");
        return;
    }

    /* Block SIGTERM across fork() so the child cannot miss the signal before sigsuspend(). */
    sigemptyset(&block_mask);
    sigaddset(&block_mask, SIGTERM);
    if (sigprocmask(SIG_BLOCK, &block_mask, &orig_mask) < 0) {
        perror("sigprocmask");
        goto restore_dfl;
    }

    fflush(stdout);
    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        sigprocmask(SIG_SETMASK, &orig_mask, NULL);
        goto restore_dfl;
    }

    if (pid == 0) {
        sigset_t wait_mask = orig_mask;
        sigdelset(&wait_mask, SIGTERM);
        printf("[Child ] PID = %ld waiting for SIGTERM...\n", (long)getpid());
        fflush(stdout);
        while (!term_received) {
            sigsuspend(&wait_mask);
        }
        printf("[Child ] PID = %ld caught SIGTERM; exiting with status 0.\n",
               (long)getpid());
        fflush(stdout);
        exit(0);
    } else {
        if (sigprocmask(SIG_SETMASK, &orig_mask, NULL) < 0) {
            perror("sigprocmask");
        }

        printf("[Parent] Sending SIGTERM to child PID %ld...\n", (long)pid);
        if (kill(pid, SIGTERM) < 0) {
            perror("kill");
        }

        int status = 0;
        pid_t w = wait_for_child(&status);
        if (w < 0) {
            perror("wait");
        } else if (WIFEXITED(status)) {
            printf("[Parent] Collected child PID %ld with exit status %d\n",
                   (long)w, WEXITSTATUS(status));
        } else if (WIFSIGNALED(status)) {
            printf("[Parent] Child PID %ld terminated by signal %d\n",
                   (long)w, WTERMSIG(status));
        }
    }

restore_dfl:
    memset(&dfl, 0, sizeof(dfl));
    dfl.sa_handler = SIG_DFL;
    sigemptyset(&dfl.sa_mask);
    if (sigaction(SIGTERM, &dfl, NULL) < 0) {
        perror("sigaction");
    }
}

static void menu_signal_handling(void) {
    for (;;) {
        printf("\n--- 4. Signal Handling ---\n");
        printf("1. Signal to self\n");
        printf("2. kill() a child\n");
        printf("3. SIGTERM\n");
        printf("0. Back to Main Menu\n");

        int choice = read_menu_choice("Select an option (0-3): ", 0, 3);
        if (choice == -2 || choice == 0) {
            return;
        }
        if (choice == -1) {
            continue;
        }

        switch (choice) {
            case 1:
                demo_signal_self();
                break;
            case 2:
                demo_kill_child();
                break;
            case 3:
                demo_sigterm();
                break;
            default:
                break;
        }
    }
}

int main(void) {
    for (;;) {
        printf("\n===== LINUX SYSTEM CALL TOOLKIT =====\n");
        printf("1. Process Creation\n");
        printf("2. File Operations\n");
        printf("3. Process Synchronization\n");
        printf("4. Signal Handling\n");
        printf("0. Exit\n");

        int choice = read_menu_choice("Enter your choice (0-4): ", 0, 4);
        if (choice == -2 || choice == 0) {
            printf("Exiting Linux System Call Toolkit.\n");
            break;
        }
        if (choice == -1) {
            continue;
        }

        switch (choice) {
            case 1:
                menu_process_creation();
                break;
            case 2:
                menu_file_operations();
                break;
            case 3:
                demo_process_sync();
                break;
            case 4:
                menu_signal_handling();
                break;
            default:
                break;
        }
    }

    return 0;
}
