/***************************************************************
 * files.c: positions in files, for the front ends (files.h).
 *
 * It uses no printf, as the windowed front end does not.
 *
 * Copyright (c) 2026 Michael Jørgensen. MIT license (see LICENSE).
 ***************************************************************/

#include "../engine/engine.h"
#include "../platform/platform.h"
#include "files.h"

static int lower(int c)
{
    return c >= 'A' && c <= 'Z' ? c + 'a' - 'A' : c;
}

int files_is_fen(const char *name)
{
    int n = 0;
    while (name[n])
        ++n;
    return n > 4 && name[n - 4] == '.' && lower(name[n - 3]) == 'f'
        && lower(name[n - 2]) == 'e' && lower(name[n - 1]) == 'n';
}

int files_name(const char *name, char *out)
{
    int n = 0, dot = -1;
    for (; name[n]; ++n)
    {
        if (n + 1 >= FILES_NAME_MAX)
            return PLATFORM_E_NAME;
        if (name[n] == '.')
            dot = n;
        out[n] = name[n];
    }
    if (n == 0 || dot == 0)
        return PLATFORM_E_NAME;
    out[n] = '\0';
    if (dot < 0)
    {
        if (n + 5 > FILES_NAME_MAX)
            return PLATFORM_E_NAME;
        const char *ext = ".fen";
        for (int i = 0; i < 5; ++i)
            out[n + i] = ext[i];
        return 0;
    }
    return files_is_fen(out) ? 0 : FILES_E_KIND;
}

int files_save_fen(const char *name)
{
    char fen[ENGINE_FEN_MAX + 1];
    engine_get_fen(fen);
    int n = 0;
    while (fen[n])
        ++n;
    fen[n++] = '\n';
    int h = platform_file_open(name, PLATFORM_WRITE);
    if (h < 0)
        return h;
    int w = platform_file_write(h, fen, n);
    int c = platform_file_close(h);
    if (w < 0)
        return w;
    if (w < n)
        return PLATFORM_E_FULL;
    return c;
}

int files_load_fen(const char *name)
{
    char buf[256];
    int h = platform_file_open(name, PLATFORM_READ);
    if (h < 0)
        return h;
    int n = 0, r;
    while (n < (int) sizeof buf - 1 && (r = platform_file_read(h, buf + n, (int) sizeof buf - 1 - n)) > 0)
        n += r;
    platform_file_close(h);
    if (n == 0 && r < 0)
        return r;
    buf[n] = '\0';

    // The first line that is not blank
    char *line = buf;
    while (*line == ' ' || *line == '\t' || *line == '\r' || *line == '\n')
        ++line;
    char *end = line;
    while (*end && *end != '\r' && *end != '\n')
        ++end;
    *end = '\0';
    return *line && engine_set_fen(line, 0) == 0 ? 0 : FILES_E_FEN;
}

#define ERROR_MAX 64
static char buf[ERROR_MAX];

// Copies s to p, within buf, and returns the end.
static char *put_str(char *p, const char *s)
{
    while (*s && p < buf + ERROR_MAX - 1)
        *p++ = *s++;
    *p = '\0';
    return p;
}

const char *files_error(int err)
{
    switch (err)
    {
        case -1:                  return "No card in the slot.";
        case -6:                  return "The card is write-protected.";
        case -16: case -17:
        case -18: case -19:       return "The card has no FAT32.";
        case PLATFORM_E_NAME:     return "Not a valid name.";
        case PLATFORM_E_NOFILE:   return "No such file.";
        case -22:                 return "That is a folder.";
        case -23:                 return "Too many files open.";
        case -29:                 return "No folder NICE on the card.";
        case PLATFORM_E_FULL:     return "The card is full.";
        case -32:                 return "The file is read-only.";
        case PLATFORM_E_NOFILES:  return "No files on this machine.";
        case FILES_E_FEN:         return "The file has no valid FEN.";
        case FILES_E_KIND:        return "A file of positions ends in .fen.";
        case PLATFORM_E_NOFOLDER:
        {
            const char *f = platform_folder();
            char *p = put_str(put_str(buf, "No folder "), f);
            int card = 1;
            for (const char *a = f, *b = "NICE/CHESS"; *a || *b; ++a, ++b)
                if (*a != *b)
                {
                    card = 0;
                    break;
                }
            put_str(p, card ? " on the card." : ".");
            return buf;
        }
        default:
        {
            // "File error 26."
            char digits[12];
            int n = 0;
            unsigned v = (unsigned) (err < 0 ? -err : err);
            do
                digits[n++] = (char) ('0' + v % 10);
            while ((v /= 10) > 0);
            char *p = put_str(buf, "File error ");
            while (n > 0)
                *p++ = digits[--n];
            put_str(p, ".");
            return buf;
        }
    }
}
