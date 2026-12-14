#include <windows.h>
// checks if user is first to join chat room, returns 1 if so, 
// returns ip address of group leader if not and stores number of 
// current users in number_of_users
long checkIfFirstUser(user_self *self, int *num_users);
// starts thread to initiate communication with new user and
// retrieve their ip address, storing this in the argument
void startHandleNewUserThread(long *ip_address, HANDLE *created_thread, HANDLE *notify_event, HANDLE *end_notify_event);
void endNotifyThread(HANDLE *end_notify_event, HANDLE *notify_thread);
void startNotifyThreadWait(int num_users, int next_user_id, long ip_address, HANDLE *created_thread, HANDLE *notify_event);
int recieveChatroomUsers(user_self *self, int users_to_add);
int sendMessage(user_self *self);
int recieveMessage(SOCKET communication_socket, char* username);
void recieveThread(void *parameters);
int startRecieveThreads(user_self *self, HANDLE **thread_array);
void terminateThreads(HANDLE **thread_array, int array_size);
void convertIPToString(u_long ip_address, char* buffer);
