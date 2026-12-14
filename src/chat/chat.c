#include "..\LAN\setup.h"
#include "chat.h"
#include <process.h>
#include <windows.h>
#include <stdio.h>
#include <Ws2tcpip.h>
#define PORT_NUMBER 14000
#define MAX_IP_LEN 20


void startHandleNewUserThread(long *ip_address, HANDLE *created_thread, HANDLE *notify_event, HANDLE *end_notify_event)
{
    struct broadcast_param *b = malloc(sizeof(struct broadcast_param));
    b->port = PORT_NUMBER;
    b->recieved_ip = *ip_address;
    b->event_handle = notify_event;
    b->thread = end_notify_event;
    *created_thread = (HANDLE)_beginthread(handleNewUser, 0, (void *)b);
}

void startNotifyThread(int num_users, int next_user_id, long ip_address, HANDLE *created_thread)
{
    struct broadcast_param *b = malloc(sizeof(struct broadcast_param));
    b->port = PORT_NUMBER;
    b->recieved_ip = ip_address;
    b->number_of_users = num_users;
    b->next_id = next_user_id;
    *created_thread = (HANDLE)_beginthread(notifyNewUserThread, 0, (void *)b);
}

void startNotifyThreadTimed(int num_users, int next_user_id, long ip_address, int time_millisec)
{
    HANDLE notify_thread;
    startNotifyThread(num_users, next_user_id, ip_address, &notify_thread);
    Sleep(time_millisec);
    TerminateThread(notify_thread, 0);
    printf("stopped notifying\n");
}

void startNotifyThreadWait(int num_users, int next_user_id, long ip_address, HANDLE *created_thread, HANDLE *notify_event)
{
    struct broadcast_param *b = malloc(sizeof(struct broadcast_param));
    b->event_handle = notify_event;
    b->port = PORT_NUMBER;
    b->recieved_ip = ip_address;
    b->number_of_users = num_users;
    b->next_id = next_user_id;
    *created_thread = (HANDLE)_beginthread(notifyNewUserThreadWait, 0, (void *)b);
}


void endNotifyThread(HANDLE *end_notify_event, HANDLE *notify_thread)
{
    struct broadcast_param *b = malloc(sizeof(struct broadcast_param));
    b->thread = notify_thread;
    b->event_handle = end_notify_event;
    _beginthread(endNotify, 0, (void *)b);
}

long checkIfFirstUser(user_self *self, int *num_users)
{
    broadcastIP(MULTICAST_PORT, self->self.username);
    SOCKET sock;
    // creates udp socket for recieving response
    sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);

    // error checking socket creation
    if (sock == INVALID_SOCKET)
    {
        printf("could not create socket.\n");
        return -1;
    }

    struct sockaddr_in local_info;
    local_info.sin_family = AF_INET;
    local_info.sin_addr.s_addr = 0;
    local_info.sin_port = htons(PORT_NUMBER);

    int timeout = 1000;
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, (const char *)&timeout, sizeof(timeout));

    int enable = 1;
    setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, (const char *)&enable, sizeof(int));

    int bind_error = bind(sock, (struct sockaddr *)&local_info, sizeof(local_info));
    if (bind_error != 0)
    {
        printf("could not bind socket. error no: %d\n", WSAGetLastError());
        return -1;
    }
    //printf("socket bound\n");

    struct sockaddr_in peer_ip_address;
    int peer_ip_len = sizeof(struct sockaddr);
    char recieved_message[2];
    int recv_error = recvfrom(sock, recieved_message, 2, 0, (struct sockaddr *)&peer_ip_address, &peer_ip_len);
    if (recv_error == SOCKET_ERROR)
    {
        recv_error = WSAGetLastError();
        if (recv_error == WSAETIMEDOUT)
        {
            closesocket(sock);
            printf("no one's here!\n");
            *num_users = 0;
            self->self.user_id = 1;
            self->next_user_id = 2;
            return 1;
        }      
        else 
        {
            printf("recvfrom error: %d\n", recv_error);
            return -1;
        }
    }
    *num_users = recieved_message[0];
    self->next_user_id = recieved_message[1];
    return 0;
}


int recieveChatroomUsers(user_self *self, int users_to_add)
{
    for (int i = 0; i < users_to_add; i++)
    {
        user *current_user = malloc(sizeof(user));
        char user_id[1];
        char username[12];

        SOCKET *current_sock = malloc(sizeof(SOCKET));
        setupLinkSocketAccept(PORT_NUMBER, current_sock);
        recv(*current_sock, user_id, 1, 0);
        recv(*current_sock, username, 12, 0);

        current_user->is_leader = 0;
        current_user->user_id = user_id[0];
        strcpy(current_user->username, username);

        link* l = malloc(sizeof(link));
        l->user_2 = current_user;
        l->communication_socket = current_sock;
        list_add_link(&(self->user_list), l);
        printf("received user %d, named %s\n", current_user->user_id, current_user->username);
    }
    self->self.is_leader = 1;
    return 0;
}


int sendMessage(user_self *self)
{
    printf("%s: ", self->self.username);
    char message[256];
    fgets(message, sizeof message, stdin);
    int length = strlen(message);
    message[length-1] = '\0';
    if (strcmp(message, "end") == 0)
    {
        printf("ending chat\n");
        return 1;
    }

    link_node *current_link = self->user_list.head;
    for (int i = 0; i < self->user_list.link_count; i++)
    {
        int error = send(*(current_link->link->communication_socket), message, strlen(message)+1, 0);
        if (error == SOCKET_ERROR)
        {
            printf("sendMessage: send error no %d\n", WSAGetLastError());
            return 1;
        }
        printf("sent\n");
        current_link = current_link->next;
    }
    printf("exiting one send message round\n");
    return 0;
}

int recieveMessage(SOCKET communication_socket, char* username)
{
    char message[256];
    int error = recv(communication_socket, message, 256, 0);
    if (error == SOCKET_ERROR)
    {
        printf("receiveMessage: recv error no %d\n", WSAGetLastError());
        return 1;
    }
    printf("\n%s: %s\n", username, message);
    return 0;
}

void recieveThread(void* parameters)
{
    struct receive_param *r = (struct receive_param *)parameters;
    SOCKET communication_socket = r->sock;
    char username[12];
    strcpy(username, r->username);
    printf("inside thread %s\n", username);
  
    while (1)
    {
        if (recieveMessage(communication_socket, username))
            break;
    }
    free(r);
}

int startRecieveThreads(user_self *self, HANDLE* thread_array[16])
{
    struct receive_param *r = malloc(sizeof(struct receive_param));
    link_node *current_link = self->user_list.head;
    for (int i = 0; i < self->user_list.link_count; i++)
    {
        r->sock = *(current_link->link->communication_socket);
        strcpy(r->username, current_link->link->user_2->username);
        printf("startRecieve %s\n", r->username);
        HANDLE current_thread = (HANDLE)_beginthread(recieveThread, 0, (void *)r);
        thread_array[i] = &current_thread;
        current_link = current_link->next;
    }
}

void terminateThreads(HANDLE **thread_array, int array_size)
{
    for (int i = 0; i < array_size; i++)
    {
        TerminateThread(thread_array[i], 0);
    }
}

void convertIPToString(u_long ip_address, char* buffer)
{
    sprintf(buffer, "%lu", ip_address);
}