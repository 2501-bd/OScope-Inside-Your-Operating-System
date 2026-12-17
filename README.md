# OScope - Operating Systems Concepts Simulator

## 1. Overview

OScope is a C-based educational simulation that demonstrates selected Operating Systems concepts through three operations:

1. Open a file
2. Save a file
3. Run an application

The program displays execution steps, CPU mode changes, registers, tables, and other internal state so that users can observe how the simulated OS handles each operation.

This is a user-level simulation. It does not execute real operating-system system calls or interact directly with hardware.

## 2. Requirements

- GCC compiler
- Terminal or command prompt
- C99 support

## 3. Files

| File | Description |
|---|---|
| `main.c` | Main menu and operation selection |
| `display.c` | Step display, input handling, and CPU mode display |
| `file_state.c` | Simulated directory, disk, file descriptors, and registers |
| `open_file.c` | File opening and reading simulation |
| `save_file.c` | File writing, kernel buffer, and disk interrupt simulation |
| `process_ops.c` | Process creation, scheduling, context switching, and execution |
| `oscope.h` | Shared declarations and constants |

## 4. Compilation

Compile the source files together using GCC:

```bash
gcc -Wall -Wextra -pedantic -std=c99 main.c display.c file_state.c open_file.c save_file.c process_ops.c -o oscope
```

If your source files are stored in a different folder, run the command from the folder containing the files or provide their correct paths.

## 5. Running

**On Linux or macOS:**

```bash
./oscope
```

**On Windows:**

```bash
oscope.exe
```

Follow the menu prompts to choose an operation:

- `1`: Open a file
- `2`: Save a file
- `3`: Run an application
- `0`: Quit

Choose step-by-step mode to pause after each step, or full execution mode to display all steps continuously.

## 6. Operations

### Open a File

Simulates directory lookup, read-permission checking, file descriptor allocation, and reading data into an application buffer.

### Save a File

Simulates validating a file descriptor, copying data into a kernel buffer, setting the dirty flag, and writing the buffered data to the simulated disk.

### Run an Application

Simulates loading a small application, creating a process and PCB, using a FIFO ready queue, performing a context switch, executing instructions, and terminating the process.

## 7. Simplifications

- All operating-system behaviour is simulated in C.
- The simulated directory contains three files.
- File permissions use a simplified read-access flag.
- Disk operations complete immediately in the simulation.
- Process scheduling uses a simple FIFO ready queue.
- State is reset between operations.

These simplifications are intended to make the selected OS concepts easier to observe and understand.

## 8. Testing

Test cases and their expected and observed results are provided separately in `Test_Cases.pdf`. Execution screenshots are provided in the `04_Execution_Screenshots` folder.

## 9. AI Usage

Refer to the accompanying AI usage declaration for details of AI assistance used during development.
