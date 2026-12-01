#ifndef NET_H
#define NET_H

#include "client_main.h"
#include <stddef.h>

//Seconds a receive waits before giving up
#define RECV_TIMEOUT 5
//How many times requestUDP sends a request before giving up on a reply
#define RECV_UDP_TRIES 3

//Starting size of the buffer recvLineTCP grows as the reply arrives
#define INITIAL_TCP_BUFFER_SIZE 8192

//Longest value of each RGT header field, without the terminator
#define HEADER_CODE_LENGTH 3
#define HEADER_STATUS_LENGTH 3
#define HEADER_FSIZE_LENGTH 8

//Size of the blocks recvFileTCP moves from the socket to the file
#define FILE_CHUNK_SIZE 8192

//Peer connections the kernel queues while the client is busy before refusing more
#define LISTEN_BACKLOG 5

#define UDP_CONNECT_ERROR -1
#define TCP_CONNECT_ERROR -1
#define SEND_UDP_ERROR -3
#define SEND_TCP_ERROR -1
#define RECV_TIMEOUT_ERROR -1
#define RECV_UDP_ERROR -2
#define RECV_TCP_ERROR -2
#define READ_HEADER_ERROR -3
#define FILE_WRITE_ERROR -4
#define TCP_LISTEN_ERROR -1
#define TCP_ACCEPT_ERROR -1
#define READ_REQUEST_ERROR -3
#define FILE_READ_ERROR -5

//Every function below reports its own failures to the user, so callers only
//need to act on the returned code, not print anything about it

//Opens the UDP socket used for every DS request and resolves the DS address,
//which requestUDP then sends to
int connectUDP(connection_info *cInfo);

void disconnectUDP(int sockfd);

//Opens a TCP connection to the DS, which listens for TCP on the same port
//number it uses for UDP. Returns the connected socket or TCP_CONNECT_ERROR.
int connectTCP(connection_info cInfo);

void disconnectTCP(int sockfd);

//Opens the socket that accepts peer connections on cInfo->peerport and stores it in cInfo->listenfd
int listenTCP(connection_info *cInfo);

//Accepts the pending connection on listenfd with the usual timeouts, returning it or TCP_ACCEPT_ERROR
int acceptTCP(int listenfd);

int requestUDP(int sockfd, const void* request, size_t requestLen, void* reply, size_t replyLen);

//Writes all n bytes, looping because TCP may accept fewer than asked
int sendTCP(int sockfd, const char* buf, size_t n);

//Reads one \n terminated message into a heap buffer the CALLER MUST free.
//Not suitable for binary data, which may contain \n before its end.
int recvLineTCP(int sockfd, char** reply);

//Reads the RGT header fields up to the file data, returning how many (1 ERR, 2 NOK, 3 OK) or an error code
int readHeaderTCP(int sockfd, char* code, char* status, char* fsize);

//Reads exactly fsize bytes into outFd as they arrive, returning fsize or an error code
int recvFileTCP(int sockfd, int outFd, size_t fsize);

//Reads one request line of under size bytes into buf without its \n, returning its length or an error code
int recvRequestTCP(int sockfd, char* buf, size_t size);

//Sends exactly fsize bytes read from inFd, returning fsize or an error code
int sendFileTCP(int sockfd, int inFd, size_t fsize);

#endif
