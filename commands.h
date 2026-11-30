#ifndef COMMANDS_H
#define COMMANDS_H

#include "client_main.h"
#include "ds_client.h"
#include "parser.h"
#include <stdbool.h>

#define EXIT_CODE -1

int process_command(connection_info cInfo, char* command);

void login(connection_info cInfo, char* UID, char* password);

void logout(connection_info cInfo);

void unregister(connection_info cInfo);

void publish(connection_info cInfo, char* filename, char* label);

void remove_file(connection_info cInfo, char* filename);

void list_file(connection_info cInfo);

void versions(connection_info cInfo, char* filename);

void where(connection_info cInfo, char* filename, char* UID);

void get(connection_info cInfo, char* filename);

#endif