#include "parser.h"
#include "commands.h"
#include "messages.h"
#include "validation.h"
#include "peer_server.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <errno.h>
#include <unistd.h>
#include <sys/select.h>

connection_info setup_client(int argc, char* argv[]){
    int opt;

    connection_info cInfo;
    cInfo.peerport = NULL;
    cInfo.ip = DEFAULT_DSIP;
    cInfo.port = DEFAULT_DSPORT;

    while ((opt = getopt(argc, argv, "m:n:p:")) != -1){
        switch (opt){
            case 'm': cInfo.peerport = optarg; break;
            case 'n': cInfo.ip = optarg; break;
            case 'p': cInfo.port = optarg; break;
            default: break;
        }
    }

    if (cInfo.peerport == NULL){
        printf(PEERPORT_MISSING_MESSAGE);
        exit(-1);
    }

    if (!is_valid_PORT(cInfo.peerport)){
        printf(INVALID_PEERPORT_MESSAGE);
        exit(-1);
    }

    if (!is_valid_IP(cInfo.ip)){
        printf(INVALID_DSIP_MESSAGE);
        exit(-1);
    }

    if (!is_valid_PORT(cInfo.port)){
        printf(INVALID_DSPORT_MESSAGE);
        exit(-1);
    }
    return cInfo;
}

void read_commands(connection_info cInfo){
    char buf[MAX_INSTRUCTION_LENGTH];

    int maxfd = cInfo.listenfd > STDIN_FILENO ? cInfo.listenfd : STDIN_FILENO;

    printf("Enter command: ");
    fflush(stdout);
    while (true){
        fd_set readfds;
        FD_ZERO(&readfds);
        FD_SET(STDIN_FILENO, &readfds);
        FD_SET(cInfo.listenfd, &readfds);

        if (select(maxfd + 1, &readfds, NULL, NULL, NULL) == -1){
            if (errno == EINTR) continue; //A signal interrupted the wait, not an error
            printf(SELECT_ERROR_MESSAGE);
            return;
        }

        if (FD_ISSET(cInfo.listenfd, &readfds)) accept_peer(cInfo);

        if (FD_ISSET(STDIN_FILENO, &readfds)){
            if (fgets(buf, sizeof(buf), stdin) == NULL) break;

            //A line fgets could not fit would otherwise come back as a second command
            if (strchr(buf, '\n') == NULL && strlen(buf) == sizeof(buf) - 1){
                int c;
                while ((c = getchar()) != '\n' && c != EOF);
                printf(COMMAND_TOO_LONG_MESSAGE);
            }
            else if (process_command(cInfo, buf) == EXIT_CODE) break;
            printf("\nEnter command: ");
            fflush(stdout);
        }
    }
}
