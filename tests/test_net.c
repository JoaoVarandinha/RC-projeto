// Tests for readHeaderTCP and recvFileTCP, against a forked child playing the peer over a socketpair

#include "../net.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/wait.h>

static int checks = 0;
static int failures = 0;

static void check_int(const char* what, long got, long want){
    checks++;
    if (got != want){
        failures++;
        printf("  FAIL  %s: returned %ld, expected %ld\n", what, got, want);
    }
}

static void check_str(const char* what, const char* got, const char* want){
    checks++;
    if (strcmp(got, want) != 0){
        failures++;
        printf("  FAIL  %s: got \"%s\", expected \"%s\"\n", what, got, want);
    }
}

//Forks a peer that sends data in pieces of at most piece bytes, then closes or, with holdOpen, stays silent
static int start_peer(const char* data, size_t len, size_t piece, int holdOpen, pid_t* pidOut){
    int sv[2];
    if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) == -1){
        printf("could not create socketpair\n");
        exit(1);
    }

    pid_t pid = fork();
    if (pid == -1){
        printf("could not fork peer\n");
        exit(1);
    }

    if (pid == 0){
        close(sv[0]);
        for (size_t sent = 0; sent < len; ){
            size_t n = len - sent < piece ? len - sent : piece;
            ssize_t w = write(sv[1], data + sent, n);
            if (w <= 0) _exit(1);
            sent += w;
        }
        if (holdOpen) sleep(RECV_TIMEOUT + 2);
        close(sv[1]);
        _exit(0);
    }

    close(sv[1]);
    struct timeval timeout = {RECV_TIMEOUT, 0};
    setsockopt(sv[0], SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
    *pidOut = pid;
    return sv[0];
}

static void finish_peer(int fd, pid_t pid){
    close(fd);
    waitpid(pid, NULL, 0);
}

//Runs readHeaderTCP on msg and returns its result, leaving the fields filled in
static int header(const char* msg, char* code, char* status, char* fsize){
    code[0] = status[0] = fsize[0] = '\0';
    pid_t pid;
    int fd = start_peer(msg, strlen(msg), 1, 0, &pid);
    int r = readHeaderTCP(fd, code, status, fsize);
    finish_peer(fd, pid);
    return r;
}

static void test_read_header(){
    printf("readHeaderTCP\n");
    char code[HEADER_CODE_LENGTH + 1], status[HEADER_STATUS_LENGTH + 1], fsize[HEADER_FSIZE_LENGTH + 1];

    check_int("OK header", header("RGT OK 1234 data", code, status, fsize), 3);
    check_str("code", code, "RGT");
    check_str("status", status, "OK");
    check_str("fsize", fsize, "1234");

    check_int("largest Fsize", header("RGT OK 10000000 x", code, status, fsize), 3);
    check_str("8 digit fsize", fsize, "10000000");

    check_int("NOK", header("RGT NOK\n", code, status, fsize), 2);
    check_str("NOK status", status, "NOK");

    check_int("ERR", header("ERR\n", code, status, fsize), 1);
    check_str("ERR code", code, "ERR");

    check_int("Fsize too long", header("RGT OK 123456789 x", code, status, fsize), READ_HEADER_ERROR);
    check_int("code too long", header("RGTX OK 5 x", code, status, fsize), READ_HEADER_ERROR);
    check_int("peer closes mid-header", header("RGT OK", code, status, fsize), READ_HEADER_ERROR);

    //The header must stop exactly at the space after Fsize, leaving the data unread
    pid_t pid;
    const char* msg = "RGT OK 5 hello\n";
    int fd = start_peer(msg, strlen(msg), 16, 0, &pid);
    readHeaderTCP(fd, code, status, fsize);
    char rest[16] = {0};
    read(fd, rest, sizeof(rest) - 1);
    check_str("data left unread", rest, "hello\n");
    finish_peer(fd, pid);
}

//Sends data then extra through recvFileTCP, checking the file holds exactly data and extra stays unread
static int transfer(const char* data, size_t len, size_t fsize, const char* extra, size_t piece, int holdOpen){
    size_t extraLen = extra ? strlen(extra) : 0;
    char* wire = malloc(len + extraLen + 1);
    memcpy(wire, data, len);
    if (extra) memcpy(wire + len, extra, extraLen);

    FILE* out = tmpfile();
    pid_t pid;
    int fd = start_peer(wire, len + extraLen, piece, holdOpen, &pid);
    int r = recvFileTCP(fd, fileno(out), fsize);

    if (r >= 0){
        //The file holds exactly the data, byte for byte
        char* back = malloc(fsize + 1);
        rewind(out);
        size_t got = fread(back, 1, fsize + 1, out);
        check_int("file size", got, fsize);
        check_int("file contents", got == fsize && memcmp(back, data, fsize) == 0, 1);
        free(back);

        //Anything after the data is still waiting in the socket
        if (extra){
            char rest[16] = {0};
            read(fd, rest, sizeof(rest) - 1);
            check_str("bytes after the data left unread", rest, extra);
        }
    }

    finish_peer(fd, pid);
    fclose(out);
    free(wire);
    return r;
}

static void test_recv_file(){
    printf("recvFileTCP\n");

    //Binary data with \0 and \n in the middle, which string handling would cut short
    const char binary[] = {'a', '\0', 'b', '\n', 'c', (char) 0xff, '\n', '\0', 'd'};
    check_int("binary data", transfer(binary, sizeof(binary), sizeof(binary), "\n", 3, 0), sizeof(binary));

    check_int("empty file", transfer("", 0, 0, "\n", 1, 0), 0);

    //Larger than one chunk and delivered in odd sized pieces
    size_t bigLen = FILE_CHUNK_SIZE * 3 + 5;
    char* big = malloc(bigLen);
    for (size_t i = 0; i < bigLen; i++) big[i] = (char) (i * 31);
    check_int("several chunks", transfer(big, bigLen, bigLen, "\n", 1000, 0), bigLen);
    free(big);

    check_int("peer closes early", transfer("abc", 3, 10, NULL, 1, 0), RECV_TCP_ERROR);
}

static void test_recv_file_timeout(){
    printf("recvFileTCP timeout (waits %d seconds)\n", RECV_TIMEOUT);
    check_int("peer stops sending", transfer("abc", 3, 10, NULL, 1, 1), RECV_TIMEOUT_ERROR);
}

int main(){
    test_read_header();
    test_recv_file();
    test_recv_file_timeout();

    printf("\n%d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
