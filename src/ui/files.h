/***************************************************************
 * files.h: positions in files, for the front ends: a FEN in a file
 * of the platform's folder (platform.h), and the texts of the errors.
 *
 * Copyright (c) 2026 Michael Jørgensen. MIT license (see LICENSE).
 ***************************************************************/

#ifndef FILES_H
#define FILES_H

// The longest name of a file, with its extension and the final zero.
#define FILES_NAME_MAX 40

// A file that holds no valid FEN, after the platform's errors.
#define FILES_E_FEN (-102)
// A name that is not one of a file of positions.
#define FILES_E_KIND (-103)

// The name of a file of positions: name, with ".fen" added when it has
// no extension, to out, of FILES_NAME_MAX bytes. Returns 0, or
// FILES_E_KIND for another extension, or PLATFORM_E_NAME for a name
// that is empty or too long.
int files_name(const char *name, char *out);

// Whether a name ends in ".fen", in either case.
int files_is_fen(const char *name);

// Writes the engine's position as FEN, and a newline, to the file,
// made or replaced. Returns 0, or an error.
int files_save_fen(const char *name);

// Sets the engine's position from the first line of the file that is
// not blank (engine_set_fen). Returns 0, or an error: FILES_E_FEN if
// the line is no valid FEN, and then the position is as it was.
int files_load_fen(const char *name);

// The text of an error of the files, as "No such file.": at most 38
// characters, but for a folder of the host's, which is cut short at 63.
// It may be in a buffer of its own, which the next call overwrites.
const char *files_error(int err);

#endif // FILES_H
