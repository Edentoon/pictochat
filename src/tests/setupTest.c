#include "..\chat\chat.c"
#include <WinSock2.h>
#include <stdio.h>
#include <synchapi.h>
#include <process.h>

#define PORT_NUMBER 14000

u_long ip_address;

void socketSetupTest(void)
{
    SOCKET comm_sock;
    setupLinkSocketAccept(PORT_NUMBER, &comm_sock);
}

void broadcastTest(void)
{
    int choice;
    u_long broadcast_ip = 0;
    printf("send broadcast (0) or receive broadcast (1) ?\n");
    scanf("%d", &choice);
    char username[12];
    if (choice)
    {
        receiveBroadcast(MULTICAST_PORT, &broadcast_ip, username);
        if (broadcast_ip != 0)
            printf("received username: %s\n ", username);
    }
    else 
    {
        printf("enter username: ");
        scanf("%s", username);
        broadcastIP(MULTICAST_PORT, username);
    }    
}


void notifyThreadFirstUserTest(void)
{
    char username[12];
    printf("listen for new user (0) or check if first user (1) ?\n");
    int choice;
    user_self *me = malloc(sizeof(user_self));
    int num_users;
    scanf("%d", &choice);
    if (choice)
    {
        int result = checkIfFirstUser(me, &num_users);
        if (!result)
        {
            printf("received number of users is %d, next user id is %d\n",
                    num_users, me->next_user_id);
        }
    }
    else 
    {
        receiveBroadcast(MULTICAST_PORT, &ip_address, username);
        startNotifyThreadTimed(3, 3, ip_address, 8000);
    }
    free(me);
}

void sendReceiveChatUsersTest(void)
{
    ip_address = inet_addr("10.0.0.219");
    user_self *me = malloc(sizeof(user_self));
    init_list(&(me->user_list));
    printf("receive users (0) be user 1 (1) or be user 2 (2)? ");
    int choice;
    char choice_c[3];
    fgets(choice_c, 3, stdin);
    sscanf(choice_c, "%d", &choice);

    switch(choice)
    {
        case 0:
            me->user_list.link_count = 0;
            recieveChatroomUsers(me, 2);
            printf("finished receiving users\n");
            print_list(&(me->user_list));
            link *head = me->user_list.head->link;
            recieveMessage(*(head->communication_socket), head->user_2->username);
            break;
        case 1:
            me->self.user_id = 1;
            strcpy(me->self.username, "user1");
            addNewUser(me, "eden", PORT_NUMBER, ip_address);
            break;
        case 2:
            me->self.user_id = 2;
            strcpy(me->self.username, "user2");
            addNewUser(me, "eden", PORT_NUMBER, ip_address);
            sendMessage(me);
    }
    free_list(&(me->user_list));
    free(me);
}

void mainLoopWithOneUserTest(void)
{
    user_self* me = malloc(sizeof(user_self));
    init_list(&(me->user_list));

    printf("Welcome! Please enter your username (11 character limit): ");
    char username[12];
    fgets(username, 12, stdin);
    int length = strlen(username);
    if(username[length-1] == '\n')
        username[length-1] = '\0';
    strcpy(me->self.username, username);

    int num_users;
    printf("checking for users...\n");
    if (!checkIfFirstUser(me, &num_users))
    {
        printf("there are users in this chatroom!\n");
        recieveChatroomUsers(me, num_users);
    }
    else 
    {
        char new_user_username[12];
        receiveBroadcast(MULTICAST_PORT, &ip_address, new_user_username);
        startNotifyThreadTimed(me->user_list.link_count+1, me->next_user_id, ip_address, 10);
        addNewUser(me, new_user_username, PORT_NUMBER, ip_address);
    }
    HANDLE* thread_array[16];
    startRecieveThreads(me, thread_array);
    while (1)
    {
       if (sendMessage(me))
        {
            break;
        }
    }
    printf("come back soon!\n");
    terminateThreads(thread_array, 1);
    free_list(&(me->user_list));
    free(me);

}

int main(void)
{
    //ip_address = inet_addr("192.168.56.1");
    WSADATA wsadata;
    int error = WSAStartup(MAKEWORD(2,2),&wsadata);
    if (error)
    {
        printf("WSA startup failed. error no: %d\n", error);
        return 1;
    }
    printf("choose which test to do:\n");
    printf("1. broadcast test\n"
           "2. notify & check first user test\n"
           "3. send & receive chatroom users test\n"
           "4. pictochat with one user test\n");
    int choice;
    char choice_c[3];
    fgets(choice_c, 3, stdin);
    sscanf(choice_c, "%d", &choice);

    switch(choice)
    {
        case 1:
            broadcastTest();
            break;
        case 2:
            notifyThreadFirstUserTest();
            break;
        case 3:
            sendReceiveChatUsersTest();
            break;
        case 4:
            mainLoopWithOneUserTest();
            break;
        default:
            printf("invalid option.\n");
    }
}
