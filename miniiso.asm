; El Torito, no emulation. LBA 22: FAT16 ESP (24 MiB).
%macro sector 1
 times %1*2048-($-$$) db 0
%endmacro
%macro both32 1
 dd %1
 db 0,0,(%1)>>8,(%1)&255
%endmacro
%macro both16 1
 dw %1
 db (%1)>>8,(%1)&255
%endmacro
%macro dir 1
 db 34,0
 both32 21
 both32 2048
 db 126,1,1,0,0,0,0,2,0,0
 both16 1
 db 1,%1
%endmacro
sector 16
db 1,'CD001',1,0
times 32 db 32
db 'ASTRA'
times 27 db 32
dq 0
both32 12310
times 32 db 0
both16 1
both16 1
both16 2048
both32 10
dd 19,0
db 0,0,0,20
dd 0
dir 0
times 653 db 32
times 4 db '0000000000000000',0
db 1
sector 17
db 0,'CD001',1,'EL TORITO SPECIFICATION'
times 9 db 0
times 32 db 0
dd 18
sector 18
dw 0xef01,0
times 24 db 0
dw (-0xef01-0xaa55)&65535,0xaa55
db 0x88,0
dw 0,0,0
dd 22
sector 19
db 1,0
dd 21
dw 1,0
sector 20
db 1,0,0,0,0,21,0,1,0,0
sector 21
dir 0
dir 1
sector 22
fatbase:
db 0xeb,0x3c,0x90,'ASTRA   '
dw 512
db 4
dw 1
db 2
dw 512,0
db 0xf8
dw 128,32,64
dd 0,49152
db 0,0,0x29
dd 0x12340001
db 'ASTRA      ','FAT16   '
times 510-($-fatbase) db 0
dw 0xaa55
%macro fat 0
%%fat:
dw 0xfff8,0xffff,0xffff,0xffff
%assign i 5
%rep (EFISIZE/2048-1)
dw i
%assign i i+1
%endrep
dw 0xffff,0xffff
times 65536-($-%%fat) db 0
%endmacro
fat
fat
%macro file 4
 db %1,%2
 times 14 db 0
 dw %3
 dd %4
%endmacro
file 'EFI        ',16,2,0
%ifndef CORE
file 'PRIME   C  ',32,EFISIZE/2048+4,pend-finish
%endif
times 289*512-($-fatbase) db 0
file '.          ',16,2,0
file '..         ',16,0,0
file 'BOOT       ',16,3,0
times 293*512-($-fatbase) db 0
file '.          ',16,3,0
file '..         ',16,2,0
file 'BOOTX64 EFI',32,4,finish-start
times 297*512-($-fatbase) db 0
start:
%ifdef CORE
 incbin 'CORE.EFI'
finish:
%else
 incbin 'ASTRA.EFI'
finish: incbin 'prime.c'
%endif
pend:
sector 12310
