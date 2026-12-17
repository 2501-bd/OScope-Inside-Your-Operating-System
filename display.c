// Handles simulation output and user input 

#include <stdio.h>
#include <string.h>
#include "oscope.h"

int step_mode = 1;
int step_number = 0;
char cpu_mode[8] = "USER";

static char previous_mode[8] = "USER";

static void print_line(char c) {
    for (int i = 0; i < 64; i++)
        putchar(c);

    putchar('\n');
}

static void print_wrapped(const char *text, const char *indent) {
    int column = 0;

    printf("%s", indent);

    for (int i = 0; text[i] != '\0'; i++) {
        if (text[i] == ' ' && column >= 60) {
            printf("\n%s", indent);
            column = 0;
        } else {
            putchar(text[i]);
            column++;
        }
    }

    putchar('\n');
}

void start_operation(const char *title, const char *model_note) {
    step_number = 0;

    strcpy(cpu_mode, "USER");
    strcpy(previous_mode, "USER");

    printf("\n");
    print_line('#');
    printf("%s\n", title);
    print_line('#');

    print_wrapped(model_note, "  ");
}

void begin_step(const char *name, const char *what) {
    step_number++;

    printf("\n");
    print_line('=');

    printf("STEP %d: %s [CPU mode: %s]\n",
           step_number, name, cpu_mode);

    print_line('-');

    printf("WHAT IS HAPPENING\n");
    print_wrapped(what, "  ");
}


void print_section(const char *title) {
    printf("\n%s\n", title);
}

void change_number(const char *label, int before, int after) {
    printf("  %-24s %d", label, before);

    if (before != after)
        printf(" -> %d", after);

    putchar('\n');
}

void change_text(const char *label, const char *before, const char *after) {
    printf("  %-24s %s", label, before);

    if (strcmp(before, after) != 0)
        printf(" -> %s", after);

    putchar('\n');
}
 
void change_mode(const char *new_mode) {
    strcpy(previous_mode, cpu_mode);
    strcpy(cpu_mode, new_mode);
}

void show_mode_change(void) {
    if (strcmp(previous_mode, cpu_mode) != 0)
        change_text("CPU mode", previous_mode, cpu_mode);
}

void show_why(const char *why) {
    printf("\nWHY IT HAPPENS\n");
    print_wrapped(why, "  ");
}

void end_step(void) {
    char line[100];

    if (step_mode == 1) {
        printf("\n[Press Enter for next step] ");
        fflush(stdout);
        fgets(line, sizeof(line), stdin);
    }
}

void finish_operation(const char *summary) {
    printf("\n");
    print_line('#');

    printf("OPERATION COMPLETE\n");
    print_wrapped(summary, "  ");

    print_wrapped(
        "On a real computer, these operations usually happen very "
        "quickly, often in milliseconds. The exact time depends on "
        "the operation, hardware and system conditions. The OS "
        "performs many such operations while you use your computer.",
        "  "
    );

    print_line('#');
}


int read_line(char *buffer, int size) {
    fflush(stdout);

    if (fgets(buffer, size, stdin) == NULL) {
        return 0;
    }

    int length = strlen(buffer);

    if (length > 0 && buffer[length - 1] == '\n') {
        buffer[length - 1] = '\0';
    }

    return 1;
}


int read_number(const char *prompt, int default_value, int min, int max) {
    char line[20];
    int value;

    printf("%s", prompt);

    read_line(line, sizeof(line));

    if (line[0] == '\0')
        return default_value;

    if (sscanf(line, "%d", &value) != 1 ||
        value < min || value > max) {

        printf("Invalid choice. Using %d.\n", default_value);
        return default_value;
    }

    return value;
}
