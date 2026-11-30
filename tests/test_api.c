// Tests for the client_* protocol functions in ds_client.c.
//
// Each case binds a real UDP socket on loopback to act as the DS, points a
// connection_info at it, and calls the real client_* function. That exercises
// message construction, sendto, recvfrom and reply parsing end to end.
//
// The mock DS runs in a forked child: the socket is bound before the fork, so a
// request sent by the parent is queued and waiting whenever the child gets
// scheduled. No sleeps or retries needed.
//
// Build and run from the project root:
//   gcc -Wall -o tests/test_api tests/test_api.c ds_client.c net.c && ./tests/test_api

#include "../ds_client.h"
#include "../net.h"
#include "../parser.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define TEST_UID "123456"
#define TEST_PASSWORD "abcdefgh"
#define TEST_PEERPORT "58000"
#define TEST_FILENAME "video.mp4"
#define TEST_LABEL "1080p"
#define TEST_FSIZE 1048576

typedef enum {
    CMD_LOGIN,
    CMD_LOGOUT,
    CMD_UNREGISTER,
    CMD_PUBLISH,
    CMD_REMOVE_FILE,
    CMD_WHERE
} command_kind;

static int checks = 0;
static int failures = 0;

//Filled in by client_where when a CMD_WHERE exchange succeeds
static char whereIP[IP_BUFFER_SIZE];
static char wherePort[PORT_BUFFER_SIZE];

//When set, exchange leaves this datagram waiting in the client socket before the request
static const char* staleReply = NULL;

static void check_int(const char* what, int got, int want){
    checks++;
    if (got != want){
        failures++;
        printf("  FAIL  %s: returned %d, expected %d\n", what, got, want);
    }
}

static void check_str(const char* what, const char* got, const char* want){
    checks++;
    if (strcmp(got, want) != 0){
        failures++;
        printf("  FAIL  %s:\n          sent     \"%s\"\n          expected \"%s\"\n", what, got, want);
    }
}

//Binds a UDP socket to an ephemeral loopback port and writes that port number
//into portOut, so the client can be aimed at it.
static int bind_mock_ds(char* portOut, size_t portOutLen){
    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd == -1){
        printf("could not create mock DS socket\n");
        exit(1);
    }

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = 0; //let the kernel pick a free port

    if (bind(sockfd, (struct sockaddr*) &addr, sizeof(addr)) == -1){
        printf("could not bind mock DS socket\n");
        exit(1);
    }

    socklen_t addrlen = sizeof(addr);
    getsockname(sockfd, (struct sockaddr*) &addr, &addrlen);
    snprintf(portOut, portOutLen, "%d", ntohs(addr.sin_port));
    return sockfd;
}

//Calls the client_* function under test with fixed credentials.
static int call_command(command_kind kind, connection_info cInfo){
    user_info uInfo;
    strcpy(uInfo.UID, TEST_UID);
    strcpy(uInfo.password, TEST_PASSWORD);

    file_info fInfo;
    strcpy(fInfo.filename, TEST_FILENAME);
    strcpy(fInfo.label, TEST_LABEL);
    fInfo.filesize = TEST_FSIZE;

    switch(kind){
        case CMD_LOGIN: return client_login(cInfo, uInfo);
        case CMD_LOGOUT: return client_logout(cInfo, uInfo);
        case CMD_UNREGISTER: return client_unregister(cInfo, uInfo);
        case CMD_PUBLISH: return client_publish(cInfo, uInfo, fInfo);
        case CMD_REMOVE_FILE: return client_remove_file(cInfo, uInfo, TEST_FILENAME);
        case CMD_WHERE: return client_where(cInfo, TEST_UID, TEST_FILENAME, whereIP, wherePort);
    }
    return 0;
}

//Runs one request/reply exchange against the mock DS.
//reply may be NULL, which makes the DS stay silent so the client times out.
//requestOut, when given, receives the exact bytes the client sent.
static int exchange(command_kind kind, const char* reply, char* requestOut, size_t requestOutLen){
    char port[8];
    int dsSocket = bind_mock_ds(port, sizeof(port));

    int requestPipe[2];
    if (pipe(requestPipe) == -1){
        printf("could not create pipe\n");
        exit(1);
    }

    pid_t pid = fork();
    if (pid == -1){
        printf("could not fork mock DS\n");
        exit(1);
    }

    if (pid == 0){
        //Mock DS: take one request, report it back, answer it
        close(requestPipe[0]);

        char request[MAX_INSTRUCTION_LENGTH];
        struct sockaddr_in from;
        socklen_t fromlen = sizeof(from);
        ssize_t n = recvfrom(dsSocket, request, sizeof(request) - 1, 0,
                             (struct sockaddr*) &from, &fromlen);
        if (n < 0) _exit(1);
        request[n] = '\0';

        if (write(requestPipe[1], request, n) != n) _exit(1);
        close(requestPipe[1]);

        if (reply != NULL){
            sendto(dsSocket, reply, strlen(reply), 0, (struct sockaddr*) &from, fromlen);
        }
        _exit(0);
    }

    //Parent: act as the User application
    close(requestPipe[1]);

    connection_info cInfo;
    cInfo.peerport = TEST_PEERPORT;
    cInfo.ip = "127.0.0.1";
    cInfo.port = port;
    connectUDP(&cInfo);

    if (staleReply != NULL){
        //The client socket only gets a port on its first send, so it is bound here to have one to aim at
        struct sockaddr_in clientAddr;
        memset(&clientAddr, 0, sizeof(clientAddr));
        clientAddr.sin_family = AF_INET;
        clientAddr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        socklen_t clientLen = sizeof(clientAddr);
        bind(cInfo.sockfd, (struct sockaddr*) &clientAddr, clientLen);
        getsockname(cInfo.sockfd, (struct sockaddr*) &clientAddr, &clientLen);

        int staleSocket = socket(AF_INET, SOCK_DGRAM, 0);
        sendto(staleSocket, staleReply, strlen(staleReply), 0, (struct sockaddr*) &clientAddr, clientLen);
        close(staleSocket);
    }

    int response = call_command(kind, cInfo);

    if (requestOut != NULL){
        ssize_t n = read(requestPipe[0], requestOut, requestOutLen - 1);
        requestOut[n < 0 ? 0 : n] = '\0';
    }

    close(requestPipe[0]);
    waitpid(pid, NULL, 0);
    disconnectUDP(cInfo.sockfd);
    close(dsSocket);
    return response;
}

//Checks the exact bytes each command puts on the wire against the spec
static void test_request_format(){
    printf("request format\n");
    char request[MAX_INSTRUCTION_LENGTH];

    exchange(CMD_LOGIN, "RLI OK\n", request, sizeof(request));
    check_str("LIN", request, "LIN " TEST_UID " " TEST_PASSWORD " " TEST_PEERPORT "\n");

    exchange(CMD_LOGOUT, "RLO OK\n", request, sizeof(request));
    check_str("LOU", request, "LOU " TEST_UID " " TEST_PASSWORD "\n");

    exchange(CMD_UNREGISTER, "RUR OK\n", request, sizeof(request));
    check_str("UNR", request, "UNR " TEST_UID " " TEST_PASSWORD "\n");

    exchange(CMD_PUBLISH, "RPB OK\n", request, sizeof(request));
    check_str("PUB", request, "PUB " TEST_UID " " TEST_PASSWORD " "
                              TEST_FILENAME " 1048576 " TEST_LABEL "\n");

    exchange(CMD_REMOVE_FILE, "RRM OK\n", request, sizeof(request));
    check_str("REM", request, "REM " TEST_UID " " TEST_PASSWORD " " TEST_FILENAME "\n");

    exchange(CMD_WHERE, "RWH NOK\n", request, sizeof(request));
    check_str("WHR", request, "WHR " TEST_FILENAME " " TEST_UID "\n");
}

static void test_login_replies(){
    printf("client_login replies\n");
    check_int("RLI OK", exchange(CMD_LOGIN, "RLI OK\n", NULL, 0), LOGIN_SUCCESS);
    check_int("RLI NOK", exchange(CMD_LOGIN, "RLI NOK\n", NULL, 0), LOGIN_WRONG_PASSWORD);
    check_int("RLI REG", exchange(CMD_LOGIN, "RLI REG\n", NULL, 0), LOGIN_NEW_USER);
    check_int("RLI ERR", exchange(CMD_LOGIN, "RLI ERR\n", NULL, 0), LOGIN_ERROR);
}

static void test_logout_replies(){
    printf("client_logout replies\n");
    check_int("RLO OK", exchange(CMD_LOGOUT, "RLO OK\n", NULL, 0), LOGOUT_SUCCESS);
    check_int("RLO NLG", exchange(CMD_LOGOUT, "RLO NLG\n", NULL, 0), LOGOUT_NOT_SIGNED_IN);
    check_int("RLO UNR", exchange(CMD_LOGOUT, "RLO UNR\n", NULL, 0), LOGOUT_NOT_REGISTERED);
    check_int("RLO WRP", exchange(CMD_LOGOUT, "RLO WRP\n", NULL, 0), LOGOUT_WRONG_PASSWORD);
    check_int("RLO ERR", exchange(CMD_LOGOUT, "RLO ERR\n", NULL, 0), LOGOUT_ERROR);
}

static void test_unregister_replies(){
    printf("client_unregister replies\n");
    check_int("RUR OK", exchange(CMD_UNREGISTER, "RUR OK\n", NULL, 0), UNREGISTER_SUCCESS);
    check_int("RUR NOK", exchange(CMD_UNREGISTER, "RUR NOK\n", NULL, 0), UNREGISTER_NOT_SIGNED_IN);
    check_int("RUR UNR", exchange(CMD_UNREGISTER, "RUR UNR\n", NULL, 0), UNREGISTER_NOT_REGISTERED);
    check_int("RUR WRP", exchange(CMD_UNREGISTER, "RUR WRP\n", NULL, 0), UNREGISTER_WRONG_PASSWORD);
    check_int("RUR ERR", exchange(CMD_UNREGISTER, "RUR ERR\n", NULL, 0), UNREGISTER_ERROR);
}

static void test_publish_replies(){
    printf("client_publish replies\n");
    check_int("RPB OK", exchange(CMD_PUBLISH, "RPB OK\n", NULL, 0), PUBLISH_SUCCESS);
    check_int("RPB UNR", exchange(CMD_PUBLISH, "RPB UNR\n", NULL, 0), PUBLISH_NOT_REGISTERED);
    check_int("RPB WRP", exchange(CMD_PUBLISH, "RPB WRP\n", NULL, 0), PUBLISH_WRONG_PASSWORD);
    check_int("RPB ERR", exchange(CMD_PUBLISH, "RPB ERR\n", NULL, 0), PUBLISH_ERROR);
    //NLG and NOK share a first letter, so these two must not collapse into one
    check_int("RPB NLG", exchange(CMD_PUBLISH, "RPB NLG\n", NULL, 0), PUBLISH_NOT_SIGNED_IN);
    check_int("RPB NOK", exchange(CMD_PUBLISH, "RPB NOK\n", NULL, 0), PUBLISH_FAILED);
}

//The spec requires a malformed reply to stop the interaction and inform the user
static void test_malformed_replies(){
    printf("malformed replies\n");
    check_int("wrong prefix", exchange(CMD_LOGIN, "RLO OK\n", NULL, 0), UNEXPECTED_REPLY);
    check_int("missing status", exchange(CMD_LOGIN, "RLI\n", NULL, 0), UNEXPECTED_REPLY);
    check_int("unknown status", exchange(CMD_LOGIN, "RLI XYZ\n", NULL, 0), UNEXPECTED_REPLY);
    check_int("status prefix only", exchange(CMD_LOGIN, "RLI O\n", NULL, 0), UNEXPECTED_REPLY);
    check_int("empty reply", exchange(CMD_LOGIN, "\n", NULL, 0), UNEXPECTED_REPLY);
    check_int("junk", exchange(CMD_LOGIN, "hello there\n", NULL, 0), UNEXPECTED_REPLY);
    check_int("ERR", exchange(CMD_LOGIN, "ERR\n", NULL, 0), PROTOCOL_ERROR);
    //A longer status starting with a valid one must not be accepted
    check_int("OKAY not OK", exchange(CMD_LOGIN, "RLI OKAY\n", NULL, 0), UNEXPECTED_REPLY);
    check_int("NOKIA not NOK", exchange(CMD_PUBLISH, "RPB NOKIA\n", NULL, 0), UNEXPECTED_REPLY);
}

//A reply left over from an earlier request must not be taken as the reply to the next one
static void test_stale_reply(){
    printf("stale reply\n");
    staleReply = "RLI NOK\n";
    check_int("stale RLI NOK discarded", exchange(CMD_LOGIN, "RLI OK\n", NULL, 0), LOGIN_SUCCESS);
    staleReply = NULL;
}

static void test_remove_file_replies(){
    printf("client_remove_file replies\n");
    check_int("RRM OK", exchange(CMD_REMOVE_FILE, "RRM OK\n", NULL, 0), REMOVE_FILE_SUCCESS);
    check_int("RRM UNR", exchange(CMD_REMOVE_FILE, "RRM UNR\n", NULL, 0), REMOVE_FILE_NOT_REGISTERED);
    check_int("RRM WRP", exchange(CMD_REMOVE_FILE, "RRM WRP\n", NULL, 0), REMOVE_FILE_WRONG_PASSWORD);
    check_int("RRM ERR", exchange(CMD_REMOVE_FILE, "RRM ERR\n", NULL, 0), REMOVE_FILE_ERROR);
    //NLG and NOK share a first letter, so these two must not collapse into one
    check_int("RRM NLG", exchange(CMD_REMOVE_FILE, "RRM NLG\n", NULL, 0), REMOVE_FILE_NOT_SIGNED_IN);
    check_int("RRM NOK", exchange(CMD_REMOVE_FILE, "RRM NOK\n", NULL, 0), REMOVE_FILE_FAILED);
    check_int("wrong prefix", exchange(CMD_REMOVE_FILE, "RPB OK\n", NULL, 0), UNEXPECTED_REPLY);
    check_int("NOKIA not NOK", exchange(CMD_REMOVE_FILE, "RRM NOKIA\n", NULL, 0), UNEXPECTED_REPLY);
}

static void test_where_replies(){
    printf("client_where replies\n");
    whereIP[0] = wherePort[0] = '\0';
    check_int("RWH OK", exchange(CMD_WHERE, "RWH OK 193.136.138.142 58001\n", NULL, 0), WHERE_SUCCESS);
    check_str("IP filled in", whereIP, "193.136.138.142");
    check_str("port filled in", wherePort, "58001");

    check_int("RWH NOK", exchange(CMD_WHERE, "RWH NOK\n", NULL, 0), WHERE_UNAVAILABLE);
    check_int("RWH ERR", exchange(CMD_WHERE, "RWH ERR\n", NULL, 0), WHERE_ERROR);
    check_int("ERR", exchange(CMD_WHERE, "ERR\n", NULL, 0), PROTOCOL_ERROR);
    check_int("wrong prefix", exchange(CMD_WHERE, "RLI OK\n", NULL, 0), UNEXPECTED_REPLY);
    //An OK must carry a usable address, or there is no peer to connect to
    check_int("OK without address", exchange(CMD_WHERE, "RWH OK\n", NULL, 0), UNEXPECTED_REPLY);
    check_int("OK without port", exchange(CMD_WHERE, "RWH OK 193.136.138.142\n", NULL, 0), UNEXPECTED_REPLY);
    check_int("invalid IP", exchange(CMD_WHERE, "RWH OK 999.1.1.1 58001\n", NULL, 0), UNEXPECTED_REPLY);
    check_int("invalid port", exchange(CMD_WHERE, "RWH OK 193.136.138.142 70000\n", NULL, 0), UNEXPECTED_REPLY);
}

//Binds and listens on an ephemeral loopback TCP port for the versions tests
static int bind_mock_ds_tcp(char* portOut, size_t portOutLen){
    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd == -1){
        printf("could not create mock TCP socket\n");
        exit(1);
    }

    int reuse = 1;
    setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = 0;

    if (bind(sockfd, (struct sockaddr*) &addr, sizeof(addr)) == -1 || listen(sockfd, 1) == -1){
        printf("could not bind or listen on mock TCP socket\n");
        exit(1);
    }

    socklen_t addrlen = sizeof(addr);
    getsockname(sockfd, (struct sockaddr*) &addr, &addrlen);
    snprintf(portOut, portOutLen, "%d", ntohs(addr.sin_port));
    return sockfd;
}

//Runs one versions exchange. The mock DS closes the connection after replying,
//which is what tells recvLineTCP the reply is complete. holdOpen makes it keep the
//connection open without answering, so the client hits its receive timeout.
static int exchange_tcp(const char* reply, char* requestOut, size_t requestOutLen,
                        char** replyOut, int holdOpen){
    char port[8];
    int listenSocket = bind_mock_ds_tcp(port, sizeof(port));

    int requestPipe[2];
    if (pipe(requestPipe) == -1){
        printf("could not create pipe\n");
        exit(1);
    }

    pid_t pid = fork();
    if (pid == -1){
        printf("could not fork mock DS\n");
        exit(1);
    }

    if (pid == 0){
        close(requestPipe[0]);

        int conn = accept(listenSocket, NULL, NULL);
        if (conn == -1) _exit(1);

        char request[MAX_INSTRUCTION_LENGTH];
        ssize_t n = read(conn, request, sizeof(request) - 1);
        if (n > 0 && write(requestPipe[1], request, n) != n) _exit(1);
        close(requestPipe[1]);

        if (reply != NULL) write(conn, reply, strlen(reply));
        if (holdOpen) sleep(RECV_TIMEOUT + 2); //outlast the client's timeout
        close(conn);
        _exit(0);
    }

    close(requestPipe[1]);

    connection_info cInfo;
    cInfo.peerport = TEST_PEERPORT;
    cInfo.ip = "127.0.0.1";
    cInfo.port = port;

    int response = client_versions(cInfo, TEST_FILENAME, replyOut);

    if (requestOut != NULL){
        ssize_t n = read(requestPipe[0], requestOut, requestOutLen - 1);
        requestOut[n < 0 ? 0 : n] = '\0';
    }

    close(requestPipe[0]);
    waitpid(pid, NULL, 0);
    close(listenSocket);
    return response;
}

static void test_versions(){
    printf("client_versions\n");
    char request[MAX_INSTRUCTION_LENGTH];
    char* reply = NULL;

    exchange_tcp("RVR NOK\n", request, sizeof(request), &reply, 0);
    check_str("VRS", request, "VRS " TEST_FILENAME "\n");
    free(reply);

    check_int("RVR NOK", exchange_tcp("RVR NOK\n", NULL, 0, &reply, 0), VERSIONS_NO_PEERS);
    //Nothing is handed over when there are no peers to list
    check_int("NOK frees the buffer", reply == NULL, 1);

    check_int("RVR ERR", exchange_tcp("RVR ERR\n", NULL, 0, &reply, 0), VERSIONS_ERROR);
    check_int("wrong prefix", exchange_tcp("RPB OK\n", NULL, 0, &reply, 0), UNEXPECTED_REPLY);
    check_int("missing status", exchange_tcp("RVR\n", NULL, 0, &reply, 0), UNEXPECTED_REPLY);
    check_int("ERR", exchange_tcp("ERR\n", NULL, 0, &reply, 0), PROTOCOL_ERROR);

    //A successful reply must come back whole, entries included
    const char* peers = "RVR OK 123456 1024 1080p 2026-09-23 AVL 654321 2048 480p 2026-09-22 NAV\n";
    check_int("RVR OK", exchange_tcp(peers, NULL, 0, &reply, 0), VERSIONS_SUCCESS);
    check_int("OK hands over the buffer", reply != NULL, 1);
    if (reply != NULL) check_str("reply is intact", reply, peers);
    free(reply);
    reply = NULL;

    //A reply larger than the initial buffer must force it to grow
    size_t bigLen = INITIAL_TCP_BUFFER_SIZE * 3;
    char* big = malloc(bigLen + 1);
    memset(big, 'x', bigLen);
    memcpy(big, "RVR OK ", 7);
    big[bigLen - 1] = '\n';
    big[bigLen] = '\0';

    check_int("oversized reply", exchange_tcp(big, NULL, 0, &reply, 0), VERSIONS_SUCCESS);
    check_int("grew to hold it all", reply != NULL && strlen(reply) == bigLen, 1);
    free(big);
    free(reply);
}

#define GET_FILENAME "test_get.bin"

//Runs one GET against a mock peer that sends replyLen bytes of reply and closes
static int exchange_get(const char* reply, size_t replyLen, char* requestOut, size_t requestOutLen, size_t* fsize){
    char port[8];
    int listenSocket = bind_mock_ds_tcp(port, sizeof(port));

    int requestPipe[2];
    if (pipe(requestPipe) == -1){
        printf("could not create pipe\n");
        exit(1);
    }

    pid_t pid = fork();
    if (pid == -1){
        printf("could not fork mock peer\n");
        exit(1);
    }

    if (pid == 0){
        close(requestPipe[0]);
        int conn = accept(listenSocket, NULL, NULL);
        if (conn == -1) _exit(1);

        char request[MAX_INSTRUCTION_LENGTH];
        ssize_t n = read(conn, request, sizeof(request));
        if (n > 0 && write(requestPipe[1], request, n) != n) _exit(1);
        close(requestPipe[1]);

        if (write(conn, reply, replyLen) != (ssize_t) replyLen) _exit(1);
        close(conn);
        _exit(0);
    }

    close(requestPipe[1]);

    connection_info peer;
    peer.peerport = TEST_PEERPORT;
    peer.ip = "127.0.0.1";
    peer.port = port;
    int response = client_get(peer, GET_FILENAME, fsize);

    if (requestOut != NULL){
        ssize_t n = read(requestPipe[0], requestOut, requestOutLen - 1);
        requestOut[n < 0 ? 0 : n] = '\0';
    }

    close(requestPipe[0]);
    waitpid(pid, NULL, 0);
    close(listenSocket);
    return response;
}

static int file_exists(const char* name){
    return access(name, F_OK) == 0;
}

static void test_get(){
    printf("client_get\n");
    size_t fsize = 0;
    unlink(GET_FILENAME);

    //Binary data with \0 and \n inside must be stored byte for byte
    const char reply[] = "RGT OK 6 a\0b\nc\xff\n";
    char request[MAX_INSTRUCTION_LENGTH];
    check_int("RGT OK", exchange_get(reply, sizeof(reply) - 1, request, sizeof(request), &fsize), GET_SUCCESS);
    check_str("GET", request, "GET " GET_FILENAME "\n");
    check_int("size reported", fsize, 6);
    FILE* f = fopen(GET_FILENAME, "rb");
    char got[16] = {0};
    size_t n = f ? fread(got, 1, sizeof(got), f) : 0;
    if (f) fclose(f);
    check_int("file stored byte for byte", n == 6 && memcmp(got, "a\0b\nc\xff", 6) == 0, 1);
    check_int("no partial file left", file_exists(GET_FILENAME PARTIAL_FILE_SUFFIX), 0);

    //Failures must leave the existing copy alone and no partial file behind
    check_int("RGT NOK", exchange_get("RGT NOK\n", 8, NULL, 0, &fsize), GET_NOT_AVAILABLE);
    check_int("RGT ERR", exchange_get("RGT ERR\n", 8, NULL, 0, &fsize), GET_ERROR);
    check_int("ERR", exchange_get("ERR\n", 4, NULL, 0, &fsize), PROTOCOL_ERROR);
    check_int("wrong prefix", exchange_get("RVR OK 3 abc\n", 13, NULL, 0, &fsize), UNEXPECTED_REPLY);
    check_int("Fsize too big", exchange_get("RGT OK 99999999 x", 17, NULL, 0, &fsize), UNEXPECTED_REPLY);
    check_int("OK without Fsize", exchange_get("RGT OK\n", 7, NULL, 0, &fsize), UNEXPECTED_REPLY);
    check_int("peer closes early", exchange_get("RGT OK 10 abc", 13, NULL, 0, &fsize), REPLY_NOT_RECEIVED);
    check_int("no partial file after failure", file_exists(GET_FILENAME PARTIAL_FILE_SUFFIX), 0);

    f = fopen(GET_FILENAME, "rb");
    n = f ? fread(got, 1, sizeof(got), f) : 0;
    if (f) fclose(f);
    check_int("earlier copy untouched", n == 6 && memcmp(got, "a\0b\nc\xff", 6) == 0, 1);

    check_int("empty file", exchange_get("RGT OK 0 \n", 10, NULL, 0, &fsize), GET_SUCCESS);
    check_int("empty size reported", fsize, 0);

    unlink(GET_FILENAME);
}

//Silence from the DS must be reported as a timeout, not as a bad reply
static void test_timeout(){
    printf("timeout (waits %d seconds)\n", RECV_TIMEOUT);
    check_int("no reply", exchange(CMD_LOGIN, NULL, NULL, 0), DS_TIMEOUT);
}

int main(){
    test_request_format();
    test_login_replies();
    test_logout_replies();
    test_unregister_replies();
    test_publish_replies();
    test_remove_file_replies();
    test_where_replies();
    test_versions();
    test_get();
    test_malformed_replies();
    test_stale_reply();
    test_timeout();

    printf("\n%d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
