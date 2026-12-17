// the operation Run an application

#include <stdio.h>
#include <string.h>
#include "oscope.h"

#define MAX_PROC 4                  
#define PROGRAM_LENGTH 4
#define LOAD_ADDRESS 100           
#define OP_LOAD 1                  
#define OP_ADD 2                   
#define OP_HALT 3                  

static char p_name[MAX_PROC][12];
static char p_state[MAX_PROC][12];  
static int p_pc[MAX_PROC], p_r0[MAX_PROC], p_r1[MAX_PROC];   
static int p_base[MAX_PROC], p_limit[MAX_PROC];                

static int queue[MAX_PROC];        
static int queue_len = 0;

static int cpu_pc, cpu_reg[2];     
static char cpu_ir[20];            

static int prog_op[PROGRAM_LENGTH], prog_a[PROGRAM_LENGTH], prog_b[PROGRAM_LENGTH];
static int mem_op[PROGRAM_LENGTH], mem_a[PROGRAM_LENGTH], mem_b[PROGRAM_LENGTH];   

static int trace_count, trace_address[PROGRAM_LENGTH];
static char trace_instruction[PROGRAM_LENGTH][20], trace_result[PROGRAM_LENGTH][40];

static void instruction_text(int op, int a, int b, char *text) {
    if (op == OP_LOAD) snprintf(text, 20, "LOAD R%d, %d", a, b);
    else if (op == OP_ADD) snprintf(text, 20, "ADD R%d, R%d", a, b);
    else if (op == OP_HALT) snprintf(text, 20, "HALT");
    else snprintf(text, 20, "(free)");
}

static void queue_text(char *text) {
    char item[12];
    strcpy(text, "[");
    for (int i = 0; i < queue_len; i++) {
        snprintf(item, 12, "%s%d", i > 0 ? ", " : "", queue[i] + 1);
        strcat(text, item);
    }
    strcat(text, "]");
}

static int count_processes(void) {
    int count = 0;
    for (int i = 0; i < MAX_PROC; i++) if (p_state[i][0] != '\0') count++;
    return count;
}

static void remove_first_from_queue(void) {
    for (int i = 0; i < queue_len - 1; i++) queue[i] = queue[i + 1];
    queue_len--;
}

static void print_processes(int highlight) {
    printf("  Process table:\n");
    printf("    PID  Name       State\n");
    for (int i = 0; i < MAX_PROC; i++) {
        if (p_state[i][0] == '\0') continue;
        printf("    %-4d %-10s %-12s", i + 1, p_name[i], p_state[i]);
        if (i == highlight) printf(" <== changed");
        printf("\n");
    }
}

static void print_pcb(int slot) {
    printf("  PCB (Process Control Block) of %s:\n", p_name[slot]);
    printf("    PID           %d\n", slot + 1);
    printf("    State         %s\n", p_state[slot]);
    printf("    Saved PC      %d\n", p_pc[slot]);
    printf("    Saved R0      %d\n", p_r0[slot]);
    printf("    Saved R1      %d\n", p_r1[slot]);
    printf("    Memory        addresses %d to %d\n", p_base[slot], p_base[slot] + p_limit[slot] - 1);
}

static void print_queue(void) {
    char text[40];
    queue_text(text);
    printf("  Ready queue (the first process gets the CPU next): %s\n", text);
    for (int i = 0; i < queue_len; i++) {
        printf("    position %d: PID %d (%s)\n", i + 1, queue[i] + 1, p_name[queue[i]]);
    }
}

static void print_cpu(int old_pc, int old_r0, int old_r1, const char *old_ir) {
    printf("  CPU registers:\n");
    printf("    PC (address of the next instruction)  %d", cpu_pc);
    if (cpu_pc != old_pc) printf("   <== was %d", old_pc);
    printf("\n    IR (instruction being run)            %s", cpu_ir);
    if (strcmp(cpu_ir, old_ir) != 0) printf("   <== was %s", old_ir);
    printf("\n    R0                                    %d", cpu_reg[0]);
    if (cpu_reg[0] != old_r0) printf("   <== was %d", old_r0);
    printf("\n    R1                                    %d", cpu_reg[1]);
    if (cpu_reg[1] != old_r1) printf("   <== was %d", old_r1);
    printf("\n");
}

static void print_memory(const int before_op[]) {
    char text[20];
    printf("  Memory (one instruction per address, simplified):\n");
    printf("    Address  Instruction\n");
    for (int i = 0; i < PROGRAM_LENGTH; i++) {
        instruction_text(mem_op[i], mem_a[i], mem_b[i], text);
        printf("    %-8d %-14s", LOAD_ADDRESS + i, text);
        if (mem_op[i] != before_op[i]) printf(" <== changed");
        printf("\n");
    }
}

static void print_program_file(void) {
    char text[20];
    printf("  Program file \"calc\" on the disk:\n");
    printf("    Line  Instruction\n");
    for (int i = 0; i < PROGRAM_LENGTH; i++) {
        instruction_text(prog_op[i], prog_a[i], prog_b[i], text);
        printf("    %-5d %s\n", i, text);
    }
}

static void print_trace(void) {
    printf("  Instructions run so far:\n");
    printf("    Step  Address  Instruction   Result\n");
    for (int i = 0; i < trace_count; i++) {
        printf("    %-5d %-8d %-13s %s\n", i + 1, trace_address[i], trace_instruction[i], trace_result[i]);
    }
}

static int run_instruction(char *result) {
    int index = cpu_pc - LOAD_ADDRESS;                  
    int op = mem_op[index], a = mem_a[index], b = mem_b[index];

    instruction_text(op, a, b, cpu_ir);               
    trace_address[trace_count] = cpu_pc;
    cpu_pc = cpu_pc + 1;

    if (op == OP_LOAD) {                                
        cpu_reg[a] = b;
        snprintf(result, 40, "R%d = %d", a, b);
    } else if (op == OP_ADD) {
        int old_value = cpu_reg[a];
        cpu_reg[a] = cpu_reg[a] + cpu_reg[b];
        snprintf(result, 40, "R%d = %d + %d = %d", a, old_value, cpu_reg[b], cpu_reg[a]);
    } else {
        snprintf(result, 40, "the program stops");
    }
    strcpy(trace_instruction[trace_count], cpu_ir);
    strcpy(trace_result[trace_count], result);
    trace_count++;
    return op == OP_HALT;
}

void run_application(void) {
    char what[400], name[60], result[40], q_before[40], q_after[40], old_ir[20], before_state[12];
    int first_number, second_number, slot = 0, halted = 0, number_of_steps = 0;
    int old_pc, old_r0, old_r1, before_op[PROGRAM_LENGTH], before_count, calc_result;

    first_number = read_number("\nFirst number for the calc program (0-99, Enter = 5): ", 5, 0, 99);
    second_number = read_number("Second number (0-99, Enter = 3): ", 3, 0, 99);

    for (int i = 0; i < MAX_PROC; i++) p_state[i][0] = '\0';
    queue_len = 0;
    trace_count = 0;
    for (int i = 0; i < PROGRAM_LENGTH; i++) { mem_op[i] = 0; mem_a[i] = 0; mem_b[i] = 0; }
    prog_op[0] = OP_LOAD; prog_a[0] = 0; prog_b[0] = first_number;     
    prog_op[1] = OP_LOAD; prog_a[1] = 1; prog_b[1] = second_number;    
    prog_op[2] = OP_ADD;  prog_a[2] = 0; prog_b[2] = 1;                
    prog_op[3] = OP_HALT; prog_a[3] = 0; prog_b[3] = 0;                
    strcpy(p_name[0], "desktop");
    strcpy(p_state[0], "RUNNING");
    p_pc[0] = 0; p_r0[0] = 0; p_r1[0] = 0;          // nothing saved yet: desktop is using the CPU 
    cpu_pc = 520; cpu_reg[0] = 7; cpu_reg[1] = 2;
    strcpy(cpu_ir, "-");

    start_operation("RUN AN APPLICATION",
        "one CPU, a 4-instruction program, two registers, and a time slice that ends at a fixed moment. Real systems are far more complex.");

    for (int i = 0; i < PROGRAM_LENGTH; i++) before_op[i] = mem_op[i];
    begin_step("A program asks to be started",
        "You double-click the calc icon. The desktop program (PID 1) asks the OS to start it with the system call create_process(\"calc\"). This is the starting state of the computer.");
    print_section("INTERNAL STATE");
    print_processes(-1);
    print_cpu(cpu_pc, cpu_reg[0], cpu_reg[1], cpu_ir);
    print_memory(before_op);
    print_section("WHAT CHANGED");
    printf("  Nothing yet. These tables are the 'before' picture for the next steps.\n");
    show_why("Only the OS may create processes and give them memory, so even the desktop has to ask.");
    end_step();

    for (int i = 0; i < PROGRAM_LENGTH; i++) before_op[i] = mem_op[i];
    for (int i = 0; i < PROGRAM_LENGTH; i++) { mem_op[i] = prog_op[i]; mem_a[i] = prog_a[i]; mem_b[i] = prog_b[i]; }
    change_mode("KERNEL");
    snprintf(what, 400, "The OS enters kernel mode, finds the program file on the disk and copies its %d instructions into memory, starting at address %d.", PROGRAM_LENGTH, LOAD_ADDRESS);
    begin_step("Load the program into memory", what);
    print_section("INTERNAL STATE");
    print_program_file();
    print_memory(before_op);
    print_section("WHAT CHANGED");
    for (int i = 0; i < PROGRAM_LENGTH; i++) {
        char before_text[20], after_text[20], label[24];
        instruction_text(before_op[i], 0, 0, before_text);
        instruction_text(mem_op[i], mem_a[i], mem_b[i], after_text);
        snprintf(label, 24, "address %d", LOAD_ADDRESS + i);
        change_text(label, before_text, after_text);
    }
    show_mode_change();
    show_why("The CPU can only run instructions that are in memory. The disk only stores them.");
    end_step();

    before_count = count_processes();
    while (slot < MAX_PROC && p_state[slot][0] != '\0') slot++;       
    strcpy(p_name[slot], "calc");
    strcpy(p_state[slot], "NEW");
    p_pc[slot] = LOAD_ADDRESS; p_r0[slot] = 0; p_r1[slot] = 0;
    p_base[slot] = LOAD_ADDRESS; p_limit[slot] = PROGRAM_LENGTH;
    snprintf(what, 400, "The OS looks for a free slot in the process table, finds slot %d and gives the new process PID %d. It fills in the PCB: state NEW, PC = %d (the first instruction), memory addresses %d to %d.",
             slot, slot + 1, LOAD_ADDRESS, LOAD_ADDRESS, LOAD_ADDRESS + PROGRAM_LENGTH - 1);
    begin_step("Create the process and its PCB", what);
    print_section("INTERNAL STATE");
    print_processes(slot);
    print_pcb(slot);
    print_section("WHAT CHANGED");
    change_number("processes in the table", before_count, count_processes());
    change_text("state of calc", "(did not exist)", p_state[slot]);
    show_why("The PCB is the OS's record of one process: who it is, what state it is in, where it is in its program and which memory it owns. A process cannot run without one.");
    end_step();

    queue_text(q_before);
    strcpy(before_state, p_state[slot]);
    strcpy(p_state[slot], "READY");
    queue[queue_len++] = slot;
    queue_text(q_after);
    begin_step("The process becomes READY",
        "The process is complete, so its state changes from NEW to READY and it joins the ready queue.");
    print_section("INTERNAL STATE");
    print_processes(slot);
    print_queue();
    print_section("WHAT CHANGED");
    change_text("state of calc", before_state, p_state[slot]);
    change_text("ready queue", q_before, q_after);
    show_why("READY means: this process could run right now, but the CPU is busy with another process. It waits in the queue for its turn.");
    end_step();

    queue_text(q_before);
    strcpy(before_state, p_state[0]);
    old_pc = p_pc[0]; old_r0 = p_r0[0]; old_r1 = p_r1[0];
    p_pc[0] = cpu_pc; p_r0[0] = cpu_reg[0]; p_r1[0] = cpu_reg[1];     
    strcpy(p_state[0], "READY");
    queue[queue_len++] = 0;
    queue_text(q_after);
    snprintf(what, 400, "A timer interrupt tells the OS that desktop's time slice is over. The OS copies the CPU's PC (%d) and registers (R0 = %d, R1 = %d) into desktop's PCB. Desktop changes from RUNNING to READY and joins the queue.",
             p_pc[0], p_r0[0], p_r1[0]);
    begin_step("Timer interrupt: desktop's turn is over", what);
    print_section("INTERNAL STATE");
    print_processes(0);
    print_pcb(0);
    print_queue();
    print_section("WHAT CHANGED");
    change_text("state of desktop", before_state, p_state[0]);
    change_number("saved PC in the PCB", old_pc, p_pc[0]);
    change_number("saved R0 in the PCB", old_r0, p_r0[0]);
    change_number("saved R1 in the PCB", old_r1, p_r1[0]);
    change_text("ready queue", q_before, q_after);
    show_why("The saved values let desktop continue later exactly where it stopped. An interrupt is how a device, here the timer, gets the OS's attention.");
    end_step();

    queue_text(q_before);
    old_pc = cpu_pc; old_r0 = cpu_reg[0]; old_r1 = cpu_reg[1]; strcpy(old_ir, cpu_ir);
    slot = queue[0];
    remove_first_from_queue();
    strcpy(before_state, p_state[slot]);
    strcpy(p_state[slot], "RUNNING");
    cpu_pc = p_pc[slot]; cpu_reg[0] = p_r0[slot]; cpu_reg[1] = p_r1[slot]; 
    queue_text(q_after);
    change_mode("USER");
    snprintf(what, 400, "The OS takes the first process from the ready queue (PID %d, %s) and loads its PCB values into the CPU: PC = %d, R0 = %d, R1 = %d. The process goes from READY to RUNNING and the CPU switches to user mode. This is a context switch.",
             slot + 1, p_name[slot], cpu_pc, cpu_reg[0], cpu_reg[1]);
    begin_step("Dispatch: context switch to calc", what);
    print_section("INTERNAL STATE");
    print_processes(slot);
    print_queue();
    print_cpu(old_pc, old_r0, old_r1, old_ir);
    print_section("WHAT CHANGED");
    change_text("state of calc", before_state, p_state[slot]);
    change_text("ready queue", q_before, q_after);
    change_number("CPU PC", old_pc, cpu_pc);
    change_number("CPU R0", old_r0, cpu_reg[0]);
    change_number("CPU R1", old_r1, cpu_reg[1]);
    show_mode_change();
    show_why("Only one process can use this CPU at a time, so the OS decides who runs next. The CPU now holds calc's values instead of desktop's.");
    end_step();

    while (!halted) {
        old_pc = cpu_pc; old_r0 = cpu_reg[0]; old_r1 = cpu_reg[1]; strcpy(old_ir, cpu_ir);
        halted = run_instruction(result);
        number_of_steps++;
        snprintf(name, 60, "Instruction %d: %s", number_of_steps, cpu_ir);
        snprintf(what, 400, "FETCH: the CPU reads the instruction at address %d into IR and moves PC on to %d. DECODE and EXECUTE: %s.", old_pc, cpu_pc, result);
        begin_step(name, what);
        print_section("INTERNAL STATE");
        print_cpu(old_pc, old_r0, old_r1, old_ir);
        print_trace();
        print_section("WHAT CHANGED");
        change_number("PC", old_pc, cpu_pc);
        change_text("IR", old_ir, cpu_ir);
        change_number("R0", old_r0, cpu_reg[0]);
        change_number("R1", old_r1, cpu_reg[1]);
        show_why(halted ? "HALT tells the CPU that this program has finished. Every program is just many small steps: fetch, decode, execute."
                        : "Fetch, decode, execute: the CPU repeats these three actions for every instruction. PC always points to the next one.");
        end_step();
    }

    calc_result = cpu_reg[0];                  

    for (int i = 0; i < PROGRAM_LENGTH; i++) before_op[i] = mem_op[i];
    strcpy(before_state, p_state[slot]);
    strcpy(p_state[slot], "TERMINATED");
    for (int i = 0; i < PROGRAM_LENGTH; i++) { mem_op[i] = 0; mem_a[i] = 0; mem_b[i] = 0; }
    change_mode("KERNEL");
    begin_step("The process ends: free its memory",
        "calc has finished, so control returns to the OS (kernel mode). It changes the state to TERMINATED and frees the memory addresses the program was using.");
    print_section("INTERNAL STATE");
    print_processes(slot);
    print_memory(before_op);
    print_section("WHAT CHANGED");
    change_text("state of calc", before_state, p_state[slot]);
    change_number("memory addresses in use", PROGRAM_LENGTH, 0);
    show_mode_change();
    show_why("Freed memory can be used by the next program. If the OS never freed memory, the computer would run out of it.");
    end_step();

    queue_text(q_before);
    old_pc = cpu_pc; old_r0 = cpu_reg[0]; old_r1 = cpu_reg[1]; strcpy(old_ir, cpu_ir);
    before_count = count_processes();
    strcpy(before_state, p_state[0]);
    p_state[slot][0] = '\0';
    strcpy(p_state[0], "RUNNING");
    remove_first_from_queue();
    cpu_pc = p_pc[0]; cpu_reg[0] = p_r0[0]; cpu_reg[1] = p_r1[0];    
    strcpy(cpu_ir, "-");
    queue_text(q_after);
    change_mode("USER");
    snprintf(what, 400, "The OS deletes calc's PCB. Desktop leaves the ready queue and becomes RUNNING again. Its saved values are loaded back into the CPU: PC = %d, R0 = %d, R1 = %d.", cpu_pc, cpu_reg[0], cpu_reg[1]);
    begin_step("Resume desktop", what);
    print_section("INTERNAL STATE");
    print_processes(0);
    print_queue();
    print_cpu(old_pc, old_r0, old_r1, old_ir);
    print_section("WHAT CHANGED");
    change_number("processes in the table", before_count, count_processes());
    change_text("state of desktop", before_state, p_state[0]);
    change_text("ready queue", q_before, q_after);
    change_number("CPU PC", old_pc, cpu_pc);
    change_number("CPU R0", old_r0, cpu_reg[0]);
    change_number("CPU R1", old_r1, cpu_reg[1]);
    show_mode_change();
    show_why("Desktop never notices it was paused, because its saved values were restored exactly.");
    end_step();

    snprintf(what, 400, "calc was created, ran 4 instructions (%d + %d gave %d in R0) and ended. The OS used a PCB, a ready queue, state changes and a context switch to share the CPU.",
             first_number, second_number, calc_result);
    finish_operation(what);
}
