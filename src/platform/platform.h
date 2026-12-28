/***************************************************************
 * platform.h: what a front end needs from the machine it runs on,
 * beyond the C library. nice.c is for NICE, and host.c for a PC.
 *
 * Copyright (c) 2026 Michael Jørgensen. MIT license (see LICENSE).
 ***************************************************************/

#ifndef PLATFORM_H
#define PLATFORM_H

#include <stdint.h>

// A clock in microseconds. It wraps after 71 minutes, so only the
// difference of two readings means anything, as uint32_t.
//
// In niceemu, a microsecond is one step (one instruction), which the
// pipelined core on the MEGA65 runs in about 1/70 of a microsecond.
uint32_t platform_micros(void);

// The time a move takes by default, in microseconds of
// platform_micros: real time on a PC and on a board, and a number of
// steps in niceemu, chosen so that the engine does about the same work
// in both.
uint32_t platform_move_time(void);

// The counts of platform_micros in a second of the players' clocks: a
// million on a PC and on a board, where the clock is real, and in
// niceemu 54 million steps, which the MEGA65 runs in a second, so that
// the clocks there show the time the board would take.
uint32_t platform_clock_second(void);

// Whether the program runs on a board, such as the MEGA65, where the
// clock is real and a read of the console returns at once when no
// byte waits, and not in niceemu, where the clock counts steps and a
// read from a file waits. On a PC, 0.
int platform_on_board(void);

// A seed for a choice at random, such as that of the opening book:
// from the clock on a PC and on a board, and always the same in
// niceemu, so that a run there is the same every time.
uint32_t platform_seed(void);

// The next byte of the console's input, if one waits: 0 to 255, or
// -2 if none waits yet, or -1 once the input has ended. From a file,
// or from stdin in niceemu, it waits for the next byte, and never
// returns -2. From a keyboard (niceemu's window, or the board's UART
// and keyboard) it does not wait.
int platform_pollc(void);

// The next byte of the console's input: 0 to 255, or -1 once the
// input has ended. It waits for the byte. It reads no more than the
// byte, so that platform_pollc sees the bytes after it.
int platform_getc(void);

// Writes a byte to the console. On a PC it is written at once.
void platform_putc(int c);

// Waits a few milliseconds, or less if a datagram comes to the
// network's endpoint, or, if console is not 0, a byte to the console.
// For a loop that polls, when it has found nothing to do, so that it
// does not take a whole core of a PC. On NICE, where a program waits
// by polling, it returns at once.
void platform_wait(int console);

// The network: one UDP endpoint, at one local port, for remote play
// (ui/remote.c). An IP address is a uint32_t, A.B.C.D as A in bits
// 31..24, and 255.255.255.255 sends to everyone on the network. The
// errors are negative. On NICE, nice.c built with -D NICE_NET calls
// the UDP entries of NiceMonMEGA65's monitor, and without it, or
// without the monitor, the endpoint does not open. On a PC, host.c
// binds the endpoint to the address in the environment variable
// NICE_CHESS_IP, or to every address of the PC without it, so that two
// programs on one PC can have the same port at 127.0.0.1 and 127.0.0.2.

// Opens the endpoint at the port. Returns 0, or an error.
int platform_net_open(unsigned port);

// Sends n bytes as a datagram to the IP address, at the port of the
// endpoint. Returns 0, or an error.
int platform_net_send(uint32_t ip, const char *buf, int n);

// Copies up to n bytes of the next datagram to buf, and its source's
// IP address to *ip. Does not wait. Returns the number of bytes, 0 if
// none waits, or an error.
int platform_net_recv(char *buf, int n, uint32_t *ip);

// Closes the endpoint.
void platform_net_close(void);

// HTTPS, for the tablebase (ui/tablebase.c): one request to a server,
// and its reply. On the MEGA65, nice.c built with -D NICE_HTTPS uses the
// TLS client of NiceMonMEGA65's monitor, from V4.0.1 on, which checks
// the server's certificates; without it, with an older monitor, or
// without one, there is no HTTPS. On a PC there is none either, but for
// the tests, host.c sends the request without TLS, whatever the host,
// to the address in the environment variable NICE_CHESS_HTTP, such as
// 127.0.0.1:8080. The errors are negative: the monitor's, as for the
// files below, or on a PC the one of those that fits.
enum
{
    PLATFORM_E_NOIP     = -40,  // The board has no IP address
    PLATFORM_E_NODHCP   = -45,  // No answer from a DHCP server
    PLATFORM_E_NODNS    = -46,  // No DNS server
    PLATFORM_E_REFUSED  = -53,  // No connection
    PLATFORM_E_TIMEOUT  = -55,  // No answer in time
    PLATFORM_E_NOCLOCK  = -60,  // The clock is not set, so the dates of
                                // the certificates cannot be checked
    PLATFORM_E_NOHTTPS  = -102  // No HTTPS on this machine
};

// Whether there is HTTPS on this machine.
int platform_https_there(void);

// Sends the n bytes of request to port 443 of host, a name that stays
// where it is, and calls take with the bytes of the reply as they come,
// until take returns nonzero, or the server ends the reply. Returns 0
// then, or an error. With no IP address or no DNS server, the first
// call asks DHCP for them. It waits: about two and a half seconds on
// the board, and up to half a minute if the network does not answer,
// or some 16 seconds more for DHCP.
int platform_https(const char *host, const char *request, int n,
                   int (*take)(const char *buf, int n));

// Files: those of one folder, by their names, which have no path. On
// the MEGA65 it is the folder NICE/CHESS of the SD card, which must be
// there, through the file entries of NiceMonMEGA65's monitor, in nice.c
// built with -D NICE_FS; without it, or without the monitor, there are
// no files, and each call is PLATFORM_E_NOFILES. On a PC, host.c uses
// the directory in the environment variable NICE_CHESS_DIR, or the
// current one. Two may be open at once, files or the folder. An error
// is negative: the monitor's, as its doc/PROGRAMMING.md lists them, or
// on a PC the one of those that fits; the errors below are those that
// the front ends tell apart.
enum
{
    PLATFORM_READ = 0, PLATFORM_WRITE = 1, PLATFORM_APPEND = 3 // The modes
};
enum
{
    PLATFORM_E_NAME     = -20,  // Not a valid name
    PLATFORM_E_NOFILE   = -21,  // No such file
    PLATFORM_E_FULL     = -30,  // The card or the disk is full
    PLATFORM_E_NOFILES  = -100, // No files on this machine
    PLATFORM_E_NOFOLDER = -101  // No folder: NICE/CHESS, or NICE_CHESS_DIR
};

// The time of day, as seconds since 1970-01-01, or -1 if the clock
// holds no time. On the host, SOURCE_DATE_EPOCH, if it is set, so that
// tests are the same each day.
long long platform_time(void);

// The folder, for the messages: "NICE/CHESS" on the card, or the
// directory on a PC.
const char *platform_folder(void);

// Opens a file of the folder: to read, to write, made or truncated, or
// to append at its end, made when it is not there. Returns a handle, 0
// or 1, or an error: PLATFORM_E_NOFOLDER, not PLATFORM_E_NOFILE, when
// the folder is not there.
int platform_file_open(const char *name, int mode);

// Reads up to n bytes. Returns the number read, 0 at the end, or an
// error.
int platform_file_read(int handle, char *buf, int n);

// Writes n bytes. Returns the number written, fewer when the card is
// full, or an error.
int platform_file_write(int handle, const char *buf, int n);

// Closes a file, or the folder of platform_dir_open. A file that was
// written is finished then. Returns 0, or an error.
int platform_file_close(int handle);

// Opens the folder, for platform_dir_next. Returns a handle, or an
// error, PLATFORM_E_NOFOLDER when it is not there.
int platform_dir_open(void);

// The name of the next file of the folder, in the folder's order, to
// name, of size bytes with the final zero; a longer name is cut short.
// Folders are passed over. Returns 1, 0 at the end, or an error.
int platform_dir_next(int handle, char *name, int size);

#endif // PLATFORM_H
