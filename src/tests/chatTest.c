#include "chat.c"
#include "setup.h"

void checkFirstUserTest(void)
{
    user_self me;
    printf("enter which test to conduct:\n\n");
    printf("1: checkIfFIrstUser\n");
    printf("2: join chat\n");
    int choice;
    scanf("%d", &choice);
    switch (choice)
    {
        case 1:
            int result = checkIfFirstUser(&me);
            printf("result = %d\n", result);
            break;
        case 2: 
            struct broadcast_param b;
            HANDLE notify_event = CreateEvent(NULL, TRUE, FALSE, TEXT("Event"));
            b.event_handle = &notify_event;
            SetEvent(notify_event);
            
    }

}