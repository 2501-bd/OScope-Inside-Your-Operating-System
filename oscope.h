// functions, variables and constants that the .c files share. 
#ifndef OSCOPE_H
#define OSCOPE_H

extern int step_mode;         
extern int step_number;       
extern char cpu_mode[8];      // USER or KERNEL

void start_operation(const char *title, const char *model_note);
void begin_step(const char *name, const char *what);
void print_section(const char *title);
void change_number(const char *label, int before, int after);
void change_text(const char *label, const char *before, const char *after);
void change_mode(const char *new_mode);
void show_mode_change(void);
void show_why(const char *why);
void end_step(void);
void finish_operation(const char *summary);
int read_line(char *buffer, int size);
int read_number(const char *prompt, int default_value, int min, int max);

#define NUM_FILES 3
#define NUM_FDS 6
#define BUFFER_SIZE 8                      

extern const char *file_name[NUM_FILES];    
extern int file_block[NUM_FILES];           
extern int file_user_can_read[NUM_FILES];   
extern char disk[10][16];                   
extern char fd_name[NUM_FDS][16];            
extern char fd_mode[NUM_FDS][8];
extern int fd_file[NUM_FDS];
extern int fd_offset[NUM_FDS];
extern int reg[4];                         

void reset_state(void);
void copy_registers(int destination[4]);
void print_registers(const int before[4]);
void show_register_changes(const int before[4]);
void offset_text(int fd, char *text);
void print_fd_table(int highlight);
void print_directory(int found, int compared);
void print_app_buffer(const char *before, const char *now);
void print_disk_block(int block);
void print_kernel_buffer(const char *data, int dirty);

void open_file(void);         
void save_file(void);        
void run_application(void);   

#endif
