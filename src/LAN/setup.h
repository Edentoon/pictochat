#include <WinSock2.h>
#include "..\chat\user.h"

// simple service discovery protocol multicast addr
#define MULTICAST_GROUP "224.0.0.1"
#define MULTICAST_PORT 14001
// initiates a connection between users, provides calling user with socket and connected user info
int setupLinkSocketAccept(const int PORT_NUMBER, SOCKET *communication_socket);
int setupLinkSocketConnect(const int PORT_NUMBER, u_long ip_address, SOCKET *communication_socket);
// broadcasts user ip address to all devices on local network
void broadcastIP(const int PORT_NUMBER, char* username);

// struct for passing in two parameters into thread function
struct broadcast_param {
    int port;
    long recieved_ip;
    int number_of_users;
    int next_id;
    user_self *self;
    HANDLE *event_handle;
    HANDLE *thread;
    
};

struct receive_param {
    SOCKET sock;
    char username[12];
};

// helper function to listen for udp broadcast from new user
void receiveBroadcast(const int PORT_NUMBER, u_long* recieved_ip, char* received_username);
// infinitely running helper function to notify specified ip address that
// there is a user already in the chat and sends number of users, calling thread 
// must be manually terminated
void notifyNewUserThreadWait(void* params);
void notifyNewUserThread(void* params);
void notifyNewUser(u_long ip_address, const int PORT_NUMBER, int number_of_users, int next_user_id);
void endNotify(void* params);
void handleNewUser(void* parameters);
int sendUserInfo(user u, SOCKET *sock);
void addNewUser(user_self *self, char* username, int PORT_NUMBER, u_long ip_address);