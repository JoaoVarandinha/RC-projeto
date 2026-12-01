#include "peer_server.h"
#include "net.h"
#include "parser.h"
#include "protocol.h"
#include "validation.h"
#include "messages.h"

#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/socket.h>

static void send_reply(int fd, const char* reply){
    sendTCP(fd, reply, strlen(reply));
}

//Answers one GET on fd
static void serve_get(int fd){
    char request[MAX_INSTRUCTION_LENGTH];
    int len = recvRequestTCP(fd, request, sizeof(request));
    if (len == READ_REQUEST_ERROR){
        send_reply(fd, ANS_ERROR "\n");
        return;
    }
    if (len < 0) return;

    char* space = strchr(request, ' ');
    if (space != NULL) *space = '\0';
    if (strcmp(request, REQ_GET)){
        send_reply(fd, ANS_ERROR "\n");
        return;
    }

    char* filename = space != NULL ? space + 1 : NULL;
    if (!is_valid_filename(filename)){
        send_reply(fd, ANS_GET " " ANS_ERROR "\n");
        return;
    }

    int fileFd = open(filename, O_RDONLY);
    struct stat st;
    if (fileFd == -1 || fstat(fileFd, &st) == -1 || !S_ISREG(st.st_mode) || st.st_size > MAX_FSIZE){
        if (fileFd != -1) close(fileFd);
        send_reply(fd, ANS_GET " NOK\n");
        return;
    }

    char header[MAX_INSTRUCTION_LENGTH];
    snprintf(header, sizeof(header), "%s OK %lld ", ANS_GET, (long long) st.st_size);
    if (sendTCP(fd, header, strlen(header)) != SEND_TCP_ERROR &&
        sendFileTCP(fd, fileFd, st.st_size) >= 0){
        send_reply(fd, "\n");
    }
    close(fileFd);
}

void accept_peer(connection_info cInfo){
    int fd = acceptTCP(cInfo.listenfd);
    if (fd == TCP_ACCEPT_ERROR) return;

    pid_t pid = fork();
    if (pid == -1){
        printf(FORK_ERROR_MESSAGE);
        close(fd);
        return;
    }

    if (pid == 0){
        close(cInfo.listenfd);
        close(cInfo.sockfd);
        serve_get(fd);

        //Lets the requester close first, so our close cannot reset an ERR still in flight
        shutdown(fd, SHUT_WR);
        char discard[64];
        while (read(fd, discard, sizeof(discard)) > 0);
        close(fd);

        //_exit skips stdio cleanup, which would rewind the stdin file position this child shares with the parent
        fflush(stdout);
        _exit(0);
    }

    //The child has its own copy, and the connection only closes once both are gone
    close(fd);
}
