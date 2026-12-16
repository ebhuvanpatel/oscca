# Linux System Call Demonstration Toolkit — Project Report

**Course:** Operating Systems (`1BCS304` CCA)  
**Repository:** `https://github.com/ebhuvanpatel/oscca.git`  
**Guide:** Prof. Annapareddy Haarika  

### Team Members

| Sl. No. | Name | USN |
| :--- | :--- | :--- |
| 1 | Shreevatsan | `[USN Placeholder]` |
| 2 | Yashas | `[USN Placeholder]` |
| 3 | Bhuvan Patel | `[USN Placeholder]` |
| 4 | Mohul Girish | `[USN Placeholder]` |

---

## 1. Abstract

This project presents the **Linux System Call Demonstration Toolkit**, an interactive menu-driven C application built to illustrate fundamental operating system services exposed by the Linux kernel through the POSIX API. Modern user-space programs rely on system calls to transition safely from user mode to kernel mode for privileged operations such as process creation, file input/output, process synchronization, and asynchronous signal delivery. The toolkit organizes ten focused demonstrations across four functional categories: Process Creation (`fork()`, `execlp()`, `exit()`), File Operations (`open()`, `write()`, `read()`, `close()`, and `perror()` error reporting), Process Synchronization (`wait()` across multiple timed child processes), and Signal Handling (`sigaction()`, `kill()`, `pause()`, `SIGUSR1`, `SIGKILL`, `SIGTERM`). Implemented in standard POSIX C (`_POSIX_C_SOURCE 200809L`) with strict input validation and zero-warning compilation under `gcc -Wall -Wextra`, the toolkit serves as a practical educational utility for observing kernel-level process lifecycles, file descriptors, exit codes, and signal semantics in a Linux environment.

---

## 2. Introduction

An operating system acts as an intermediary between user applications and hardware resources. To preserve system stability and security, user processes execute in unprivileged user mode and cannot directly access hardware devices, kernel memory, or process scheduling tables. Instead, programs invoke **system calls**—controlled entry points into the kernel—to request services such as creating processes, managing files, synchronizing execution, and handling signals.

In Linux and POSIX-compliant operating systems, system calls are typically accessed through C library (`libc`) wrappers declared in headers such as `<unistd.h>`, `<fcntl.h>`, `<sys/wait.h>`, and `<signal.h>`. Understanding how these primitives behave in practice—such as how `fork()` duplicates an address space, how `exec()` replaces a process image, how file descriptors track open files, how `wait()` prevents zombie processes, and how `sigaction()` safely handles asynchronous signals—is essential for systems programming and Operating Systems coursework.

This project consolidates these core concepts into a single, reproducible C toolkit (`toolkit.c`) accompanied by a `Makefile` for automated compilation and cleanup.

---

## 3. Problem Statement

Students learning Operating Systems concepts often encounter system calls as isolated textbook definitions or fragmented single-file snippets without a unified interface, consistent error handling, or clear runtime diagnostics. Specifically:

1. **Fragmented Demonstrations:** Separate small programs make it cumbersome to compare related system calls (e.g., `fork()` vs. `execlp()`, graceful `SIGTERM` vs. forced `SIGKILL`).
2. **Lack of Structured Diagnostics:** Minimal classroom examples frequently omit `fflush(stdout)` before `fork()`, neglect partial `write()`/`read()` loops, skip `wait()` reaping, or fail to show exact `errno` error messages.
3. **Unsafe Input Handling:** Simple `scanf()` menus in C often enter infinite loops on non-numeric input.

**Objective:** Design and implement a clean, menu-driven Linux System Call Demonstration Toolkit in POSIX C that compiles cleanly without warnings (`gcc -Wall -Wextra`), demonstrates all major process, file, synchronization, and signal system calls with clear `System call / Purpose / Result` output, and handles invalid user input safely.

---

## 4. System Requirements

### 4.1 Hardware Requirements
- Standard x86_64 or ARM64 computer (or cloud VM / Codespace container)
- Minimum 512 MB RAM and 50 MB free disk space

### 4.2 Software Requirements
- **Operating System:** Linux (e.g., Ubuntu 22.04/24.04), Windows Subsystem for Linux (WSL), or GitHub Codespaces
- **Compiler:** GCC (`gcc`) supporting C99/C11 and `_POSIX_C_SOURCE 200809L`
- **Build Tool:** GNU `make`
- **Standard Headers:** `<fcntl.h>`, `<signal.h>`, `<stdio.h>`, `<stdlib.h>`, `<string.h>`, `<sys/types.h>`, `<sys/wait.h>`, `<unistd.h>`, `<errno.h>`

---

## 5. Implementation

The project consists of four root files (`toolkit.c`, `Makefile`, `README.md`, `REPORT.md`).

### 5.1 Architecture and Input Handling
- **Feature Test Macro:** `#define _POSIX_C_SOURCE 200809L` is placed at the top of `toolkit.c` to enable POSIX.1-2008 interfaces (`sigaction()`, `sigprocmask()`, `sigsuspend()`, `kill()`).
- **Safe Menu Input:** `read_menu_choice()` reads lines via `fgets()` and parses integers with `strtol()`, discarding oversized lines and rejecting non-numeric or out-of-range inputs without entering an infinite loop. EOF (`Ctrl+D`) exits cleanly.
- **Consistent Output Format:** Every demonstration calls `print_demo_header()` to print `System call:`, `Purpose :`, and `Result  :` blocks.

### 5.2 Module Breakdown
1. **Process Creation (`menu_process_creation`)**
   - `demo_fork()`: Flushes `stdout`, calls `fork()`, prints child PID/PPID in the child before calling `exit(0)`, and reaps the child via `wait()` in the parent while printing parent PID and child PID.
   - `demo_exec()`: Forks a child that invokes `execlp("ls", "ls", "-l", (char *)NULL)` (`_exit(127)` on failure), while the parent waits and reports the exit status.
   - `demo_exit()`: Forks a child that prints its PID and calls `exit(7)`, while the parent inspects `WIFEXITED(status)` and `WEXITSTATUS(status)` to print `7`.
2. **File Operations (`menu_file_operations`)**
   - `demo_open_write()`: Opens/creates/truncates `sample.txt` with mode `0644`, prints the assigned file descriptor, writes `"Linux system call demonstration\n"` (32 bytes) in a `write()` loop handling `EINTR`, prints the total bytes written, and closes the descriptor.
   - `demo_open_read()`: Opens `sample.txt` with `O_RDONLY`, prints the file descriptor, reads into a null-terminated buffer, displays the byte count and content, and calls `close()`.
   - `demo_missing_file()`: Attempts `open("no_such_file.txt", O_RDONLY)` and invokes `perror("open")` to display the kernel error string.
3. **Process Synchronization (`demo_process_sync`)**
   - Spawns two children in a loop (`i = 1, 2`) where each child executes `sleep(i)` and `exit(i)`. The parent calls `wait()` twice to collect both children and prints each child's PID and exit status (`1` and `2`).
4. **Signal Handling (`menu_signal_handling`)**
   - `demo_signal_self()`: Installs a `SIGUSR1` handler using `sigaction()` and a `volatile sig_atomic_t` flag, sends `kill(getpid(), SIGUSR1)`, verifies the flag was set, and restores the previous handler.
   - `demo_kill_child()`: Forks a child running `for (;;) pause();`, sends `kill(pid, SIGKILL)`, reaps the child with `wait()`, and verifies `WIFSIGNALED(status)` / `WTERMSIG(status) == 9`.
   - `demo_sigterm()`: Installs a `SIGTERM` handler via `sigaction()`, blocks `SIGTERM` across `fork()` to prevent a missed-signal race, waits in the child via `sigsuspend()` until the flag is set before calling `exit(0)`, sends `kill(pid, SIGTERM)` from the parent, verifies exit status `0`, and restores `SIG_DFL`.

---

## 6. Testing and Results

All 12 test cases below should be executed inside a Linux environment (such as GitHub Codespaces or Ubuntu/WSL) after building with `make`.

### 6.1 Test Cases Table (T01 – T12)

| Test ID | Menu Path / Action | System Calls Tested | Expected Result | Actual Result | Status |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **T01** | `1 -> 1` (`fork()`) | `fork()`, `getpid()`, `getppid()`, `wait()` | Child prints its PID & PPID and exits `0`; parent prints its PID, child PID, and reaps child with status `0`. | `[Pending execution]` | `[Pending]` |
| **T02** | `1 -> 2` (`exec()`) | `fork()`, `execlp()`, `wait()` | Child lists current directory via `ls -l`; parent collects child exit status `0`. | `[Pending execution]` | `[Pending]` |
| **T03** | `1 -> 3` (`exit()`) | `fork()`, `exit()`, `wait()` | Child prints PID and calls `exit(7)`; parent prints collected exit status `7`. | `[Pending execution]` | `[Pending]` |
| **T04** | `2 -> 1` (`open()+write()`) | `open()`, `write()`, `close()` | Creates/truncates `sample.txt` (`0644`), prints fd, writes `32` bytes, and closes cleanly. | `[Pending execution]` | `[Pending]` |
| **T05** | `2 -> 2` (`open()+read()`) | `open()`, `read()`, `close()` | Opens `sample.txt`, prints fd, reads `32` bytes, and prints `"Linux system call demonstration"`. | `[Pending execution]` | `[Pending]` |
| **T06** | `2 -> 3` (Missing file) | `open()`, `perror()` | Fails to open `no_such_file.txt` and prints `open: No such file or directory`. | `[Pending execution]` | `[Pending]` |
| **T07** | `3` (Process Sync) | `fork()`, `sleep()`, `exit()`, `wait()` | Spawns 2 children (`sleep(1)`/`exit(1)` and `sleep(2)`/`exit(2)`); parent collects both with exit statuses `1` and `2`. | `[Pending execution]` | `[Pending]` |
| **T08** | `4 -> 1` (Signal to self) | `sigaction()`, `kill()`, `getpid()` | Installs `SIGUSR1` handler, sends signal to self, confirms flag set (`1`). | `[Pending execution]` | `[Pending]` |
| **T09** | `4 -> 2` (`kill()` a child) | `fork()`, `pause()`, `kill()`, `wait()` | Sends `SIGKILL` to paused child; parent reports termination by signal `9`. | `[Pending execution]` | `[Pending]` |
| **T10** | `4 -> 3` (`SIGTERM`) | `sigaction()`, `kill()`, `sigsuspend()`, `wait()` | Child catches `SIGTERM` and exits `0`; parent collects status `0` and restores `SIG_DFL`. | `[Pending execution]` | `[Pending]` |
| **T11** | Enter `"abc"` or `"99"` at menu | `fgets()`, `strtol()` | Prints invalid input / out-of-range message and re-prompts cleanly without infinite loop. | `[Pending execution]` | `[Pending]` |
| **T12** | `0` (Exit) & `make clean` | `return 0` / `rm -f` | Program exits cleanly; `make clean` removes `toolkit` and `sample.txt`. | `[Pending execution]` | `[Pending]` |

### 6.2 Terminal Output Captures

> **Instructions:** Run the compiled program in GitHub Codespaces or a Linux terminal and paste the actual captured outputs below.

#### Compilation (`make`)
```text
[TODO: Paste actual terminal output of `make` here]
```

#### Process Creation & Synchronization (T01 – T03, T07)
```text
[TODO: Paste actual terminal output for Process Creation and Synchronization here]
```

#### File Operations (T04 – T06)
```text
[TODO: Paste actual terminal output for File Operations here]
```

#### Signal Handling & Input Validation (T08 – T12)
```text
[TODO: Paste actual terminal output for Signal Handling and Invalid Input here]
```

### 6.3 Screenshots

- `[TODO: Insert Screenshot 1 — Compilation and Main Menu]`
- `[TODO: Insert Screenshot 2 — Process Creation and Synchronization Output]`
- `[TODO: Insert Screenshot 3 — File Operations Output]`
- `[TODO: Insert Screenshot 4 — Signal Handling Output]`

---

## 7. Discussion

Implementing all four system call domains in a single interactive program highlights several practical nuances of POSIX programming:

1. **Buffer Flushing Across `fork()`:** Standard I/O (`stdio`) buffers output in user space. Without calling `fflush(stdout)` prior to `fork()`, buffered lines in the parent would be duplicated into the child's address space and printed twice.
2. **Zombie Prevention:** Every `fork()` call in the toolkit is paired with `wait()` (handling `EINTR`), ensuring terminated children are reaped promptly and never remain as zombie processes.
3. **Partial I/O & `EINTR` Resilience:** `write()` and `read()` are wrapped in loops that advance byte offsets and retry on `EINTR`, reflecting production-grade POSIX file I/O practices.
4. **Signal Safety:** Signal handlers only modify `volatile sig_atomic_t` flags rather than calling non-async-signal-safe functions like `printf()`. Furthermore, blocking `SIGTERM` across `fork()` and waiting with `sigsuspend()` prevents the classic race condition where a signal arrives between checking the flag and entering `pause()`.
5. **Input Robustness:** Replacing `scanf()` with `fgets()` and `strtol()` eliminates leftover newline/buffer issues and prevents infinite loops on malformed input.

---

## 8. Conclusion and Future Scope

### Conclusion
The **Linux System Call Demonstration Toolkit** successfully provides a structured, warning-free, interactive C application covering process creation, file manipulation, multi-child synchronization, and signal handling. Each demonstration clearly presents the system call invoked, its purpose, and observed kernel-level results, making it an effective hands-on companion for Operating Systems coursework (`1BCS304`).

### Future Scope
- **Inter-Process Communication (IPC):** Add demonstrations for anonymous pipes (`pipe()`), named pipes (`mkfifo()`), shared memory (`shm_open()`, `mmap()`), and message queues.
- **Multithreading Synchronization:** Extend the toolkit with POSIX threads (`pthread_create()`, `pthread_join()`), mutexes, and semaphores.
- **Memory & Directory System Calls:** Demonstrate `brk()`/`sbrk()`, `mmap()`, `stat()`, and `opendir()`/`readdir()`.
- **Automated Test Script:** Add a non-interactive shell test harness (`make test`) to validate all menu paths automatically in CI.

---

## 9. References

1. Operating System Lab 3 — System Calls Reference Repository: https://github.com/WajahatAliBasharat073/Operating-System-Lab3-System-Calls
2. Project Repository: https://github.com/ebhuvanpatel/oscca.git
3. Kerrisk, Michael. *The Linux Programming Interface: A Linux and UNIX System Programming Handbook*. No Starch Press, 2010.
4. Silberschatz, Abraham, Peter B. Galvin, and Greg Gagne. *Operating System Concepts* (10th ed.). Wiley, 2018.
5. IEEE Std 1003.1-2008 (POSIX.1-2008) / Linux `man-pages` (`fork(2)`, `execve(2)`, `wait(2)`, `open(2)`, `read(2)`, `write(2)`, `sigaction(2)`, `kill(2)`, `sigsuspend(2)`).
