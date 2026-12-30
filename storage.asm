; Empty pair of 2 MiB banks. No filesystem metadata is modified by Astra.
%assign n 0
%rep 8192
 db 'ASTRA04!',0xd3,0x71,0xa8,0x15
 dd n
 times 496 db 0
 %assign n n+1
%endrep


