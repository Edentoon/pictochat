#include "chat.c"
#include <WinSock2.h>

static HANDLE wait_for_broadcast_event = NULL;
static HANDLE new_user_join_event;
static HANDLE notify_thread = NULL;

int main(void)
{
    WSADATA wsadata;
    int error = WSAStartup(MAKEWORD(2,2),&wsadata);
    if (error)
    {
        printf("WSA startup failed. error no: %d\n", error);
        return 1;
    }

    user_self *me = malloc(sizeof(user_self));
    new_user_join_event = CreateEvent(NULL, TRUE, FALSE, TEXT("StartCommunication"));
    init_list(&(me->user_list));
    printf("Welcome! Please enter your username (11 character limit):");
    char username[12];
    scanf("%s", username);
    strcpy(me->self.username, username);
    int num_users;
    printf("checking for users...\n");
    if (!checkIfFirstUser(me, &num_users))
    {
        printf("there are users in this chatroom!\n");
        recieveChatroomUsers(me, num_users);
    }

    HANDLE new_user_thread;
    u_long new_user_ip;
    
    if (me->self.is_leader)
    {
        wait_for_broadcast_event = CreateEvent(NULL, TRUE, FALSE, TEXT("WaitForBroadcast"));
    }
    HANDLE end_notify_event = CreateEvent(NULL, TRUE, FALSE, TEXT("EndNotify"));
    startHandleNewUserThread(&new_user_ip, &new_user_thread, &wait_for_broadcast_event, &end_notify_event);
    //new_user_ip = inet_addr("192.168.56.1");

    if (me->self.is_leader)
    {
        startNotifyThreadWait(me->user_list.link_count+1, me->next_user_id, new_user_ip, &notify_thread, &wait_for_broadcast_event);
        endNotifyThread(&end_notify_event, &notify_thread);
    }

    
    HANDLE thread_array[16];
    startRecieveThreads(me, (HANDLE**)&thread_array);

    while (1)
    {
        if (sendMessage(me))
            break;
    }

    terminateThreads((HANDLE**)&thread_array, me->user_list.link_count);
    free_list(&(me->user_list));
    free(me);
}
