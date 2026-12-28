; https.nasm: the entries of NiceMonMEGA65's monitor for a connection
; with TLS, 2, 23, 25, 26, 30, 46 to 48, and 50 of its dispatch table, for
; nice.c built with -D NICE_HTTPS (nicebuild.py --asm). Entry n is a JMP
; at address 2n of the ROM (NiceMonMEGA65's monitor/README.md, "The
; dispatch table"), so a stub jumps there, and the entry returns to
; nice.c. The entries take a pointer to bytes as an address of the byte
; window, 0x20000000 + 4 W + b, and one to words as an address of the
; word window, 0x10000000 + 4 W, so a stub adds the address of the wasm
; memory in the window to the C pointer, as NiceMonMEGA65's mon_c.nasm
; does.
;
; Copyright (c) 2026 Michael Jørgensen. MIT license (see LICENSE).

_nc_version
                JMP     0x04
_nc_net_dhcp
                JMP     0x2E
_nc_dns_lookup
                ADD     R1, R1, 0x20000000+4*___wasm_memory
                ADD     R2, R2, 0x10000000+4*___wasm_memory
                JMP     0x32
_nc_tcp_open
                ADD     R1, R1, 0x10000000+4*___wasm_memory
                JMP     0x34
_nc_tcp_close
                JMP     0x3C
_nc_tls_open
                ADD     R2, R2, 0x20000000+4*___wasm_memory
                JMP     0x5C
_nc_tls_send
                ADD     R2, R2, 0x20000000+4*___wasm_memory
                JMP     0x5E
_nc_tls_recv
                ADD     R2, R2, 0x20000000+4*___wasm_memory
                JMP     0x60
_nc_tls_close
                JMP     0x64
