// executes the operation "Save a file"
#include <stdio.h>
#include <string.h>
#include "oscope.h"

void save_file(void) {
    char text[16], code[80], what[400];
    char kernel_buffer[16] = "", before_buffer[16], request_data[16], before_disk[16];
    char before_offset[8], after_offset[8];
    int before[4], dirty = 0, before_dirty, count, fd = 3;

    printf("\nText to save (up to 15 characters; Enter = Hi OS): ");
    read_line(text, 16);
    if (text[0] == '\0') strcpy(text, "Hi OS");
    count = (int)strlen(text);

    reset_state();
    strcpy(disk[7], "");                      
    strcpy(fd_name[fd], "notes.txt");      
    strcpy(fd_mode[fd], "WRITE");
    fd_file[fd] = 2;
    fd_offset[fd] = 0;
    start_operation("SAVE A FILE",
        "one kernel buffer, one disk block, and a disk that answers at once. Real systems have many buffers and write them to the disk at times of their choosing.");

    snprintf(code, 80, "n = write(%d, \"%s\", %d);", fd, text, count);
    copy_registers(before);
    begin_step("Program calls write()",
        "The program has notes.txt open (file descriptor 3) and asks the OS to write some text into it.");
    print_section("INTERNAL STATE");
    printf("  Code being run: %s\n", code);
    printf("  Application memory, address 300:  \"%s\"  (%d bytes)\n", text, count);
    printf("  Arguments:  fd = %d, buf = address 300, count = %d\n", fd, count);
    print_registers(before);
    print_section("WHAT CHANGED");
    printf("  Nothing yet. The data exists only in the program's own memory.\n");
    show_why("Only the OS may change files on the disk, so the program has to ask with a system call.");
    end_step();

    copy_registers(before);
    reg[0] = 1;              
    reg[1] = fd;
    reg[2] = 300;
    reg[3] = count;
    change_mode("KERNEL");
    begin_step("System call: enter the kernel",
        "The call number goes in R0 (1 = write) and the arguments in R1, R2 and R3. The CPU switches to kernel mode.");
    print_section("INTERNAL STATE");
    print_registers(before);
    print_section("WHAT CHANGED");
    show_register_changes(before);
    show_mode_change();
    show_why("Every system call uses the same controlled door into the kernel. Only the call number in R0 is different.");
    end_step();

    int fd_ok = (fd_name[fd][0] != '\0' && strcmp(fd_mode[fd], "WRITE") == 0);
    if (fd_ok) snprintf(what, 400, "The OS looks up FD %d. It is open (\"%s\") and was opened for WRITE, so the write is allowed.", fd, fd_name[fd]);
    else       snprintf(what, 400, "FD %d is not open for writing, so the OS would refuse.", fd);
    begin_step("Check the file descriptor", what);
    print_section("INTERNAL STATE");
    print_fd_table(fd);
    print_kernel_buffer(kernel_buffer, dirty);
    print_disk_block(7);
    print_section("WHAT CHANGED");
    printf("  Nothing is changed by a check. This is the starting state of the write.\n");
    show_why("The OS checks every request instead of trusting the program: is the descriptor open, and is it open for writing?");
    end_step();

    strcpy(before_buffer, kernel_buffer);
    before_dirty = dirty;
    offset_text(fd, before_offset);
    for (int i = 0; i < count; i++) kernel_buffer[fd_offset[fd] + i] = text[i];
    kernel_buffer[fd_offset[fd] + count] = '\0';
    dirty = 1;                                     
    fd_offset[fd] = fd_offset[fd] + count;
    offset_text(fd, after_offset);
    snprintf(what, 400, "The OS copies the %d bytes from the program's memory into its own buffer for disk block 7 and sets the dirty flag to YES. The file offset moves forward. The disk itself has not been touched.", count);
    begin_step("Copy into the kernel buffer", what);
    print_section("INTERNAL STATE");
    print_kernel_buffer(kernel_buffer, dirty);
    print_fd_table(fd);
    print_disk_block(7);
    print_section("WHAT CHANGED");
    change_text("kernel buffer data", before_buffer[0] ? before_buffer : "(empty)", kernel_buffer);
    change_text("dirty flag", before_dirty ? "YES" : "no", dirty ? "YES" : "no");
    change_text("file offset", before_offset, after_offset);
    show_why("Memory is very fast and the disk is slow. Writing to memory first lets the OS answer the program immediately. 'Dirty' means: changed in memory, not yet saved on the disk.");
    end_step();

    copy_registers(before);
    reg[0] = count;
    change_mode("USER");
    snprintf(what, 400, "write() returns %d. That means the OS ACCEPTED %d bytes. It does NOT mean they are on the disk yet. The CPU switches back to user mode.", count, count);
    begin_step("write() returns", what);
    print_section("INTERNAL STATE");
    printf("  Code now: n = %d;\n", count);
    print_registers(before);
    print_section("WHAT CHANGED");
    show_register_changes(before);
    show_mode_change();
    show_why("write() may return before the data is physically written to the disk. This is called write-back buffering. It makes programs fast, but there is a short moment of risk, shown next.");
    end_step();

    begin_step("Is the data on the disk yet?",
        "Compare the two places. The kernel buffer holds the new text and is dirty. Disk block 7, the real storage, is still unchanged. If the power failed right now, the text would be lost.");
    print_section("INTERNAL STATE");
    print_kernel_buffer(kernel_buffer, dirty);
    print_disk_block(7);
    print_section("WHAT CHANGED");
    printf("  Nothing changed in this step. This is the moment of risk.\n");
    show_why("Programs that must be sure their data is saved can ask the OS to flush it (for example with fsync). Otherwise the OS writes dirty buffers to the disk a little later.");
    end_step();

    strcpy(request_data, kernel_buffer);
    change_mode("KERNEL");
    begin_step("OS flushes the dirty buffer",
        "Later, the OS notices the dirty buffer and sends a write request for disk block 7 to the disk. The disk starts working. The CPU can do other things while it waits.");
    print_section("INTERNAL STATE");
    printf("  Disk request queue:\n");
    printf("    Operation  Block  Data          Status\n");
    printf("    write      7      %-13s sent to the disk\n", request_data);
    print_kernel_buffer(kernel_buffer, dirty);
    print_disk_block(7);
    print_section("WHAT CHANGED");
    change_number("requests for the disk", 0, 1);
    show_mode_change();
    show_why("The OS chooses when to write dirty buffers, so it can combine many small writes into fewer disk operations.");
    end_step();

    strcpy(before_disk, disk[7]);
    before_dirty = dirty;
    strcpy(disk[7], request_data);                
    dirty = 0;
    begin_step("Disk finishes: interrupt",
        "The disk finishes and sends an interrupt, a signal that says: I am done. The OS handles it. Block 7 now really holds the text, so the dirty flag is cleared.");
    print_section("INTERNAL STATE");
    print_kernel_buffer(kernel_buffer, dirty);
    print_disk_block(7);
    print_section("WHAT CHANGED");
    change_text("disk block 7", before_disk[0] ? before_disk : "(empty)", disk[7]);
    change_text("dirty flag", before_dirty ? "YES" : "no", dirty ? "YES" : "no");
    show_why("An interrupt lets the CPU work on something else while the slow disk is busy. The disk calls for attention only when it has finished.");
    end_step();

    snprintf(what, 400, "write() returned %d at once, and later the OS flushed \"%s\" to disk block 7. The dirty flag shows which data was safe and which was not.", count, disk[7]);
    
    change_mode("USER");
    show_mode_change();
    finish_operation(what);
    

}
