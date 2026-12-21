/***************************************************************
 * host.c: the platform, on a PC.
 *
 * Copyright (c) 2026 Michael Jørgensen. MIT license (see LICENSE).
 ***************************************************************/

#include <arpa/inet.h>
#include <dirent.h>
#include <errno.h>
#include <netinet/in.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>
#include "platform.h"

static int net_sock = -1;
static unsigned net_port;

uint32_t platform_micros(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint32_t) ts.tv_sec * 1000000u + (uint32_t) (ts.tv_nsec / 1000);
}

uint32_t platform_move_time(void)
{
    return 1000000; // 1 second
}

uint32_t platform_clock_second(void)
{
    return 1000000;
}

int platform_on_board(void)
{
    return 0;
}

uint32_t platform_seed(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    return (uint32_t) ts.tv_sec ^ (uint32_t) ts.tv_nsec;
}

int platform_pollc(void)
{
    struct pollfd p = {0, POLLIN, 0};
    if (poll(&p, 1, 0) <= 0)
        return -2;
    unsigned char c;
    return read(0, &c, 1) == 1 ? c : -1;
}

int platform_getc(void)
{
    unsigned char c;
    return read(0, &c, 1) == 1 ? c : -1;
}

void platform_putc(int c)
{
    unsigned char b = (unsigned char) c;
    if (write(1, &b, 1) != 1)
        return;
}

void platform_wait(int console)
{
    struct pollfd p[2] = {{net_sock, POLLIN, 0}, {0, POLLIN, 0}};
    poll(p, console ? 2 : 1, 5);
}

int platform_net_open(unsigned port)
{
    platform_net_close();
    net_sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (net_sock < 0)
        return -1;
    int one = 1;
    setsockopt(net_sock, SOL_SOCKET, SO_BROADCAST, &one, sizeof one);
    struct sockaddr_in a;
    memset(&a, 0, sizeof a);
    a.sin_family = AF_INET;
    a.sin_port = htons((uint16_t) port);
    const char *ip = getenv("NICE_CHESS_IP");
    a.sin_addr.s_addr = htonl(INADDR_ANY);
    if (ip && inet_pton(AF_INET, ip, &a.sin_addr) != 1)
    {
        platform_net_close();
        return -2;
    }
    if (bind(net_sock, (struct sockaddr *) &a, sizeof a) < 0)
    {
        platform_net_close();
        return -3;
    }
    net_port = port;
    return 0;
}

int platform_net_send(uint32_t ip, const char *buf, int n)
{
    if (net_sock < 0)
        return -1;
    struct sockaddr_in a;
    memset(&a, 0, sizeof a);
    a.sin_family = AF_INET;
    a.sin_port = htons((uint16_t) net_port);
    a.sin_addr.s_addr = htonl(ip);
    return sendto(net_sock, buf, (size_t) n, 0, (struct sockaddr *) &a, sizeof a) == n ? 0 : -4;
}

int platform_net_recv(char *buf, int n, uint32_t *ip)
{
    if (net_sock < 0)
        return -1;
    struct sockaddr_in a;
    socklen_t len = sizeof a;
    ssize_t r = recvfrom(net_sock, buf, (size_t) n, MSG_DONTWAIT, (struct sockaddr *) &a, &len);
    if (r < 0)
        return 0;
    *ip = ntohl(a.sin_addr.s_addr);
    return (int) r;
}

void platform_net_close(void)
{
    if (net_sock >= 0)
        close(net_sock);
    net_sock = -1;
}

/***************************************************************
 * HTTPS, for the tests alone: without TLS, to NICE_CHESS_HTTP.
 ***************************************************************/
int platform_https_there(void)
{
    const char *a = getenv("NICE_CHESS_HTTP");
    return a && *a;
}

int platform_https(const char *host, const char *request, int n,
                   int (*take)(const char *buf, int n))
{
    (void) host;
    if (!platform_https_there())
        return PLATFORM_E_NOHTTPS;
    char ip[16];
    unsigned port;
    struct sockaddr_in a;
    memset(&a, 0, sizeof a);
    a.sin_family = AF_INET;
    if (sscanf(getenv("NICE_CHESS_HTTP"), "%15[0-9.]:%u", ip, &port) != 2
            || inet_pton(AF_INET, ip, &a.sin_addr) != 1)
        return PLATFORM_E_REFUSED;
    a.sin_port = htons((uint16_t) port);

    int s = socket(AF_INET, SOCK_STREAM, 0);
    if (s < 0)
        return PLATFORM_E_REFUSED;
    struct timeval wait = {5, 0};
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &wait, sizeof wait);
    setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &wait, sizeof wait);
    int r = connect(s, (struct sockaddr *) &a, sizeof a) < 0
         || send(s, request, (size_t) n, MSG_NOSIGNAL) != n ? PLATFORM_E_REFUSED : 0;
    while (r == 0)
    {
        char buf[512];
        ssize_t got = recv(s, buf, sizeof buf, 0);
        if (got < 0)
            r = errno == EAGAIN || errno == EWOULDBLOCK ? PLATFORM_E_TIMEOUT : PLATFORM_E_REFUSED;
        else if (got == 0 || take(buf, (int) got))
            break;
    }
    close(s);
    return r;
}

/***************************************************************
 * Files, in the directory NICE_CHESS_DIR, or the current one, with
 * the monitor's errors (platform.h).
 ***************************************************************/
static FILE *file[2];
static DIR  *dir[2];

// The error of errno, as the monitor's.
static int file_error(void)
{
    switch (errno)
    {
        case ENOENT: case ENOTDIR:      return PLATFORM_E_NOFILE;
        case EISDIR:                    return -22;
        case EMFILE: case ENFILE:       return -23;
        case ENOSPC:                    return PLATFORM_E_FULL;
        case EACCES: case EPERM: case EROFS: return -32;
        case ENAMETOOLONG:              return PLATFORM_E_NAME;
        default:                        return -5;
    }
}

// The path of a file of the folder, or of the folder for "".
static int file_path(char *path, size_t size, const char *name)
{
    const char *d = getenv("NICE_CHESS_DIR");
    size_t n = strlen(name);
    if (n > 255 || strchr(name, '/'))
        return PLATFORM_E_NAME;
    snprintf(path, size, "%s/%s", d && *d ? d : ".", name);
    return 0;
}

static int free_handle(void)
{
    for (int h = 0; h < 2; h++)
        if (!file[h] && !dir[h])
            return h;
    return -23;
}

int platform_file_open(const char *name, int mode)
{
    static const char *modes[4] = {"rb", "wb", 0, "ab"};
    char path[512];
    int h = free_handle();
    if (h < 0)
        return h;
    if (!*name || mode < 0 || mode > 3 || !modes[mode])
        return !*name ? PLATFORM_E_NAME : -25;
    int r = file_path(path, sizeof path, name);
    if (r < 0)
        return r;
    struct stat st;
    if (stat(path, &st) == 0 && S_ISDIR(st.st_mode))
        return -22;
    file[h] = fopen(path, modes[mode]);
    if (file[h])
        return h;
    r = file_error();
    if (r == PLATFORM_E_NOFILE)
    {
        file_path(path, sizeof path, "");
        if (stat(path, &st) != 0 || !S_ISDIR(st.st_mode))
            return PLATFORM_E_NOFOLDER;
    }
    return r;
}

int platform_file_read(int handle, char *buf, int n)
{
    if (handle < 0 || handle > 1 || !file[handle])
        return -24;
    size_t r = fread(buf, 1, (size_t) n, file[handle]);
    if (r == 0 && ferror(file[handle]))
        return file_error();
    return (int) r;
}

int platform_file_write(int handle, const char *buf, int n)
{
    if (handle < 0 || handle > 1 || !file[handle])
        return -24;
    size_t r = fwrite(buf, 1, (size_t) n, file[handle]);
    if (r == 0 && n > 0)
        return file_error();
    return (int) r;
}

int platform_file_close(int handle)
{
    if (handle < 0 || handle > 1)
        return -24;
    int r = 0;
    if (file[handle])
        r = fclose(file[handle]) ? file_error() : 0;
    else if (dir[handle])
        closedir(dir[handle]);
    else
        r = -24;
    file[handle] = 0;
    dir[handle] = 0;
    return r;
}

int platform_dir_open(void)
{
    char path[512];
    int h = free_handle();
    if (h < 0)
        return h;
    file_path(path, sizeof path, "");
    dir[h] = opendir(path);
    if (dir[h])
        return h;
    int r = file_error();
    return r == PLATFORM_E_NOFILE ? PLATFORM_E_NOFOLDER : r;
}

long long platform_time(void)
{
    const char *e = getenv("SOURCE_DATE_EPOCH");
    if (e && *e)
        return strtoll(e, 0, 10);
    return (long long) time(0);
}

const char *platform_folder(void)
{
    const char *d = getenv("NICE_CHESS_DIR");
    return d && *d ? d : ".";
}

int platform_dir_next(int handle, char *name, int size)
{
    if (handle < 0 || handle > 1 || !dir[handle] || size < 1)
        return -24;
    struct dirent *e;
    while ((e = readdir(dir[handle])) != NULL)
    {
        char path[512];
        struct stat st;
        if (file_path(path, sizeof path, e->d_name) < 0
                || stat(path, &st) != 0 || !S_ISREG(st.st_mode))
            continue;
        snprintf(name, (size_t) size, "%s", e->d_name);
        return 1;
    }
    return 0;
}
