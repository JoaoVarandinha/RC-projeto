#include "net.h"
#include "messages.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <arpa/inet.h>
#include <netdb.h>

//DS address resolved once by connectUDP and used by every sendUDP
static struct addrinfo *res;
//Filled in with the sender of each datagram requestUDP receives
static struct sockaddr_in addr;

int connectUDP(connection_info *cInfo){

    int fd = socket(AF_INET, SOCK_DGRAM, 0); // UDP socket
    if (fd == -1){
        printf(SOCKET_ERROR_MESSAGE);
        return UDP_CONNECT_ERROR;
    }

    cInfo->sockfd = fd;

    struct timeval timeout;
    timeout.tv_sec = RECV_TIMEOUT;
    timeout.tv_usec = 0;
    //Without the timeout a lost datagram would block the client forever
    if (setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) == -1){
        printf(SET_TIMEOUT_ERROR_MESSAGE);
        close(fd);
        return UDP_CONNECT_ERROR;
    }

    struct addrinfo hints;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;      // IPv4
    hints.ai_socktype = SOCK_DGRAM; // UDP socket

    int errcode = getaddrinfo(cInfo->ip, cInfo->port, &hints, &res);
    if (errcode != 0){
        printf(UDP_CONNECT_ERROR_MESSAGE);
        close(fd);
        return UDP_CONNECT_ERROR;
    }
    return 0;
}

void disconnectUDP(int fd){
    freeaddrinfo(res);
    close(fd);
}

static int sendUDP(int fd, const void* buf, size_t n){
    ssize_t s = sendto(fd, buf, n, 0, res->ai_addr, res->ai_addrlen);
    if (s == -1){
        printf(SEND_UDP_ERROR_MESSAGE);
        return SEND_UDP_ERROR;
    }
    return s;
}

//Resends on every try, since after a lost request or reply the DS only answers if asked again
int requestUDP(int fd, const void* request, size_t requestLen, void* reply, size_t replyLen){
    //Discards late replies to earlier requests so they are not taken as the reply to this one
    char discard[1];
    while (recvfrom(fd, discard, sizeof(discard), MSG_DONTWAIT, NULL, NULL) != -1);

    for (int i = RECV_UDP_TRIES; i > 0; i--){
        if (sendUDP(fd, request, requestLen) == SEND_UDP_ERROR) return SEND_UDP_ERROR;

        socklen_t addrlen = sizeof(struct sockaddr_in);
        ssize_t s = recvfrom(fd, reply, replyLen, 0, (struct sockaddr*) &addr, &addrlen);
        if (s == -1){
            if (errno == EAGAIN || errno == EWOULDBLOCK){
                printf(DS_TIMEOUT_RETRY_MESSAGE);
                continue;
            }
            printf(RECV_UDP_ERROR_MESSAGE);
            return RECV_UDP_ERROR;
        }
        return s;
    }
    printf(DS_TIMEOUT_MESSAGE);
    return RECV_TIMEOUT_ERROR;
}


//Bounds every read, write and connect on fd to RECV_TIMEOUT seconds
static int set_timeouts(int fd){
    struct timeval timeout;
    timeout.tv_sec = RECV_TIMEOUT;
    timeout.tv_usec = 0;
    if (setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) == -1 ||
        setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout)) == -1) return -1;
    return 0;
}

int connectTCP(connection_info cInfo){
    struct addrinfo hints;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;       // IPv4
    hints.ai_socktype = SOCK_STREAM; // TCP socket

    //Kept local so the DS address connectUDP left in res is not overwritten
    struct addrinfo *tcpRes;
    if (getaddrinfo(cInfo.ip, cInfo.port, &hints, &tcpRes) != 0){
        printf(TCP_CONNECT_ERROR_MESSAGE);
        return TCP_CONNECT_ERROR;
    }

    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd == -1){
        printf(SOCKET_ERROR_MESSAGE);
        freeaddrinfo(tcpRes);
        return TCP_CONNECT_ERROR;
    }

    //Without the timeout an unresponsive DS/Peer would block the client
    if (set_timeouts(fd) == -1){
        printf(SET_TIMEOUT_ERROR_MESSAGE);
        freeaddrinfo(tcpRes);
        close(fd);
        return TCP_CONNECT_ERROR;
    }

    if (connect(fd, tcpRes->ai_addr, tcpRes->ai_addrlen) == -1){
        printf(TCP_CONNECT_ERROR_MESSAGE);
        freeaddrinfo(tcpRes);
        close(fd);
        return TCP_CONNECT_ERROR;
    }

    //TCP keeps the peer address in the socket, so the list is no longer needed
    freeaddrinfo(tcpRes);
    return fd;
}

void disconnectTCP(int fd){
    close(fd);
}

int listenTCP(connection_info *cInfo){
    struct addrinfo hints;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;       // IPv4
    hints.ai_socktype = SOCK_STREAM; // TCP socket
    hints.ai_flags = AI_PASSIVE;     // Any local interface

    struct addrinfo *listenRes;
    if (getaddrinfo(NULL, cInfo->peerport, &hints, &listenRes) != 0){
        printf(LISTEN_ERROR_MESSAGE, cInfo->peerport);
        return TCP_LISTEN_ERROR;
    }

    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd == -1){
        printf(SOCKET_ERROR_MESSAGE);
        freeaddrinfo(listenRes);
        return TCP_LISTEN_ERROR;
    }

    //SO_REUSEADDR Lets a restarted client reuse peerport instead of waiting for the old connections to time out
    int reuse = 1;
    if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) == -1 ||
        bind(fd, listenRes->ai_addr, listenRes->ai_addrlen) == -1){
        printf(BIND_ERROR_MESSAGE, cInfo->peerport);
        freeaddrinfo(listenRes);
        close(fd);
        return TCP_LISTEN_ERROR;
    }
    freeaddrinfo(listenRes);

    if (listen(fd, LISTEN_BACKLOG) == -1){
        printf(LISTEN_ERROR_MESSAGE, cInfo->peerport);
        close(fd);
        return TCP_LISTEN_ERROR;
    }
    cInfo->listenfd = fd;
    return 0;
}

int acceptTCP(int listenfd){
    int fd = accept(listenfd, NULL, NULL);
    if (fd == -1){
        printf(ACCEPT_ERROR_MESSAGE);
        return TCP_ACCEPT_ERROR;
    }

    //Without the timeout a peer that connects and goes silent would hold its server process forever
    if (set_timeouts(fd) == -1){
        printf(SET_TIMEOUT_ERROR_MESSAGE);
        close(fd);
        return TCP_ACCEPT_ERROR;
    }
    return fd;
}

int sendTCP(int fd, const char* buf, size_t n){
    size_t sent = 0;
    while (sent < n){
        ssize_t written = write(fd, buf + sent, n - sent);
        if (written <= 0){
            printf(SEND_TCP_ERROR_MESSAGE);
            return SEND_TCP_ERROR;
        }
        sent += written;
    }
    return sent;
}

int recvLineTCP(int fd, char** reply){
    size_t capacity = INITIAL_TCP_BUFFER_SIZE;
    size_t total = 0;

    char* buf = malloc(capacity);
    if (buf == NULL){
        printf(ALLOCATION_ERROR_MESSAGE);
        return RECV_TCP_ERROR;
    }

    while (1){
        if (total + 1 >= capacity){
            capacity *= 2;
            //realloc leaves the original block valid when it fails, so the new
            //pointer is kept separate to avoid losing it and leaking
            char* grown = realloc(buf, capacity);
            if (grown == NULL){
                printf(ALLOCATION_ERROR_MESSAGE);
                free(buf);
                return RECV_TCP_ERROR;
            }
            buf = grown;
        }
        
        ssize_t bytesRead = read(fd, buf + total, capacity - 1 - total);
        if (bytesRead == 0) break; //DS closed before sending the terminator
        if (bytesRead == -1){
            free(buf);
            if (errno == EAGAIN || errno == EWOULDBLOCK){
                printf(DS_TIMEOUT_MESSAGE);
                return RECV_TIMEOUT_ERROR;
            }
            printf(RECV_TCP_ERROR_MESSAGE);
            return RECV_TCP_ERROR;
        }
        total += bytesRead;

        //A partial read just loops and waits for the rest, so the \n is only
        //seen once the whole message has arrived
        if (buf[total - 1] == '\n') break;
    }

    buf[total] = '\0';
    *reply = buf;
    return total;
}

int readHeaderTCP(int fd, char* code, char* status, char* fsize){
    char* fields[] = {code, status, fsize};
    size_t maxLen[] = {HEADER_CODE_LENGTH, HEADER_STATUS_LENGTH, HEADER_FSIZE_LENGTH};
    int field = 0;
    size_t len = 0;

    while (1){
        char c;
        ssize_t bytesRead = read(fd, &c, 1);
        if (bytesRead == 0) return READ_HEADER_ERROR; //peer closed mid-header
        if (bytesRead == -1){
            if (errno == EAGAIN || errno == EWOULDBLOCK){
                printf(PEER_TIMEOUT_MESSAGE);
                return RECV_TIMEOUT_ERROR;
            }
            printf(RECV_TCP_ERROR_MESSAGE);
            return RECV_TCP_ERROR;
        }

        if (c == ' ' || c == '\n'){
            fields[field][len] = '\0';
            field++;
            len = 0;
            //NOK and ERR replies end in \n, an OK header ends at the space after Fsize
            if (c == '\n' || field == 3) return field;
            continue;
        }

        if (len == maxLen[field]) return READ_HEADER_ERROR; //field longer than the protocol allows
        fields[field][len++] = c;
    }
}

int recvFileTCP(int fd, int outFd, size_t fsize){
    char buf[FILE_CHUNK_SIZE];
    size_t remaining = fsize;

    while (remaining > 0){
        //Never asks for more than is left, so the \n after the data stays unread
        size_t bytesToRead = remaining < sizeof(buf) ? remaining : sizeof(buf);
        ssize_t bytesRead = read(fd, buf, bytesToRead);
        if (bytesRead == 0){
            printf(PEER_CLOSED_MESSAGE);
            return RECV_TCP_ERROR;
        }
        if (bytesRead == -1){
            if (errno == EAGAIN || errno == EWOULDBLOCK){
                printf(PEER_TIMEOUT_MESSAGE);
                return RECV_TIMEOUT_ERROR;
            }
            printf(RECV_TCP_ERROR_MESSAGE);
            return RECV_TCP_ERROR;
        }

        size_t written = 0;
        while (written < (size_t) bytesRead){
            ssize_t w = write(outFd, buf + written, bytesRead - written);
            if (w <= 0){
                printf(FILE_WRITE_ERROR_MESSAGE);
                return FILE_WRITE_ERROR;
            }
            written += w;
        }
        remaining -= bytesRead;
    }
    return fsize;
}

int recvRequestTCP(int fd, char* buf, size_t size){
    size_t len = 0;
    while (1){
        char c;
        ssize_t bytesRead = read(fd, &c, 1);
        if (bytesRead == 0) return RECV_TCP_ERROR; //Peer left without a request, nothing to report
        if (bytesRead == -1){
            if (errno == EAGAIN || errno == EWOULDBLOCK){
                printf(PEER_REQUEST_TIMEOUT_MESSAGE);
                return RECV_TIMEOUT_ERROR;
            }
            printf(RECV_TCP_ERROR_MESSAGE);
            return RECV_TCP_ERROR;
        }

        if (c == '\n'){
            buf[len] = '\0';
            return len;
        }
        if (len == size - 1) return READ_REQUEST_ERROR; //Longer than any request we answer
        buf[len++] = c;
    }
}

int sendFileTCP(int fd, int inFd, size_t fsize){
    char buf[FILE_CHUNK_SIZE];
    size_t remaining = fsize;

    while (remaining > 0){
        size_t bytesToRead = remaining < sizeof(buf) ? remaining : sizeof(buf);
        ssize_t bytesRead = read(inFd, buf, bytesToRead);
        //0 means the file shrank after its size was sent, so the promised bytes cannot be delivered
        if (bytesRead <= 0){
            printf(FILE_READ_ERROR_MESSAGE);
            return FILE_READ_ERROR;
        }
        if (sendTCP(fd, buf, bytesRead) == SEND_TCP_ERROR) return SEND_TCP_ERROR;
        remaining -= bytesRead;
    }
    return fsize;
}
