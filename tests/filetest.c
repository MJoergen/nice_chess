/***************************************************************
 * filetest.c: tests the files of the platform (platform.h), in the
 * folder that they are in: NICE/CHESS on the card under the monitor,
 * or NICE_CHESS_DIR on the host. It writes, truncates, appends, reads
 * back, lists the folder, and checks the errors, and prints a line
 * "file ..." for each step.
 *
 * Copyright (c) 2026 Michael Jørgensen. MIT license (see LICENSE).
 ***************************************************************/

#include <stdio.h>
#include <string.h>
#include "../src/platform/platform.h"

static void put_file(const char *name, int mode, const char *text)
{
    int h = platform_file_open(name, mode);
    int w = h < 0 ? h : platform_file_write(h, text, (int) strlen(text));
    int c = h < 0 ? h : platform_file_close(h);
    printf("file %s %s: open %d, write %d, close %d\n",
           mode == PLATFORM_APPEND ? "append" : "write", name, h < 0 ? h : 0, w, c);
}

static void get_file(const char *name)
{
    char buf[1024];
    int h = platform_file_open(name, PLATFORM_READ);
    if (h < 0)
    {
        printf("file read %s: open %d\n", name, h);
        return;
    }
    int n = 0, r;
    while ((r = platform_file_read(h, buf + n, 100)) > 0 && n < 900)
        n += r;
    buf[n] = '\0';
    printf("file read %s: %d bytes, then %d, close %d\n", name, n, r, platform_file_close(h));
    for (char *line = buf; *line; )
    {
        char *end = strchr(line, '\n');
        if (end)
            *end = '\0';
        printf("file > %s\n", line);
        line = end ? end + 1 : line + strlen(line);
    }
}

int main(void)
{
    char big[701];
    for (int i = 0; i < 700; i++)
        big[i] = (char) (i % 64 == 63 ? '\n' : 'a' + i % 26);
    big[700] = '\0';

    put_file("a.fen", PLATFORM_WRITE, "rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 1\n");
    get_file("a.fen");
    put_file("a.fen", PLATFORM_WRITE, "4k3/8/8/8/8/8/8/4K2R w K - 0 1\n");
    get_file("a.fen");
    put_file("my games.pgn", PLATFORM_APPEND, "[Event \"one\"]\n");
    put_file("my games.pgn", PLATFORM_APPEND, "[Event \"two\"]\n");
    get_file("my games.pgn");
    put_file("big.txt", PLATFORM_WRITE, big);
    {
        char back[701];
        int h = platform_file_open("big.txt", PLATFORM_READ);
        int n = platform_file_read(h, back, 700);
        back[n > 0 ? n : 0] = '\0';
        printf("file read big.txt: %d bytes, %s, close %d\n", n,
               strcmp(back, big) ? "not the same" : "the same", platform_file_close(h));
    }

    // The folder, in its order, which on the host is not fixed: the
    // names are sorted.
    char names[8][64];
    int n = 0, h = platform_dir_open(), r;
    while (h >= 0 && n < 8 && (r = platform_dir_next(h, names[n], 64)) == 1)
        n++;
    if (h >= 0)
        platform_file_close(h);
    for (int i = 1; i < n; i++)
        for (int j = i; j > 0 && strcmp(names[j - 1], names[j]) > 0; j--)
        {
            char t[64];
            strcpy(t, names[j]);
            strcpy(names[j], names[j - 1]);
            strcpy(names[j - 1], t);
        }
    printf("file folder: %d files\n", n);
    for (int i = 0; i < n; i++)
        printf("file - %s\n", names[i]);

    // The errors
    get_file("none.fen");
    printf("file open x/y: %d\n", platform_file_open("x/y", PLATFORM_READ));
    printf("file open \"\": %d\n", platform_file_open("", PLATFORM_READ));
    int h1 = platform_file_open("a.fen", PLATFORM_READ);
    int h2 = platform_file_open("big.txt", PLATFORM_READ);
    printf("file three open: %d %d %d\n", h1 >= 0, h2 >= 0, platform_file_open("my games.pgn", PLATFORM_READ));
    platform_file_close(h1);
    platform_file_close(h2);
    printf("file close of none: %d\n", platform_file_close(h1) < 0);
    return 0;
}
