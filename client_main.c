#include "net.h"
#include "parser.h"
#include "client_main.h"

#include <signal.h>


int main(int argc, char* argv[]){
    //A peer closing mid-transfer must fail the write instead of killing the program
    signal(SIGPIPE, SIG_IGN);
    //Finished server children are reaped by the kernel instead of lingering as zombies
    signal(SIGCHLD, SIG_IGN);

    connection_info cInfo = setup_client(argc, argv);
    if (connectUDP(&cInfo) == UDP_CONNECT_ERROR) return -1;
    if (listenTCP(&cInfo) ==  TCP_LISTEN_ERROR){disconnectUDP(cInfo.sockfd); return -1;}
    read_commands(cInfo);
    disconnectTCP(cInfo.listenfd);
    disconnectUDP(cInfo.sockfd);
    return 0;
}