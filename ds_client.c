#include "ds_client.h"
#include "net.h"
#include "protocol.h"
#include "parser.h"
#include "validation.h"
#include "messages.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>

int client_login(connection_info cInfo, user_info uInfo){
    char request[MAX_INSTRUCTION_LENGTH];
    snprintf(request, sizeof(request), "%s %s %s %s\n", REQ_LOGIN, uInfo.UID, uInfo.password, cInfo.peerport);

    char buf[MAX_INSTRUCTION_LENGTH];
    memset(buf, 0, sizeof(buf));

    int received = requestUDP(cInfo.sockfd, request, strlen(request), buf, sizeof(buf) - 1);
    if (received == SEND_UDP_ERROR) return REQUEST_NOT_SENT;
    if (received == RECV_TIMEOUT_ERROR) return DS_TIMEOUT;
    if (received == RECV_UDP_ERROR) return REPLY_NOT_RECEIVED;

    char* token = strtok(buf, " \n");
    if (token == NULL) return UNEXPECTED_REPLY;
    if (strcmp(token, ANS_ERROR) == 0) return PROTOCOL_ERROR;
    if (strcmp(token, ANS_LOGIN)) return UNEXPECTED_REPLY;


    char* status = strtok(NULL, " \n");
    if (status == NULL) return UNEXPECTED_REPLY;

    if (strcmp(status, "OK") == 0) return LOGIN_SUCCESS;
    if (strcmp(status, "NOK") == 0) return LOGIN_WRONG_PASSWORD;
    if (strcmp(status, "REG") == 0) return LOGIN_NEW_USER;
    if (strcmp(status, ANS_ERROR) == 0) return LOGIN_ERROR;
    return UNEXPECTED_REPLY;
}

int client_logout(connection_info cInfo, user_info uInfo){
    char request[MAX_INSTRUCTION_LENGTH];
    snprintf(request, sizeof(request), "%s %s %s\n", REQ_LOGOUT, uInfo.UID, uInfo.password);

    char buf[MAX_INSTRUCTION_LENGTH];
    memset(buf, 0, sizeof(buf));

    int received = requestUDP(cInfo.sockfd, request, strlen(request), buf, sizeof(buf) - 1);
    if (received == SEND_UDP_ERROR) return REQUEST_NOT_SENT;
    if (received == RECV_TIMEOUT_ERROR) return DS_TIMEOUT;
    if (received == RECV_UDP_ERROR) return REPLY_NOT_RECEIVED;

    char* token = strtok(buf, " \n");
    if (token == NULL) return UNEXPECTED_REPLY;
    if (strcmp(token, ANS_ERROR) == 0) return PROTOCOL_ERROR;
    if (strcmp(token, ANS_LOGOUT)) return UNEXPECTED_REPLY;

    char* status = strtok(NULL, " \n");
    if (status == NULL) return UNEXPECTED_REPLY;

    if (strcmp(status, "OK") == 0) return LOGOUT_SUCCESS;
    if (strcmp(status, "NLG") == 0) return LOGOUT_NOT_SIGNED_IN;
    if (strcmp(status, "UNR") == 0) return LOGOUT_NOT_REGISTERED;
    if (strcmp(status, "WRP") == 0) return LOGOUT_WRONG_PASSWORD;
    if (strcmp(status, ANS_ERROR) == 0) return LOGOUT_ERROR;
    return UNEXPECTED_REPLY;
}

int client_unregister(connection_info cInfo, user_info uInfo){
    char request[MAX_INSTRUCTION_LENGTH];
    snprintf(request, sizeof(request), "%s %s %s\n", REQ_UNREGISTER, uInfo.UID, uInfo.password);

    char buf[MAX_INSTRUCTION_LENGTH];
    memset(buf, 0, sizeof(buf));

    int received = requestUDP(cInfo.sockfd, request, strlen(request), buf, sizeof(buf) - 1);
    if (received == SEND_UDP_ERROR) return REQUEST_NOT_SENT;
    if (received == RECV_TIMEOUT_ERROR) return DS_TIMEOUT;
    if (received == RECV_UDP_ERROR) return REPLY_NOT_RECEIVED;

    char* token = strtok(buf, " \n");
    if (token == NULL) return UNEXPECTED_REPLY;
    if (strcmp(token, ANS_ERROR) == 0) return PROTOCOL_ERROR;
    if (strcmp(token, ANS_UNREGISTER)) return UNEXPECTED_REPLY;

    char* status = strtok(NULL, " \n");
    if (status == NULL) return UNEXPECTED_REPLY;

    if (strcmp(status, "OK") == 0) return UNREGISTER_SUCCESS;
    if (strcmp(status, "NOK") == 0) return UNREGISTER_NOT_SIGNED_IN;
    if (strcmp(status, "UNR") == 0) return UNREGISTER_NOT_REGISTERED;
    if (strcmp(status, "WRP") == 0) return UNREGISTER_WRONG_PASSWORD;
    if (strcmp(status, ANS_ERROR) == 0) return UNREGISTER_ERROR;
    return UNEXPECTED_REPLY;
}

int client_publish(connection_info cInfo, user_info uInfo, file_info fInfo){
    char request[MAX_INSTRUCTION_LENGTH];
    snprintf(request, sizeof(request), "%s %s %s %s %zu %s\n", REQ_PUBLISH, uInfo.UID, uInfo.password, fInfo.filename, fInfo.filesize, fInfo.label);

    char buf[MAX_INSTRUCTION_LENGTH];
    memset(buf, 0, sizeof(buf));

    int received = requestUDP(cInfo.sockfd, request, strlen(request), buf, sizeof(buf) - 1);
    if (received == SEND_UDP_ERROR) return REQUEST_NOT_SENT;
    if (received == RECV_TIMEOUT_ERROR) return DS_TIMEOUT;
    if (received == RECV_UDP_ERROR) return REPLY_NOT_RECEIVED;

    char* token = strtok(buf, " \n");
    if (token == NULL) return UNEXPECTED_REPLY;
    if (strcmp(token, ANS_ERROR) == 0) return PROTOCOL_ERROR;
    if (strcmp(token, ANS_PUBLISH)) return UNEXPECTED_REPLY;

    char* status = strtok(NULL, " \n");
    if (status == NULL) return UNEXPECTED_REPLY;

    if (strcmp(status, "OK") == 0) return PUBLISH_SUCCESS;
    if (strcmp(status, "NLG") == 0) return PUBLISH_NOT_SIGNED_IN;
    if (strcmp(status, "UNR") == 0) return PUBLISH_NOT_REGISTERED;
    if (strcmp(status, "WRP") == 0) return PUBLISH_WRONG_PASSWORD;
    if (strcmp(status, "NOK") == 0) return PUBLISH_FAILED;
    if (strcmp(status, ANS_ERROR) == 0) return PUBLISH_ERROR;
    return UNEXPECTED_REPLY;
}

int client_remove_file(connection_info cInfo, user_info uInfo, char* filename){
    char request[MAX_INSTRUCTION_LENGTH];
    snprintf(request, sizeof(request), "%s %s %s %s\n", REQ_REMOVE_FILE, uInfo.UID, uInfo.password, filename);

    char buf[MAX_INSTRUCTION_LENGTH];
    memset(buf, 0, sizeof(buf));

    int received = requestUDP(cInfo.sockfd, request, strlen(request), buf, sizeof(buf) - 1);
    if (received == SEND_UDP_ERROR) return REQUEST_NOT_SENT;
    if (received == RECV_TIMEOUT_ERROR) return DS_TIMEOUT;
    if (received == RECV_UDP_ERROR) return REPLY_NOT_RECEIVED;

    char* token = strtok(buf, " \n");
    if (token == NULL) return UNEXPECTED_REPLY;
    if (strcmp(token, ANS_ERROR) == 0) return PROTOCOL_ERROR;
    if (strcmp(token, ANS_REMOVE_FILE)) return UNEXPECTED_REPLY;

    char* status = strtok(NULL, " \n");
    if (status == NULL) return UNEXPECTED_REPLY;

    if (strcmp(status, "OK") == 0) return REMOVE_FILE_SUCCESS;
    if (strcmp(status, "NLG") == 0) return REMOVE_FILE_NOT_SIGNED_IN;
    if (strcmp(status, "UNR") == 0) return REMOVE_FILE_NOT_REGISTERED;
    if (strcmp(status, "WRP") == 0) return REMOVE_FILE_WRONG_PASSWORD;
    if (strcmp(status, "NOK") == 0) return REMOVE_FILE_FAILED;
    if (strcmp(status, ANS_ERROR) == 0) return REMOVE_FILE_ERROR;
    return UNEXPECTED_REPLY;
}

//sscanf reads without writing into reply, unlike strtok, so the file list stays
//intact for the caller
static int list_file_status(const char* reply){
    char prefix[8] = {0}, status[8] = {0};

    if (sscanf(reply, "%7s %7s", prefix, status) != 2) { //Can't be 0 because timeout would never let 0 data pass through
        if (strcmp(prefix, ANS_ERROR) == 0) return PROTOCOL_ERROR;
        return UNEXPECTED_REPLY;
    }
    if (strcmp(prefix, ANS_LIST_FILE)) return UNEXPECTED_REPLY;

    if (strcmp(status, "OK") == 0) return LIST_FILE_SUCCESS;
    if (strcmp(status, "NOK") == 0) return LIST_FILE_NO_RESOURCES;
    if (strcmp(status, ANS_ERROR) == 0) return LIST_FILE_ERROR;
    return UNEXPECTED_REPLY;
}

int client_list_file(connection_info cInfo, char** reply){
    *reply = NULL;

    char request[MAX_INSTRUCTION_LENGTH];
    snprintf(request, sizeof(request), "%s\n", REQ_LIST_FILE);

    //Allocated before sending, so a failure here cannot leave an unread reply
    //waiting in the socket for the next command to pick up
    char* buf = malloc(MAX_LIST_FILE_REPLY_LENGTH);
    if (buf == NULL) return LIST_FILE_ERROR;

    memset(buf, 0, MAX_LIST_FILE_REPLY_LENGTH);

    int received = requestUDP(cInfo.sockfd, request, strlen(request), buf, MAX_LIST_FILE_REPLY_LENGTH);
    if (received == SEND_UDP_ERROR){free(buf); return REQUEST_NOT_SENT;}
    if (received == RECV_TIMEOUT_ERROR){free(buf); return DS_TIMEOUT;}
    if (received == RECV_UDP_ERROR){free(buf); return REPLY_NOT_RECEIVED;}

    //A valid reply never reaches the last byte, but a malformed one that fills
    //the buffer would otherwise be left without a terminator
    buf[MAX_LIST_FILE_REPLY_LENGTH - 1] = '\0';

    int status = list_file_status(buf);

    if (status == LIST_FILE_SUCCESS) *reply = buf;
    else free(buf);

    return status;
}

//sscanf reads without writing into reply, unlike strtok, so the peer list stays
//intact for the caller
static int versions_status(const char* reply){
    char prefix[8] = {0}, status[8] = {0};

    if (sscanf(reply, "%7s %7s", prefix, status) != 2) {
        if (strcmp(prefix, ANS_ERROR) == 0) return PROTOCOL_ERROR;
        return UNEXPECTED_REPLY;
    }
    if (strcmp(prefix, ANS_VERSIONS)) return UNEXPECTED_REPLY;

    if (strcmp(status, "OK") == 0) return VERSIONS_SUCCESS;
    if (strcmp(status, "NOK") == 0) return VERSIONS_NO_PEERS;
    if (strcmp(status, ANS_ERROR) == 0) return VERSIONS_ERROR;
    return UNEXPECTED_REPLY;
}

int client_versions(connection_info cInfo, char* filename, char** reply){
    *reply = NULL;

    int fd = connectTCP(cInfo);
    if (fd == TCP_CONNECT_ERROR) return REQUEST_NOT_SENT;

    char request[MAX_INSTRUCTION_LENGTH];
    snprintf(request, sizeof(request), "%s %s\n", REQ_VERSIONS, filename);

    //Single exit from here on, so the socket and the buffer are released once
    int status;
    if (sendTCP(fd, request, strlen(request)) == SEND_TCP_ERROR){
        status = REQUEST_NOT_SENT;
    }
    else {
        char* received = NULL;
        int response = recvLineTCP(fd, &received);

        if (response == RECV_TIMEOUT_ERROR) status = DS_TIMEOUT;
        else if (response == RECV_TCP_ERROR) status = REPLY_NOT_RECEIVED;
        else {
            status = versions_status(received);
            if (status == VERSIONS_SUCCESS) *reply = received;
            else free(received);
        }
    }

    disconnectTCP(fd);
    return status;
}

int client_where(connection_info cInfo, char* UID, char* filename, char* IP, char* port){
    char request[MAX_INSTRUCTION_LENGTH];
    snprintf(request, sizeof(request), "%s %s %s\n", REQ_WHERE, filename, UID);

    char buf[MAX_INSTRUCTION_LENGTH];
    memset(buf, 0, sizeof(buf));

    int received = requestUDP(cInfo.sockfd, request, strlen(request), buf, sizeof(buf) - 1);
    if (received == SEND_UDP_ERROR) return REQUEST_NOT_SENT;
    if (received == RECV_TIMEOUT_ERROR) return DS_TIMEOUT;
    if (received == RECV_UDP_ERROR) return REPLY_NOT_RECEIVED;

    char* token = strtok(buf, " \n");
    if (token == NULL) return UNEXPECTED_REPLY;
    if (strcmp(token, ANS_ERROR) == 0) return PROTOCOL_ERROR;
    if (strcmp(token, ANS_WHERE)) return UNEXPECTED_REPLY;

    char* status = strtok(NULL, " \n");
    if (status == NULL) return UNEXPECTED_REPLY;
    
    if (strcmp(status, "OK") == 0){
        char* replyIP = strtok(NULL, " \n");
        char* replyPort = strtok(NULL, " \n");
        if (!is_valid_IP(replyIP) || !is_valid_PORT(replyPort)) return UNEXPECTED_REPLY;

        strcpy(IP, replyIP);
        strcpy(port, replyPort);
        return WHERE_SUCCESS;
    }
    if (strcmp(status, "NOK") == 0) return WHERE_UNAVAILABLE;
    if (strcmp(status, ANS_ERROR) == 0) return WHERE_ERROR;
    
    return UNEXPECTED_REPLY;
}

//Maps what readHeaderTCP read to a GET code. Only GET_SUCCESS leaves file data to read.
static int get_header_status(int fields, const char* code, const char* status, const char* fsize){
    if (fields == RECV_TIMEOUT_ERROR) return DS_TIMEOUT;
    if (fields == RECV_TCP_ERROR) return REPLY_NOT_RECEIVED;
    if (fields == READ_HEADER_ERROR) return UNEXPECTED_REPLY;

    if (strcmp(code, ANS_ERROR) == 0) return fields == 1 ? PROTOCOL_ERROR : UNEXPECTED_REPLY;
    if (strcmp(code, ANS_GET)) return UNEXPECTED_REPLY;

    if (fields == 2 && strcmp(status, "NOK") == 0) return GET_NOT_AVAILABLE;
    if (fields == 2 && strcmp(status, ANS_ERROR) == 0) return GET_ERROR;
    if (fields == 3 && strcmp(status, "OK") == 0 && is_valid_Fsize((char*) fsize)) return GET_SUCCESS;
    return UNEXPECTED_REPLY;
}

//Writes to filename.part and renames it only once complete, so a failed transfer leaves no partial file
static int receive_file(int fd, const char* filename, size_t fsize){
    char tmpName[MAX_INSTRUCTION_LENGTH];
    snprintf(tmpName, sizeof(tmpName), "%s%s", filename, PARTIAL_FILE_SUFFIX);

    int out = open(tmpName, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (out == -1){
        printf(FILE_WRITE_ERROR_MESSAGE);
        return GET_FILE_ERROR;
    }

    int status = GET_SUCCESS;
    int received = recvFileTCP(fd, out, fsize);
    if (received == RECV_TIMEOUT_ERROR) status = DS_TIMEOUT;
    else if (received == RECV_TCP_ERROR) status = REPLY_NOT_RECEIVED;
    else if (received == FILE_WRITE_ERROR) status = GET_FILE_ERROR;

    if (close(out) == -1 && status == GET_SUCCESS){
        printf(FILE_WRITE_ERROR_MESSAGE);
        status = GET_FILE_ERROR;
    }
    if (status == GET_SUCCESS && rename(tmpName, filename) == -1){
        printf(FILE_WRITE_ERROR_MESSAGE);
        status = GET_FILE_ERROR;
    }
    if (status != GET_SUCCESS) unlink(tmpName);
    return status;
}

int client_get(connection_info peer, char* filename, size_t* fsize){
    int fd = connectTCP(peer);
    if (fd == TCP_CONNECT_ERROR) return REQUEST_NOT_SENT;

    char request[MAX_INSTRUCTION_LENGTH];
    snprintf(request, sizeof(request), "%s %s\n", REQ_GET, filename);

    //Single exit from here on, so the socket is closed once
    int status;
    if (sendTCP(fd, request, strlen(request)) == SEND_TCP_ERROR){
        status = REQUEST_NOT_SENT;
    }
    else {
        char code[HEADER_CODE_LENGTH + 1], replyStatus[HEADER_STATUS_LENGTH + 1], replyFsize[HEADER_FSIZE_LENGTH + 1];
        int fields = readHeaderTCP(fd, code, replyStatus, replyFsize);
        status = get_header_status(fields, code, replyStatus, replyFsize);

        if (status == GET_SUCCESS){
            size_t size = atol(replyFsize);
            status = receive_file(fd, filename, size);
            if (status == GET_SUCCESS) *fsize = size;
        }
    }

    disconnectTCP(fd);
    return status;
}
