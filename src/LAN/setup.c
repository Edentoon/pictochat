#include <WinSock2.h>
#include <stdio.h>
#include <ws2ipdef.h>
#include <windows.h>
#include "setup.h"
#include <Ws2tcpip.h>


/*
int npcap_init()
{
    // error description buffer
    char errbuff[PCAP_ERRBUF_SIZE];
    // contains info on all adapters
    pcap_if_t* devices;
    int i = 0;

    int error = pcap_findalldevs_ex(PCAP_SRC_IF_STRING, NULL,
                                    &devices, errbuff);
    if (error == -1)
    {
        printf("Error in function pcap_findalldevs_ex: %s\n", errbuff);
        return 1;
    }
    // print all devices in linked list
    for (pcap_if_t* device = devices; device != NULL; device = device->next, i++)
    {
        printf("device %d: %s (%s)\n", i+1, device->name, device->description);
    }
}
*/
// sets up socket communication for a link
int setupLinkSocketAccept(const int PORT_NUMBER, SOCKET *communication_socket)
{
    // socket initialization
    SOCKET sock;
    // creates socket for user communication
    sock = socket(AF_INET, SOCK_STREAM, 0);

    // error checking socket creation
    if (sock == INVALID_SOCKET)
    {
        printf("could not create socket. err: %d\n", WSAGetLastError());
        return 1;
    }

    // address used to bind all local addresses
    long ip_address = 0;
    
    // converts port number to network byte order (big endian)
    u_short port_number = htons(PORT_NUMBER);

    struct sockaddr_in calling_user;
    // fill in address info
    calling_user.sin_family = AF_INET;
    calling_user.sin_port = port_number;
    calling_user.sin_addr.s_addr = ip_address;

    int enable = 1;
    setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, (const char *)&enable, sizeof(int));
    // listen for new connections
    int bind_error = bind(sock, (const struct sockaddr*)&calling_user, sizeof(calling_user));
    if (bind_error != 0)
    {
        printf("could not bind socket. error no: %d\n", WSAGetLastError());
        return 1;
    }

    int listen_error = listen(sock, SOMAXCONN);
    if (listen_error != 0)
    {
        printf("could not listen for connections. error no: %d\n", listen_error);
    }
    struct sockaddr_in connected_user;
    int user_size = (int)sizeof(struct sockaddr_in);
    *communication_socket = accept(sock, (struct sockaddr*)&connected_user, &user_size);
    if (*communication_socket == INVALID_SOCKET)
    {
        printf("communication socket could not be created. error no: %d\n", WSAGetLastError());
        return 1;
    }
    //closesocket(sock);
    return 0;

}

int setupLinkSocketConnect(const int PORT_NUMBER, u_long ip_address, SOCKET *communication_socket)
{
    // creates socket, specifying IPV4 address family, TCP
    *communication_socket = socket(AF_INET, SOCK_STREAM, 0);

    // error checking socket creation
    if (*communication_socket == INVALID_SOCKET)
    {
        printf("could not create socket. err no: %d\n", WSAGetLastError());
        return 1;
    }

    // holds server's address + port number (specific to ipv4)
    struct sockaddr_in server;
    // filling in the server info
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT_NUMBER);
    server.sin_addr.s_addr = ip_address;

    int connect_error = 0;
    do 
    {
        connect_error = connect(*communication_socket, (const struct sockaddr*)&server, sizeof(server));
        if (connect_error != 0)
        {
            connect_error = WSAGetLastError();
            if (connect_error != WSAECONNREFUSED)
            {
                printf("could not connect, error no: %d\n", connect_error);
                return 1;
            }
        }
    } while (connect_error == WSAECONNREFUSED);
    printf("connect success\n");
    return 0;
}

void broadcastIP(const int PORT_NUMBER, char* username)
{
    SOCKET sock;
    // creates udp socket for broadcasting
    sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);

    // error checking socket creation
    if (sock == INVALID_SOCKET)
    {
        printf("could not create socket.\n");
        return;
    }

    const int enable = 1;
    setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, (const char *)&enable, sizeof(int));

    // broadcast addr struct setup
    struct sockaddr_in broadcast_info;
    broadcast_info.sin_family = AF_INET;
    broadcast_info.sin_addr.s_addr = inet_addr(MULTICAST_GROUP);
    broadcast_info.sin_port = htons(PORT_NUMBER);

    char message[12];
    strcpy(message, username);
    int message_len = strlen(message);

    int sent_bytes = sendto(sock, message, message_len, 0, (struct sockaddr *)&broadcast_info, sizeof(broadcast_info));
    if (sent_bytes != message_len)
    {
        printf("sendto error\n");
        return;
    }
    closesocket(sock);
    //printf("finished broadcast\n");
}

void receiveBroadcast(const int PORT_NUMBER, u_long* recieved_ip, char* received_username)
{
    SOCKET sock;
    // creates udp socket for broadcasting
    sock = socket(AF_INET, SOCK_DGRAM, 0);

    // error checking socket creation
    if (sock == INVALID_SOCKET)
    {
        printf("could not create socket.\n");
        return;
    }
    
    struct sockaddr_in local_info;
    local_info.sin_family = AF_INET;
    local_info.sin_addr.s_addr = htonl(INADDR_ANY);
    local_info.sin_port = htons(PORT_NUMBER);

    const int enable = 1;
    setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, (const char *)&enable, sizeof(char));

    int bind_error = bind(sock, (struct sockaddr *)&local_info, sizeof(local_info));
    if (bind_error != 0)
    {
        printf("recieveBroadcast: could not bind socket. error no: %d\n", WSAGetLastError());
        return;
    }
    //printf("socket bound\n");
    struct ip_mreq mreq;
    mreq.imr_multiaddr.s_addr = inet_addr(MULTICAST_GROUP);
    mreq.imr_interface.s_addr = 0;
    setsockopt(sock, IPPROTO_IP, IP_ADD_MEMBERSHIP, (char *)&mreq, sizeof(mreq));

    struct sockaddr_in peer_ip_address;
    int peer_ip_len = sizeof(struct sockaddr);
    char recieved_message[12];
    int recv_error = recvfrom(sock, recieved_message, 12, 0, (struct sockaddr *)&peer_ip_address, &peer_ip_len);
    if (recv_error == SOCKET_ERROR)
    {
        printf("recvfrom error: %d\n", WSAGetLastError());
        return;
    }
    
    *recieved_ip = peer_ip_address.sin_addr.s_addr;
    strcpy(received_username, recieved_message);
    printf("broadcast received!\n");
    char ip_string[17];
    inet_ntop(AF_INET, &peer_ip_address.sin_addr, ip_string, 17);
    printf("ip received: %s\n", ip_string);
}

void notifyNewUser(u_long ip_address, const int PORT_NUMBER, int number_of_users, int next_user_id)
{
    SOCKET sock;
    // creates udp socket
    sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);

    // error checking socket creation
    if (sock == INVALID_SOCKET)
    {
        printf("could not create socket.\n");
        return;
    }

    int enable = 1;
    setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, (const char *)&enable, sizeof(int));

    struct sockaddr_in notify_info;
    notify_info.sin_family = AF_INET;
    notify_info.sin_addr.s_addr = ip_address;
    notify_info.sin_port = htons(PORT_NUMBER);
    
    char message[2];
    char num_users = number_of_users;
    char next_id = next_user_id;
    message[0] = num_users;
    message[1] = next_id;
    int message_len = 2;
    
    while (1)
    {
        sendto(sock, message, message_len, 0, (struct sockaddr *)&notify_info, sizeof(notify_info));
    }
}

void notifyNewUserThread(void* params)
{
    struct broadcast_param *b = (struct broadcast_param *)params;
    long ip_address = b->recieved_ip;
    const int PORT_NUMBER = b->port;
    int number_of_users = b->number_of_users;
    int next_user_id = b->next_id;

    free(params);
    notifyNewUser(ip_address, PORT_NUMBER, number_of_users, next_user_id);
}

void notifyNewUserThreadWait(void* params)
{
    struct broadcast_param *b = (struct broadcast_param *)params;
    HANDLE *notify_event = b->event_handle;

    WaitForSingleObject(*notify_event, INFINITE);
    
    notifyNewUserThread(params);
}

void endNotify(void* params)
{
    struct broadcast_param *b = (struct broadcast_param *)params;
    HANDLE *end_notify_event = b->event_handle;
    HANDLE *notify_thread = b->thread;

    WaitForSingleObject(*end_notify_event, INFINITE);
    TerminateThread(*notify_thread, 0);
    free(b);
}


int sendUserInfo(user u, SOCKET *sock)
{
    char send_id[1];
    // send user id first
    send_id[0] = u.user_id;
    send(*sock, send_id, 1, 0);
    // send username next
    char send_username[12];
    sprintf(send_username, "%s", u.username);
    send(*sock, send_username, strlen(send_username)+1, 0);
    return 0;
}


void handleNewUser(void* parameters)
{
    //printf("handle new user thread started");
    struct broadcast_param *b = (struct broadcast_param*)parameters;
    const int PORT_NUMBER = b->port;
    long recieved_ip = b->recieved_ip;
    link_list *list = &(b->self->user_list);
    user_self *self = b->self;
    HANDLE *ready_for_notify_event = b->event_handle;
    HANDLE *end_notify_event = b->thread;
    char username[12];

    receiveBroadcast(PORT_NUMBER, &recieved_ip, username);
    //printf("broadcast received");
    if (ready_for_notify_event != NULL)
        SetEvent(*ready_for_notify_event);

    addNewUser(self, username, PORT_NUMBER, recieved_ip);
    SetEvent(*end_notify_event);
    free(b);
}

void addNewUser(user_self *self, char* username, int PORT_NUMBER, u_long ip_address)
{
    user* new_user = malloc(sizeof(user));
    new_user->is_leader = 1;
    new_user->user_id = self->next_user_id;
    strcpy(new_user->username, username);

    link* l = malloc(sizeof(link));
    l->user_2 = new_user;
    SOCKET *new_user_sock = malloc(sizeof(SOCKET));

    setupLinkSocketConnect(PORT_NUMBER, ip_address, new_user_sock);
    printf("connected to new user!\n");
    l->communication_socket = new_user_sock;
    list_add_link(&(self->user_list), l);

    sendUserInfo(self->self, new_user_sock);
    if (self->self.is_leader)
        self->self.is_leader = 0;
    self->next_user_id++;
    printf("%s has joined!\n", username);
}