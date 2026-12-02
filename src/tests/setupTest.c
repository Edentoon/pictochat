#include "..\LAN\setup.h"
#include <WinSock2.h>
#include <stdio.h>
#include <synchapi.h>
#include <process.h>
#define PORT_NUMBER 14000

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
        receiveBroadcast(PORT_NUMBER, &broadcast_ip, username);
        if (broadcast_ip != 0)
            printf("received ip address: %lu\n username: %s", broadcast_ip, username);
    }
    else 
    {
        printf("enter username: ");
        scanf("%s", username);
        broadcastIP(PORT_NUMBER, username);
    }    
}


void notifyThreadTest(void)
{
    u_long ip_address = inet_addr("192.168.56.1");
    
    Sleep(2000);
    
    printf("thread terminated");
}

int main(void)
{
    WSADATA wsadata;
    int error = WSAStartup(MAKEWORD(2,2),&wsadata);
    if (error)
    {
        printf("WSA startup failed. error no: %d\n", error);
        return 1;
    }
    broadcastTest();
}
