// the simulated file system and the CPU registers, shared by "Open a file" and "Save a file".
#include <stdio.h>
#include <string.h>
#include "oscope.h"

const char *file_name[NUM_FILES] = { "readme.txt", "secret.cfg", "notes.txt" };
int file_block[NUM_FILES] = { 5, 6, 7 };               
int file_user_can_read[NUM_FILES] = { 1, 0, 1 };      
char disk[10][16];   

char fd_name[NUM_FDS][16];    
char fd_mode[NUM_FDS][8];     
int fd_file[NUM_FDS];         
int fd_offset[NUM_FDS];       

int reg[4];
static const char *reg_meaning[4] = { "system call number / return value", "argument 1", "argument 2", "argument 3" };

void reset_state(void) {
    for (int i = 0; i < 10; i++) disk[i][0] = '\0';
    strcpy(disk[5], "Welcome");
    strcpy(disk[6], "pin=4821");
    strcpy(disk[7], "Hello OS");

    for (int i = 0; i < NUM_FDS; i++) { 
        fd_name[i][0] = '\0'; 
        fd_mode[i][0] = '\0'; 
        fd_file[i] = -1; 
        fd_offset[i] = 0; 
    }
    strcpy(fd_name[0], "keyboard");        
    strcpy(fd_mode[0], "READ");
    strcpy(fd_name[1], "screen");          
    strcpy(fd_mode[1], "WRITE");
    strcpy(fd_name[2], "screen (errors)"); 
    strcpy(fd_mode[2], "WRITE");

    for (int i = 0; i < 4; i++){
        reg[i] = 0;
    } 
}

void copy_registers(int destination[4]) {
    for (int i = 0; i < 4; i++){
        destination[i] = reg[i];
    }
}

void print_registers(const int before[4]) {
    printf(" CPU registers:\n");
    printf(" Register Value Meaning\n");
    for (int i = 0; i < 4; i++) {
        printf("    R%d        %-8d %s", i, reg[i], reg_meaning[i]);
        if (reg[i] != before[i]) printf("   <== was %d", before[i]);
        printf("\n");
    }
}

void show_register_changes(const int before[4]) {
    char label[8];
    int changed = 0;
    for (int i = 0; i < 4; i++) {
        if (reg[i] != before[i]) {
            snprintf(label, 8, "R%d", i);
            change_number(label, before[i], reg[i]);
            changed = 1;
        }
    }
    if (!changed) {
        printf(" No register changed.\n");
    }
}

void offset_text(int fd, char *text) {
    if (fd_file[fd] >= 0) {
        snprintf(text, 8, "%d", fd_offset[fd]);
    } 
    else {
        strcpy(text, "-");
    } 
}

void print_fd_table(int highlight) {
    char offset[8];
    printf("  File descriptor table of user_app:\n");
    printf("    FD  Points to          Mode    Offset\n");
    for (int i = 0; i < NUM_FDS; i++) {
        offset_text(i, offset);
        printf("    %-3d %-18s %-7s %-6s", i,
               fd_name[i][0] ? fd_name[i] : "(free)", fd_name[i][0] ? fd_mode[i] : "-", offset);
        if (i == highlight) {
            printf(" <== changed");
        }
        printf("\n");
    }
}

void print_directory(int found, int compared) {
    printf("  Directory (the list of files on the disk):\n");
    printf("    Row  Name         Size  Block  Compared with the wanted name\n");
    for (int i = 0; i < NUM_FILES; i++) {
        printf(" %-4d %-12s %-5d %-6d ", i, file_name[i], (int)strlen(disk[file_block[i]]), file_block[i]);
        if (i == found) {
            printf("MATCH");
        }
        else if (i < compared) {
             printf("no match");
        }
        else {
            printf("not compared");
        }
        printf("\n");
    }
}

void print_app_buffer(const char *before, const char *now) {
    printf(" Application buffer (the program's own memory): \n");
    printf(" Address  Byte \n");
    for (int i = 0; i < BUFFER_SIZE; i++) {
        printf("    %-8d ", 300 + i);
        if (now[i] == '\0') {
            printf("(empty)");
        }
        else if (now[i] == ' ') { 
            printf("(space)");
        }
        else {
        printf("%c", now[i]);
        }
        if (now[i] != before[i]) { 
            printf("   <== changed");
        }
        printf("\n");
    }
}

void print_disk_block(int block) {
    printf(" Disk block %d (storage) holds: \"%s\"\n", block, disk[block]);
}

void print_kernel_buffer(const char *data, int dirty) {
    printf(" Kernel buffer for disk block 7 (a copy kept in memory):\n");
    printf(" Block  Data         Dirty?\n");
    printf(" 7      %-12s %s\n", data[0] ? data : "(empty)", dirty ? "YES" : "no");
}