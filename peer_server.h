#ifndef PEER_SERVER_H
#define PEER_SERVER_H

#include "client_main.h"

//Accepts the pending connection on cInfo.listenfd and serves it
void accept_peer(connection_info cInfo);

#endif
