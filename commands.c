#include "commands.h"
#include "messages.h"
#include "validation.h"
#include "protocol.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <limits.h>

user_info session;

void clear_session() {
    session.UID[0] = '\0';
    session.password[0] = '\0';
}

int process_command(connection_info cInfo, char* command){
    char *cmdToken = strtok(command, " \n");
    if (cmdToken == NULL) return 0;

    if (strcmp(cmdToken, "login") == 0){
        char* UID = strtok(NULL, " \n");
        char* password = strtok(NULL, " \n");
        login(cInfo, UID, password);
    }

    else if (strcmp(cmdToken, "logout") == 0){
        logout(cInfo);
    }

    else if (strcmp(cmdToken, "unregister") == 0){
        unregister(cInfo);
    }

    else if (strcmp(cmdToken, "publish") == 0){
        char* filename = strtok(NULL, " \n");
        char* label = strtok(NULL, " \n");
        publish(cInfo, filename, label);
    }

    else if (strcmp(cmdToken, "remove") == 0){
        char* filename = strtok(NULL, " \n");
        remove_file(cInfo, filename);
    }

    else if (strcmp(cmdToken, "list") == 0){
        list_file(cInfo);
    }

    else if (strcmp(cmdToken, "versions") == 0){
        char* filename = strtok(NULL, " \n");
        versions(cInfo, filename);
    }

    else if (strcmp(cmdToken, "where") == 0){
        char* filename = strtok(NULL, " \n");
        char* UID = strtok(NULL, " \n");
        where(cInfo, filename, UID);
    }

    else if (strcmp(cmdToken, "get") == 0){
        char* filename = strtok(NULL, " \n");
        get(cInfo, filename);
    }

    else if (strcmp(cmdToken, "exit") == 0){
        if (isLoggedIn(session)) printf(ALREADY_SIGNED_IN_MESSAGE);
        else return EXIT_CODE;
    }

    else {
        printf(UNKNOWN_COMMAND_MESSAGE, command);
    }
    return 0;
}

void login(connection_info cInfo, char* UID, char* password){
    if (!is_valid_login(session, UID, password)) return;

    user_info uInfo;
    strcpy(uInfo.UID, UID);
    strcpy(uInfo.password, password);

    int response = client_login(cInfo, uInfo);
    switch(response){
        case(PROTOCOL_ERROR):printf(DS_PROTOCOL_NOT_FOUND_MESSAGE); return;
        case(UNEXPECTED_REPLY):printf(DS_UNEXPECTED_REPLY_MESSAGE); return;
        case(LOGIN_ERROR):printf(LOGIN_ERROR_MESSAGE); return;
        case(LOGIN_SUCCESS):printf(LOGIN_SUCCESS_MESSAGE); break;
        case(LOGIN_NEW_USER):printf(LOGIN_NEW_USER_MESSAGE); break;
        case(LOGIN_WRONG_PASSWORD):printf(LOGIN_WRONG_PASSWORD_MESSAGE); return;
        default: return; //net.c already reported the network failures
    }
    session = uInfo;
}

void logout(connection_info cInfo){
    if (!is_valid_logout(session)) return;

    int response = client_logout(cInfo, session);
    switch(response){
        case(PROTOCOL_ERROR):printf(DS_PROTOCOL_NOT_FOUND_MESSAGE); return;
        case(UNEXPECTED_REPLY):printf(DS_UNEXPECTED_REPLY_MESSAGE); return;
        case(LOGOUT_ERROR):printf(LOGOUT_ERROR_MESSAGE); return;
        case(LOGOUT_SUCCESS):printf(LOGOUT_SUCCESS_MESSAGE); break;
        case(LOGOUT_NOT_SIGNED_IN):printf(NOT_SIGNED_IN_MESSAGE); break;
        case(LOGOUT_NOT_REGISTERED):printf(NOT_REGISTERED_MESSAGE); break;
        case(LOGOUT_WRONG_PASSWORD):printf(WRONG_PASSWORD_MESSAGE);break;
        default: return; //net.c already reported the network failures
    }

    clear_session();
}

void unregister(connection_info cInfo){
    if (!is_valid_unregister(session)) return;

    int response = client_unregister(cInfo, session);
    switch(response){
        case(PROTOCOL_ERROR):printf(DS_PROTOCOL_NOT_FOUND_MESSAGE); return;
        case(UNEXPECTED_REPLY):printf(DS_UNEXPECTED_REPLY_MESSAGE); return;
        case(UNREGISTER_ERROR):printf(UNREGISTER_ERROR_MESSAGE); return;
        case(UNREGISTER_SUCCESS):printf(UNREGISTER_SUCCESS_MESSAGE); break;
        case(UNREGISTER_NOT_SIGNED_IN):printf(NOT_SIGNED_IN_MESSAGE); break;
        case(UNREGISTER_NOT_REGISTERED):printf(NOT_REGISTERED_MESSAGE); break;
        case(UNREGISTER_WRONG_PASSWORD):printf(WRONG_PASSWORD_MESSAGE); break;
        default: return; //net.c already reported the network failures
    }
    clear_session();
}

void publish(connection_info cInfo, char* filename, char* label){
    if (!is_valid_publish(session, filename, label)) return;

    struct stat st;
    if (stat(filename, &st) != 0 || !S_ISREG(st.st_mode)){
        printf(FILE_NOT_FOUND_MESSAGE);
        return;
    }

    if (st.st_size > MAX_FSIZE){
        printf(INVALID_FSIZE_MESSAGE);
        return;
    }

    file_info fInfo;
    fInfo.filesize = st.st_size;
    strcpy(fInfo.filename, filename);
    strcpy(fInfo.label, label);

    int response = client_publish(cInfo, session, fInfo);
    switch(response){
        case(PROTOCOL_ERROR):printf(DS_PROTOCOL_NOT_FOUND_MESSAGE); return;
        case(UNEXPECTED_REPLY):printf(DS_UNEXPECTED_REPLY_MESSAGE); return;
        case(PUBLISH_ERROR):printf(PUBLISH_ERROR_MESSAGE); return;
        case(PUBLISH_SUCCESS):printf(PUBLISH_SUCCESS_MESSAGE); return;
        case(PUBLISH_NOT_SIGNED_IN):printf(NOT_SIGNED_IN_MESSAGE); break;
        case(PUBLISH_NOT_REGISTERED):printf(NOT_REGISTERED_MESSAGE); break;
        case(PUBLISH_WRONG_PASSWORD):printf(WRONG_PASSWORD_MESSAGE); break;
        case(PUBLISH_FAILED):printf(PUBLISH_FAILED_MESSAGE); return;
        default: return; //net.c already reported the network failures
    }

    clear_session();
}

void remove_file(connection_info cInfo, char* filename){
    if (!is_valid_remove_file(session, filename)) return;

    int response = client_remove_file(cInfo, session, filename);
    switch(response){
        case(PROTOCOL_ERROR):printf(DS_PROTOCOL_NOT_FOUND_MESSAGE); return;
        case(UNEXPECTED_REPLY):printf(DS_UNEXPECTED_REPLY_MESSAGE); return;
        case(REMOVE_FILE_ERROR):printf(REMOVE_FILE_ERROR_MESSAGE); return;
        case(REMOVE_FILE_SUCCESS):printf(REMOVE_FILE_SUCCESS_MESSAGE); return;
        case(REMOVE_FILE_NOT_SIGNED_IN):printf(NOT_SIGNED_IN_MESSAGE); break;
        case(REMOVE_FILE_NOT_REGISTERED):printf(NOT_REGISTERED_MESSAGE); break;
        case(REMOVE_FILE_WRONG_PASSWORD):printf(WRONG_PASSWORD_MESSAGE); break;
        case(REMOVE_FILE_FAILED):printf(REMOVE_FILE_NO_RESOURCES_MESSAGE); return;
        default: return; //net.c already reported the network failures
    }

    clear_session();
}

void list_file(connection_info cInfo){
    char* reply;
    int response = client_list_file(cInfo, &reply);
    switch(response){
        case(PROTOCOL_ERROR):printf(DS_PROTOCOL_NOT_FOUND_MESSAGE); return;
        case(UNEXPECTED_REPLY):printf(DS_UNEXPECTED_REPLY_MESSAGE); return;
        case(LIST_FILE_ERROR):printf(LIST_FILE_ERROR_MESSAGE); return;
        case(LIST_FILE_SUCCESS): break;
        case(LIST_FILE_NO_RESOURCES):printf(LIST_FILE_NO_RESOURCES_MESSAGE); return;
        default: return; //net.c already reported the network failures
    }

    char* token = strtok(reply, " \n"); //RLS
    token = strtok(NULL, " \n");        //OK

    while((token = strtok(NULL, " \n")) != NULL){

        printf("\n%s\n", token);
    }

    free(reply);
}

void versions(connection_info cInfo, char* filename){
    if (!is_valid_versions(filename)) return;

    char *reply = NULL;
    int response = client_versions(cInfo, filename, &reply);

    switch(response){
        case(PROTOCOL_ERROR):printf(DS_PROTOCOL_NOT_FOUND_MESSAGE); return;
        case(UNEXPECTED_REPLY):printf(DS_UNEXPECTED_REPLY_MESSAGE); return;
        case(VERSIONS_ERROR): printf(VERSIONS_ERROR_MESSAGE); return;
        case(VERSIONS_SUCCESS): break;
        case(VERSIONS_NO_PEERS): printf(VERSIONS_NO_PEERS_MESSAGE); return;
        default: return; //net.c already reported the network failures
    }

    char *originalReply = reply;
    strtok(reply, " ");
    strtok(NULL, " ");
    while(true){
        char *UID = strtok(NULL, " \n");
        char *Fsize = strtok(NULL, " \n");
        char *label = strtok(NULL, " \n");
        char *pubTime = strtok(NULL, " \n");
        char *availability = strtok(NULL, " \n");
        if (!is_valid_version_reply(UID, Fsize, label, pubTime, availability)) break;
        
        if (!strcmp(availability,AVAILABLE)) availability = "Available";
        else availability = "Not Available";

        char readable_time[20];
        int year, month, day, hour, minute, second;

        // 2. Parse pubTime and format it into our separate buffer
        if (pubTime != NULL && sscanf(pubTime, "%4d%2d%2d-%2d%2d%2d", &year, &month, &day, &hour, &minute, &second) == 6) {
            snprintf(readable_time, sizeof(readable_time), "%02d-%02d-%04d %02d:%02d:%02d", 
                    day, month, year, hour, minute, second);
        } else {
            snprintf(readable_time, sizeof(readable_time), "%s", "N/A");
        }

        printf("\nUser: %s\nFile Size: %s\nMetaData: %s\nPublication Time: %s\nAvailability: %s\n", UID, Fsize, label, readable_time, availability);
    }
    free(originalReply);
    return;
}

void where(connection_info cInfo, char* filename, char* UID){
    if (!is_valid_where(filename, UID)) return;

    char IP[IP_BUFFER_SIZE], port[PORT_BUFFER_SIZE];
    int response = client_where(cInfo, UID, filename, IP, port);
    switch(response){
        case(PROTOCOL_ERROR):printf(DS_PROTOCOL_NOT_FOUND_MESSAGE); return;
        case(UNEXPECTED_REPLY):printf(DS_UNEXPECTED_REPLY_MESSAGE); return;
        case(WHERE_ERROR):printf(WHERE_ERROR_MESSAGE); return;
        case(WHERE_SUCCESS):printf(WHERE_SUCCESS_MESSAGE, UID, filename, IP, port); return;
        case(WHERE_UNAVAILABLE):printf(WHERE_UNAVAILABLE_MESSAGE); return;
        default: return; //net.c already reported the network failures
    }
}

//Locates UID with WHR and downloads filename from it, returning true when no other peer should be tried
static bool get_from_peer(connection_info cInfo, char* filename, char* UID){
    char IP[IP_BUFFER_SIZE], port[PORT_BUFFER_SIZE];
    int response = client_where(cInfo, UID, filename, IP, port);
    switch(response){
        case(PROTOCOL_ERROR):printf(DS_PROTOCOL_NOT_FOUND_MESSAGE); return false;
        case(UNEXPECTED_REPLY):printf(DS_UNEXPECTED_REPLY_MESSAGE); return false;
        case(WHERE_ERROR):printf(WHERE_ERROR_MESSAGE); return false;
        case(WHERE_SUCCESS): break;
        case(WHERE_UNAVAILABLE):printf(GET_PEER_UNAVAILABLE_MESSAGE, UID); return false;
        default: return false; //net.c already reported the network failures
    }

    printf(GET_REQUEST_MESSAGE, filename, UID, IP, port);
    connection_info peer = cInfo;
    peer.ip = IP;
    peer.port = port;

    size_t fsize;
    response = client_get(peer, filename, &fsize);
    switch(response){
        case(PROTOCOL_ERROR):printf(GET_PEER_PROTOCOL_NOT_FOUND_MESSAGE, UID); return false;
        case(UNEXPECTED_REPLY):printf(GET_PEER_UNEXPECTED_REPLY_MESSAGE, UID); return false;
        case(GET_ERROR):printf(GET_ERROR_MESSAGE, UID); return false;
        case(GET_SUCCESS): break;
        case(GET_NOT_AVAILABLE):printf(GET_PEER_UNAVAILABLE_MESSAGE, UID); return false;
        case(GET_FILE_ERROR): return true; //Already reported, and another peer would hit the same disk
        default: return false; //net.c already reported the network failures
    }

    char cwd[PATH_MAX];
    if (getcwd(cwd, sizeof(cwd)) == NULL) strcpy(cwd, ".");
    printf(GET_SUCCESS_MESSAGE, filename, UID, fsize, cwd, filename);
    return true;
}

void get(connection_info cInfo, char* filename){
    if (!is_valid_get(filename)) return;

    char *reply = NULL;
    int response = client_versions(cInfo, filename, &reply);
    switch(response){
        case(PROTOCOL_ERROR):printf(DS_PROTOCOL_NOT_FOUND_MESSAGE); return;
        case(UNEXPECTED_REPLY):printf(DS_UNEXPECTED_REPLY_MESSAGE); return;
        case(VERSIONS_ERROR): printf(VERSIONS_ERROR_MESSAGE); return;
        case(VERSIONS_SUCCESS): break;
        case(VERSIONS_NO_PEERS): printf(VERSIONS_NO_PEERS_MESSAGE); return;
        default: return; //net.c already reported the network failures
    }

    //strtok_r, since client_where's strtok would otherwise lose our place in the reply
    char* rest;
    strtok_r(reply, " ", &rest);
    strtok_r(NULL, " ", &rest);
    bool done = false;
    while(!done){
        char *UID = strtok_r(NULL, " \n", &rest);
        char *Fsize = strtok_r(NULL, " \n", &rest);
        char *label = strtok_r(NULL, " \n", &rest);
        char *pubTime = strtok_r(NULL, " \n", &rest);
        char *availability = strtok_r(NULL, " \n", &rest);
        if (!is_valid_version_reply(UID, Fsize, label, pubTime, availability)) break;

        if (strcmp(availability, AVAILABLE)) continue;
        //Our own server cannot answer while this command blocks waiting for it
        if (isLoggedIn(session) && strcmp(UID, session.UID) == 0) continue;

        done = get_from_peer(cInfo, filename, UID);
    }

    if (!done) printf(GET_NO_PEER_MESSAGE);
    free(reply);
}
