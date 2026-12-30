bits 32
; Thread storage is switched together with the emulated TEB by schedule().
get_error:
 mov eax,[0x20034]
 ret
align 16
set_error:
 mov eax,[esp+4]
 mov [0x20034],eax
 xor eax,eax
 ret 4
align 16
get_tls:
 mov eax,[esp+4]
 cmp eax,128
 jae .bad
 mov eax,[eax*4+0x21000]
 mov dword [0x20034],0
 ret 4
.bad:
 mov dword [0x20034],87
 xor eax,eax
 ret 4
