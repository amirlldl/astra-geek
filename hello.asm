bits 64
org 0x400000
base:
db 127,'ELF',2,1,1,0
dq 0
dw 2,62
dd 1
dq start,64,0
dd 0
dw 64,56,1,0,0,0
dd 1,5
dq 0,base,base,endfile-base,endfile-base,4096
start:
 mov eax,1
 mov edi,1
 lea rsi,[rel string]
 mov edx,stop-string
 syscall
 mov eax,60
 xor edi,edi
 syscall
string db 'Hello from a Linux x86-64 ELF!',10
stop:
endfile:
