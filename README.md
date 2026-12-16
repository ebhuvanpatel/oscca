# Linux System Call Demonstration Toolkit

An interactive, menu-driven C program demonstrating core POSIX/Linux system calls across process management, file I/O, synchronization, and signal handling.

## Repository

`https://github.com/ebhuvanpatel/oscca.git`

## Platform Requirement

> **Note:** This project uses POSIX and Linux-specific system calls (`fork()`, `execlp()`, `wait()`, `open()`, `read()`, `write()`, `sigaction()`, `kill()`, `pause()`, `sigsuspend()`). It **requires a Linux environment** such as:
> - Native Linux (e.g., Ubuntu)
> - Windows Subsystem for Linux (WSL)
> - GitHub Codespaces

It will not compile or run natively on Windows (Win32/MSVC/MinGW) without WSL or a Linux container.

## Files

- `toolkit.c` — Menu-driven C implementation demonstrating Linux system calls
- `Makefile` — Build configuration (`gcc -Wall -Wextra`)
- `README.md` — Project overview and usage instructions
- `REPORT.md` — Structured 9-section academic project report template

## Features

1. **Process Creation**
   - `fork()` — Create a child process and display parent/child PIDs
   - `exec()` — Replace a child process image with `ls -l` via `execlp()`
   - `exit()` — Terminate a child with exit code `7` and reap it in the parent via `wait()`
2. **File Operations**
   - `open()` + `write()` — Create/truncate `sample.txt` (`0644`), write 32 bytes in a loop, and close
   - `open()` + `read()` — Open `sample.txt` read-only, read into a null-terminated buffer, and print byte count and contents
   - Missing file error — Attempt `open("no_such_file.txt", O_RDONLY)` and report `errno` via `perror()`
3. **Process Synchronization**
   - Spawn two child processes (`i = 1, 2`) that `sleep(i)` and `exit(i)`, collecting both exit statuses in the parent via `wait()`
4. **Signal Handling**
   - Signal to self — Register a `SIGUSR1` handler with `sigaction()`, deliver `kill(getpid(), SIGUSR1)`, and verify execution
   - `kill()` a child — Send `SIGKILL` (`9`) to a child blocked in `pause()` and verify signal termination
   - `SIGTERM` — Register a `SIGTERM` handler with `sigaction()`, signal a child to exit cleanly with status `0`, and restore `SIG_DFL`

## Build, Run, and Clean

```bash
# Build the binary (gcc -Wall -Wextra toolkit.c -o toolkit)
make

# Run directly
./toolkit

# Or build and run in one step
make run

# Remove compiled binary and generated sample.txt
make clean
```

## Reference

- [Operating-System-Lab3-System-Calls](https://github.com/WajahatAliBasharat073/Operating-System-Lab3-System-Calls)
