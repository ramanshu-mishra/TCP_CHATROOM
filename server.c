#include "network_header.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <sys/select.h>
#include <sys/socket.h>
#define ll long long

SOCKET getServerSocket(struct addrinfo*);
ll calculateMax(fd_set*, ll);
size_t max(size_t, size_t);

int main(){
    struct addrinfo hints;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET6;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE; 

    struct addrinfo *server_addr;
    if(getaddrinfo(NULL , "8081", &hints, &server_addr)){
        perror("getaddrinfo() failed\n");
        return 1;
    }
    SOCKET server_socket = getServerSocket(server_addr);
    fd_set client_set;
    FD_ZERO(&client_set);
    FD_SET(server_socket,&client_set);
    ll max_socket = server_socket;
    while(1){
        fd_set reads;
        reads = client_set;
        if(select(max_socket+1, &reads, 0, 0, 0)<0){
                perror("select() failed");
                return 1;
            }
        for(int i = 1; i<= max_socket; i++){
            if(FD_ISSET(i, &reads)){
                if(i == server_socket){
                    //new connection on server_socket;
                    struct sockaddr_storage client_addr;
                    socklen_t client_len = sizeof(client_addr);
                    SOCKET new_client = accept(server_socket, (struct sockaddr*)&client_addr, &client_len);
                    if(!ISVALIDSOCKET(new_client)){
                        perror("accept() failed");
                    }
                    FD_SET(new_client, &client_set);
                    max_socket = max(max_socket, new_client);

                    char host[1024];
                    if(getnameinfo((struct sockaddr*)&client_addr, client_len, host, sizeof(host), 0, 0, NI_NUMERICHOST)){
                        perror("getnameinfo() failed");
                        return 1;
                    }
                    printf("%s connected\n", host);
                }
                else{
                    // data sent by some client;
                    struct sockaddr_storage host;
                    socklen_t len = sizeof(host);
                    if(getpeername(i, (struct sockaddr*)&host, &len)){
                        perror("getpeername() failed");
                        return 1;
                    }
                   
                    char ip[INET6_ADDRSTRLEN];
                    if (host.ss_family == AF_INET) {
                        struct sockaddr_in *s = (struct sockaddr_in*)&host;
                        inet_ntop(AF_INET, &s->sin_addr, ip, sizeof(ip));
                        } 
                    else if (host.ss_family == AF_INET6) {
                        struct sockaddr_in6 *s = (struct sockaddr_in6*)&host;
                        inet_ntop(AF_INET6, &s->sin6_addr, ip, sizeof(ip));
}
                    printf("%s sent message\n", ip);

                        char buf[4096];
                        ll bytes_recieved = recv(i, buf, sizeof(buf), 0);
                        if(bytes_recieved <= 0){
                            CLOSESOCKET(i);
                            FD_CLR(i, &client_set);
                            max_socket = calculateMax(&client_set, max_socket);
                            continue;
                        }
                        for(int j = 1; j<= max_socket; j++){
                        if(j != server_socket && j!= i && FD_ISSET(j, &client_set)){
                                if(send(j, buf, bytes_recieved, 0)<0){
                                    CLOSESOCKET(j);
                                    perror("send() failed");
                                    return 1;
                                }
                            }
                        }   
                }
            }
        }
    }

    CLOSESOCKET(server_socket);
    #ifdef _WIN32
    WSACleanup();
    #endif
    return 0;
}



SOCKET getServerSocket(struct addrinfo* server_addr){
    


    SOCKET server_socket = socket(server_addr->ai_family, server_addr->ai_socktype, server_addr->ai_protocol);
    if(!ISVALIDSOCKET(server_socket)){
        perror("socket() failed");
        exit(1);
    }

    int option = 0;
    if(setsockopt(server_socket, IPPROTO_IPV6, IPV6_V6ONLY, &option, sizeof(option))){
        perror("setsockopt failed");
        CLOSESOCKET(server_socket);
        return -1;
    }
int yes = 1;
setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes)); // this option ensure that server reuses a port even when it is in TIME_WAIT phase 

    if(bind(server_socket, server_addr->ai_addr, server_addr->ai_addrlen)){
        perror("bind() failed" );
        exit(1);
    }

    if(listen(server_socket, 10)<0){
        perror("listen() failed");
        exit(1);
    }

    freeaddrinfo(server_addr);
    printf("Socket initiated\n");
    return server_socket;
}

size_t max(size_t a, size_t b){
    if(a>b)return a;
    return b;
}

ll calculateMax(fd_set*fd, ll max_socket){
    for(int i = max_socket; i>=1; i--){
        if(FD_ISSET(i, fd)){
            return i;
        }
    }
    return 1;
}