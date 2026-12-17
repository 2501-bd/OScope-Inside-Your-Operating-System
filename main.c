// Main menu of OScope 

#include <stdio.h>
#include "oscope.h"

// users choose the execution mode 
static void ask_mode(void) {
    char answer[10];

    printf("\nHow should it run?\n");
    printf(" 1. Step by step (press Enter after each step)\n");
    printf(" 2. Full execution (show all steps)\n");
    printf(" Choose [1 or 2]: ");

    read_line(answer, sizeof(answer));

    if (answer[0] == '2' && answer[1] == '\0')
        step_mode = 0;
    else
        step_mode = 1;
}

int main(void) {
    char choice[10];

    printf("OScope - Inside Your Operating System\n");
    printf("A simplified model of what an OS does behind the scenes.\n");

    while (1) {
        printf("\nMAIN MENU\n");
        printf(" 1. Open a file\n");
        printf(" 2. Save a file\n");
        printf(" 3. Run an application\n");
        printf(" 0. Quit\n");
        printf(" Choose: ");

        if (!read_line(choice, sizeof(choice)))
            break;

        if (choice[1] != '\0') {
            printf("Please type 1, 2, 3 or 0.\n");
            continue;
        }

        switch (choice[0]) {
            case '1':
                ask_mode();
                open_file();
                break;

            case '2':
                ask_mode();
                save_file();
                break;

            case '3':
                ask_mode();
                run_application();
                break;

            case '0':
                printf("Thankyou for using OScope!\n");
                return 0;

            default:
                printf("Please type 1, 2, 3 or 0.\n");
        }
    }

    printf("Thankyou for using OScope! \n");
    return 0;
}
