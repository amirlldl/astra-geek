; Standalone x86-64 ELF, using Astra's read-only display snapshot (610).
bits 64
default rel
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
%macro print 1
 lea rsi,[%1]
 call puts
%endmacro
%macro value 1
 mov eax,[rsp+%1]
 call number
%endmacro
%macro string 1
 lea rsi,[rsp+%1]
 call puts
%endmacro
start:
 sub rsp,512
 mov rdi,rsp
 xor eax,eax
 mov ecx,64
 rep stosq
 mov rdi,rsp
 mov eax,610
 syscall
 test eax,eax
 jnz .exit
 print logo
 string 16
 print name
 print os
 print cpu_label
 mov eax,0x80000000
 cpuid
 cmp eax,0x80000004
 jb .vendor
 lea rdi,[rsp+256]
 mov r8d,0x80000002
.loop:
 mov eax,r8d
 cpuid
 mov [rdi],eax
 mov [rdi+4],ebx
 mov [rdi+8],ecx
 mov [rdi+12],edx
 add rdi,16
 inc r8d
 cmp r8d,0x80000004
 jbe .loop
 jmp .brand
.vendor:
 xor eax,eax
 cpuid
 mov [rsp+256],ebx
 mov [rsp+260],edx
 mov [rsp+264],ecx
.brand:
 string 256
 print screen
 value 192
 print times_mark
 value 196
 print cells
 value 200
 print times_mark
 value 204
 print theme
 string 0
 print face
 string 64
 print space
 string 80
 print storage
 cmp byte [rsp+208],1
 jne .ram
 print dat
 jmp .end
.ram:
 print volatile
.end:
 print suffix
.exit:
 mov eax,60
 xor edi,edi
 syscall
number:
 lea rsi,[rsp+400]
 mov byte [rsi],0
 mov ecx,10
.next:
 xor edx,edx
 div ecx
 add dl,48
 dec rsi
 mov [rsi],dl
 test eax,eax
 jnz .next
puts:
 xor edx,edx
.count:
 cmp byte [rsi+rdx],0
 je .emit
 inc edx
 jmp .count
.emit:
 mov eax,1
 mov edi,1
 syscall
 ret
logo db 27,'[36m',10,'    _____  _____  _____  _  __',10
 db '   / ____|| ____|| ____|| |/ /',10
 db '  | |  __ |  _|  |  _|  |   / ',10
 db '  | |__| || |___ | |___ |   \ ',10
 db '   \_____||_____||_____||_|\_\',10,10,'   ',0
name db 27,'[34m@GEEK',10,'   --------------------------',0
os db 27,'[0m',10,'   OS        Astra Geek 1.12 / x86-64 / UEFI',0
cpu_label db 10,'   CPU       ',0
screen db 10,'   Display   ',0
times_mark db 'x',0
cells db '   /   Terminal  ',0
theme db 10,'   Theme     ',0
face db 10,'   Font      ',0
space db '  ',0
storage db ' px',10,'   Storage   ',0
dat db 'ASTRA4.DAT',0
volatile db 'RAM only',0
suffix db 10,27,'[36m   Shell     Astra   /   Editor  Vim 9.1',27,'[0m',10,10,0
endfile:
