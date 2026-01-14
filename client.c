#include "network_header.h"
#include <bits/types/struct_timeval.h>
#include <netdb.h>
#include <stdio.h>
#include <string.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <stdbool.h>




int main(int argc, char* argv[])
{

#if defined(_WIN32) 
WSADATA d; 
if (WSAStartup(MAKEWORD(2, 2), &d)) {   
fprintf(stderr, "Failed to initialize.");
return 1;
}
#endif
char hostaddress_input[256];
char port_input[16];
char * hostaddress;
char * port;

if(argc < 3){
    
    printf("enter the tcp host address: "); scanf("%s", hostaddress_input);
    printf("enter port address: "); scanf("%s", port_input);
    hostaddress = hostaddress_input;
    port = port_input;
}
else{
    hostaddress = argv[1];
    port = argv[2];
}

struct addrinfo hints;
memset(&hints, 0, sizeof(hints));
struct addrinfo *server_address;
if(getaddrinfo(hostaddress, port, &hints, &server_address)){
    perror("could not resolve remote address");
    return 1;
}

// now I have resolved the remote server so lets print its host name and port;
char addr_host[100];
char addr_port[100];
if(getnameinfo(server_address->ai_addr, server_address->ai_addrlen, addr_host, sizeof(addr_host), addr_port, sizeof(addr_port), NI_NUMERICHOST)){
    perror("could not resolve getnameinfo()");
}

printf("remote peer hostname: %s | port %s\n", addr_host, addr_port);

printf("creating socket...\n");
SOCKET clientSocket = socket(server_address->ai_family, server_address->ai_socktype, server_address->ai_protocol);
if(!ISVALIDSOCKET(clientSocket)){
    perror("could not initialize client socket");
    return 1;
}

printf("connecting to remote peer...\n");
if(connect(clientSocket, server_address->ai_addr, server_address->ai_addrlen)){
    perror("could not connect to remote peer");
    return 1;
}

freeaddrinfo(server_address);
printf("Connected to remote peer\n");

printf("____________Chat____________\n\n");
int prompt_shown = false;
int firstb = true;
while(1){
    if(!prompt_shown){
        printf("> ");
        fflush(stdout);
        prompt_shown = true;
    }
    fd_set socket_bitset;
    FD_ZERO(&socket_bitset);
    FD_SET(clientSocket, &socket_bitset);
    #if !defined (_WIN32)
    FD_SET(0, &socket_bitset);
    #endif

    struct timeval timeout;
    timeout.tv_sec = 0;
    timeout.tv_usec = 100000;

    if(select(clientSocket+1, &socket_bitset, 0, 0, &timeout)<0){
        perror("select() failed");
        return 1;
    }
    
    if(FD_ISSET(clientSocket, &socket_bitset)){
        char read[4096];
        int bytes_recieved = recv(clientSocket, read, sizeof(read), 0); 
        if(bytes_recieved <= 0)break;
        // printf("%d bytes recieved \n", bytes_recieved);
        printf("\r\033[2K");
        prompt_shown = false;
        printf("%.*s", bytes_recieved ,read);

    }

    #if defined (_WIN32)
    if(_kbhit()){
    #else
    if(FD_ISSET(0, &socket_bitset)){
    #endif
    prompt_shown = false;
    char read[4096];
    if(!fgets(read, sizeof(read), stdin))break;
    // printf("sending bytes: %s\n", read);
    int bytes_sent = send(clientSocket, read, strlen(read), 0);
    if(firstb && bytes_sent == 1){
        prompt_shown = true;
    }

    if(bytes_sent <= 0){
        break;
    }
    // printf("sent %d bytes : %s \n", bytes_sent, read );
    }
    }

printf("closing socket...\n");
CLOSESOCKET(clientSocket);


#if defined(_WIN32)
 WSACleanup();
#endif


return 0;

}