// open_file.c - the operation "Open a file".

#include <stdio.h>
#include <string.h>
#include "oscope.h"

static void open_fails(const char *reason, const char *error_name) {
    int before[4];
    char what[400];

    copy_registers(before);
    reg[0] = -1;
    change_mode("USER");
    snprintf(what, 400, "open() fails because %s The OS puts -1 in R0 (the return value) and records the error %s. The CPU switches back to user mode.", reason, error_name);
    begin_step("open() returns an error", what);
    print_section("INTERNAL STATE");
    print_registers(before);
    print_fd_table(-1);
    print_section("WHAT CHANGED");
    show_register_changes(before);
    show_mode_change();
    printf("  File descriptor table    no change (nothing was allocated)\n");
    show_why("A failed system call does not crash anything. The OS simply returns -1 and an error code, and the program decides what to do next.");
    end_step();
}

void open_file(void) {
    char wanted[16], code[80], what[400];
    char app_buffer[BUFFER_SIZE + 1] = "", before_buffer[BUFFER_SIZE + 1] = "";
    char before_name[16], before_mode[8], before_offset[8], after_offset[8];
    int before[4], found = -1, compared = 0, allowed, fd = 0;

    printf("\nFile to open (try notes.txt, secret.cfg or missing.txt; Enter = notes.txt): ");
    read_line(wanted, 16);
    if (wanted[0] == '\0') strcpy(wanted, "notes.txt");

    reset_state();
    start_operation("OPEN A FILE",
        "one flat directory, one disk block per file, a descriptor table with 6 entries. Real systems are more complex.");

    snprintf(code, 80, "fd = open(\"%s\", O_RDONLY);", wanted);
    copy_registers(before);
    begin_step("Program calls open()",
        "The program wants to read a file, so it calls open(). The call has two arguments: the name of the file and a flag that says how the file will be used.");
    print_section("INTERNAL STATE");
    printf("  Code being run: %s\n", code);
    printf("  Arguments:  path  = \"%s\"   (the name of the file)\n", wanted);
    printf("              flags = O_RDONLY  (open for reading only)\n");
    print_registers(before);
    print_section("WHAT CHANGED");
    printf("  Nothing yet. The request exists only inside the program.\n");
    show_why("A program cannot use the disk by itself. It must ask the operating system, and the way to ask is a system call.");
    end_step();

    copy_registers(before);
    reg[0] = 2;      
    reg[1] = 200; 
    reg[2] = 0;   
    change_mode("KERNEL");
    begin_step("System call: enter the kernel",
        "The SYSCALL instruction runs. The system call number goes into R0, the address of the file name goes into R1, and the opening flags (O_RDONLY) go into R2. The CPU switches from user mode to kernel mode and jumps into the OS.");    print_section("INTERNAL STATE");
    print_registers(before);
    print_section("WHAT CHANGED");
    show_register_changes(before);
    show_mode_change();
    show_why("A program is never allowed to run kernel code directly. A system call is the one controlled door into the kernel, and the CPU changes mode when it passes through.");
    end_step();

    for (int i = 0; i < NUM_FILES; i++) {
        compared++;
        if (strcmp(file_name[i], wanted) == 0) { found = i; break; }
    }
    if (found >= 0)
        snprintf(what, 400, "The OS compares \"%s\" with the directory entries one by one. It matches row %d after %d comparison(s).", wanted, found, compared);
    else
        snprintf(what, 400, "The OS compares \"%s\" with every directory entry (%d comparisons) and finds no match.", wanted, compared);
    begin_step("Directory search", what);
    print_section("INTERNAL STATE");
    print_directory(found, compared);
    print_section("WHAT CHANGED");
    change_number("names compared", 0, compared);
    change_number("row found (-1 = none)", -1, found);
    show_why("The OS must know that the file exists, and where it is stored, before it can open it. The directory is the list that tells it.");
    end_step();

    if (found < 0) {
        open_fails("no file with that name exists.", "ENOENT (no such file)");
        finish_operation("open() failed because the file does not exist. The return value -1 told the program so.");
        return;
    }

    allowed = file_user_can_read[found];
    if (allowed) snprintf(what, 400, "\"%s\" is marked as readable by users, so the OS allows the request.", wanted);
    else         snprintf(what, 400, "\"%s\" is a kernel-only file and the caller is in user mode, so the OS denies the request.", wanted);
    begin_step("Permission check", what);
    print_section("INTERNAL STATE");
    printf("  Who is asking?                      a user program (it was in USER mode before the system call)\n");
    printf("  What does it want?                  read access\n");
    printf("  May user programs read this file?   %s\n", allowed ? "yes" : "no");
    printf("  Decision                            %s\n", allowed ? "ALLOWED" : "DENIED");
    print_section("WHAT CHANGED");
    change_text("decision", "(none yet)", allowed ? "ALLOWED" : "DENIED");
    show_why("The OS protects important files from ordinary programs. It checks every request instead of trusting the program.");
    end_step();

    if (!allowed) {
        open_fails("The kernel checks whether the current process has permission to read this file. The simulated user does not have read permission, so the kernel rejects the request ", "EACCES (permission denied)");
        finish_operation("open() was denied. The OS protected a kernel-only file from a user program.");
        return;
    }

    while (fd < NUM_FDS && fd_name[fd][0] != '\0') fd++;  
    snprintf(what, 400, "The OS scans the descriptor table from FD 0 and uses the first free entry, FD %d. That entry will point to \"%s\" with the offset 0.", fd, wanted);
    begin_step("File descriptor allocation", what);
    print_section("INTERNAL STATE");
    printf("  Scanning from FD 0:\n");
    for (int i = 0; i <= fd; i++) {
        if (i < fd) printf("    FD %d: in use (%s)\n", i, fd_name[i]);
        else        printf("    FD %d: FREE -> use this one\n", i);
    }

    strcpy(before_name, fd_name[fd][0] ? fd_name[fd] : "(free)");
    strcpy(before_mode, fd_name[fd][0] ? fd_mode[fd] : "-");
    offset_text(fd, before_offset);
    strcpy(fd_name[fd], wanted);
    strcpy(fd_mode[fd], "READ");
    fd_file[fd] = found;
    fd_offset[fd] = 0;
    offset_text(fd, after_offset);
    print_fd_table(fd);
    print_section("WHAT CHANGED");
    printf("  File descriptor table, entry FD %d:\n", fd);
    change_text("  points to", before_name, fd_name[fd]);
    change_text("  mode", before_mode, fd_mode[fd]);
    change_text("  offset", before_offset, after_offset);
    show_why("The program will use this number, not the name, for every later read or write. The table also remembers how far into the file we are (the offset).");
    end_step();

    copy_registers(before);
    reg[0] = fd;
    change_mode("USER");
    snprintf(what, 400, "The OS puts the return value %d in R0 and the CPU switches back to user mode. The program now holds the file descriptor.", fd);
    begin_step("open() returns", what);
    print_section("INTERNAL STATE");
    printf("  Code now: fd = %d;\n", fd);
    print_registers(before);
    print_section("WHAT CHANGED");
    show_register_changes(before);
    show_mode_change();
    show_why("The return value is the only thing the program gets back. R0 held the call number on the way in and holds the result on the way out.");
    end_step();

    copy_registers(before);
    reg[0] = 0;              
    reg[1] = fd;
    reg[2] = 300;            
    reg[3] = BUFFER_SIZE;
    change_mode("KERNEL");
    snprintf(code, 80, "n = read(%d, buf, %d);", fd, BUFFER_SIZE);
    begin_step("Program calls read()",
        "The program asks for 8 bytes of the file. This is another system call: R0 = 0 (read), R1 = the file descriptor, R2 = where the data should go, R3 = how many bytes. The CPU enters kernel mode again.");
    print_section("INTERNAL STATE");
    printf("  Code being run: %s\n", code);
    print_registers(before);
    print_app_buffer(app_buffer, app_buffer);
    print_section("WHAT CHANGED");
    show_register_changes(before);
    show_mode_change();
    show_why("Reading also needs the OS, because only the OS may use the disk. The buffer is still empty because the OS has not copied anything yet.");
    end_step();

    int file = fd_file[fd];     
    int block = file_block[file];
    int available = (int)strlen(disk[block]) - fd_offset[fd];
    int n = (BUFFER_SIZE < available) ? BUFFER_SIZE : available;
    int old_offset = fd_offset[fd];
    strcpy(before_buffer, app_buffer);
    for (int i = 0; i < n; i++) app_buffer[i] = disk[block][old_offset + i];
    fd_offset[fd] = old_offset + n;
    snprintf(what, 400, "FD %d leads to \"%s\", which is stored in disk block %d. The OS copies %d byte(s) from the disk into the program's buffer and moves the offset from %d to %d.",
             fd, file_name[file], block, n, old_offset, fd_offset[fd]);
    begin_step("Read: copy the data", what);
    print_section("INTERNAL STATE");
    print_fd_table(fd);
    print_disk_block(block);
    print_app_buffer(before_buffer, app_buffer);
    print_section("WHAT CHANGED");
    change_text("application buffer", before_buffer[0] ? before_buffer : "(empty)", app_buffer);
    change_number("offset of the descriptor", old_offset, fd_offset[fd]);
    show_why("The OS found the file through the descriptor and copied the data to the program. The offset remembers how far we are, so the next read continues where this one stopped.");
    end_step();

    copy_registers(before);
    reg[0] = n;
    change_mode("USER");
    snprintf(what, 400, "read() returns %d, the number of bytes copied. The CPU switches back to user mode. The content of the file is now available to the program.", n);
    begin_step("read() returns", what);
    print_section("INTERNAL STATE");
    printf("  Code now: n = %d;\n", n);
    print_registers(before);
    printf("  The program's buffer now holds: \"%s\"\n", app_buffer);
    print_section("WHAT CHANGED");
    show_register_changes(before);
    show_mode_change();
    show_why("The return value tells the program how much valid data is in its buffer.");
    end_step();

    snprintf(what, 400, "open() returned file descriptor %d and read() returned %d bytes: \"%s\".", fd, n, app_buffer);
    finish_operation(what);
}