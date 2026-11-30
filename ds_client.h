#ifndef DS_CLIENT_H
#define DS_CLIENT_H

#include "client_main.h"
#include <stddef.h>

//Returned by any client_* call when the DS did not reply in time.
//Shared across all commands, so it must not collide with their status codes.
#define DS_TIMEOUT -2

//Returned by any client_* call when the request never left the machine.
//net.c already told the user, so callers should stay silent about it.
#define REQUEST_NOT_SENT -3

//Returned by any client_* call when the request went out but the reply could
//not be read. net.c already told the user, so callers stay silent about it.
#define REPLY_NOT_RECEIVED -4

#define PROTOCOL_ERROR -5
#define UNEXPECTED_REPLY -6

//LOGIN CODES
#define LOGIN_ERROR -1
#define LOGIN_SUCCESS 0
#define LOGIN_WRONG_PASSWORD 1
#define LOGIN_NEW_USER 2

//LOGOUT CODES
#define LOGOUT_ERROR -1
#define LOGOUT_SUCCESS 0
#define LOGOUT_NOT_SIGNED_IN 1
#define LOGOUT_NOT_REGISTERED 2
#define LOGOUT_WRONG_PASSWORD 3

//UNREGISTER CODES
#define UNREGISTER_ERROR -1
#define UNREGISTER_SUCCESS 0
#define UNREGISTER_NOT_SIGNED_IN 1
#define UNREGISTER_NOT_REGISTERED 2
#define UNREGISTER_WRONG_PASSWORD 3

//PUBLISH CODES
#define PUBLISH_ERROR -1
#define PUBLISH_SUCCESS 0
#define PUBLISH_NOT_SIGNED_IN 1
#define PUBLISH_NOT_REGISTERED 2
#define PUBLISH_WRONG_PASSWORD 3
#define PUBLISH_FAILED 4

//REMOVE CODES
#define REMOVE_FILE_ERROR -1
#define REMOVE_FILE_SUCCESS 0
#define REMOVE_FILE_NOT_SIGNED_IN 1
#define REMOVE_FILE_NOT_REGISTERED 2
#define REMOVE_FILE_WRONG_PASSWORD 3
#define REMOVE_FILE_FAILED 4

//LIST CODES
#define LIST_FILE_ERROR -1
#define LIST_FILE_SUCCESS 0
#define LIST_FILE_NO_RESOURCES 1

//VERSIONS CODES
#define VERSIONS_ERROR -1
#define VERSIONS_SUCCESS 0
#define VERSIONS_NO_PEERS 1

//WHERE CODES
#define WHERE_ERROR -1
#define WHERE_SUCCESS 0
#define WHERE_UNAVAILABLE 1

//GET CODES
#define GET_ERROR -1
#define GET_SUCCESS 0
#define GET_NOT_AVAILABLE 1
#define GET_FILE_ERROR 2

//Appended to the filename while a download is in progress
#define PARTIAL_FILE_SUFFIX ".part"

//Dotted IPv4 address of up to 15 characters and port of up to 5 digits, each plus the terminator
#define IP_BUFFER_SIZE 16
#define PORT_BUFFER_SIZE 6

int client_login(connection_info cInfo, user_info uInfo);

int client_logout(connection_info cInfo, user_info uInfo);

int client_unregister(connection_info cInfo, user_info uInfo);

int client_publish(connection_info cInfo, user_info uInfo, file_info fInfo);

int client_remove_file(connection_info cInfo, user_info uInfo, char* filename);

//On LIST_FILE_SUCCESS, *reply points to a heap buffer holding the whole RLS
//reply, which the CALLER MUST free. On every other return *reply is NULL.
int client_list_file(connection_info cInfo, char** reply);

//On VERSIONS_SUCCESS, *reply points to a heap buffer holding the whole RVR
//reply, which the CALLER MUST free. On every other return *reply is NULL.
int client_versions(connection_info cInfo, char* filename, char** reply);

//On WHERE_SUCCESS copies the peer's address into IP and port (IP_BUFFER_SIZE and PORT_BUFFER_SIZE bytes)
int client_where(connection_info cInfo, char* UID, char* filename, char* IP, char* port);

//Downloads filename from peer.ip:peer.port; on GET_SUCCESS *fsize is its size, otherwise no file changes
int client_get(connection_info peer, char* filename, size_t* fsize);

#endif
