; fs.nasm: the file entries of NiceMonMEGA65's monitor, 10, 11, 13,
; 14, and 20 of its dispatch table, for nice.c built with -D NICE_FS
; (nicebuild.py --asm). Entry n is a JMP at address 2n of the ROM
; (NiceMonMEGA65's monitor/README.md, "The dispatch table"), so a stub
; jumps there, and the entry returns to nice.c. They take NICE word
; addresses, a name one character per word and the bytes of a file one
; per word: _nc_fs_words gives the word address of a C array of words,
; as _nc_words of net.nasm does, so that a build may have either file.
;
; Copyright (c) 2026 Michael Jørgensen. MIT license (see LICENSE).

_nc_fs_open
                JMP     0x14
_nc_fs_read
                JMP     0x16
_nc_fs_close
                JMP     0x1A
_nc_fs_write
                JMP     0x1C
_nc_fs_readname
                JMP     0x28
_nc_fs_words
                SHR     R1, R1, 2
                ADD     R1, R1, ___wasm_memory
                RET
