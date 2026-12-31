; Small read-only UEFI monitor. Shares entry, console, GOP and DAT reader with Geek.
bits 64
default rel
org 0
%define CORE 1
%define ARENASIZE 0x600000
%define stride 66560
%define sectorbuf image_end
%define payload (image_end+2097152)
%define ramdisk (image_end+4194304)
%define ramend (ramdisk+24*stride)
%define shellstack (image_end+ARENASIZE-16)
%include "entry.inc"
 call prepare_video
 call mount
home_core:
 call clear
 mov ecx,11
 call color
 say heading
 mov ecx,7
 call color
 cmp byte [mounted],1
 jne .empty
 say datmsg
 jmp guide
.empty:
 say nodat
guide:
 say usage
prompt:
 mov ecx,10
 call color
 say marker
 mov ecx,7
 call color
 lea rdi,[line]
.read:
 call key
 cmp eax,13
 je .go
 cmp eax,8
 je .back
 cmp eax,32
 jb .read
 cmp eax,126
 ja .read
 lea rdx,[line+127]
 cmp rdi,rdx
 jae .read
 stosb
 call putc
 jmp .read
.back:
 lea rdx,[line]
 cmp rdi,rdx
 je .read
 dec rdi
 mov al,8
 call putc
 mov al,32
 call putc
 mov al,8
 call putc
 jmp .read
.go:
 mov byte [rdi],0
 call nl
 lea rsi,[line]
 call skip
 test al,al
 jz prompt
%macro dispatch 2
 lea rdi,[%1]
 call wordmatch
 jnc %%skip
 cmp byte [rsi],32
 ja guide
 call skip
 jmp %2
%%skip:
%endmacro
 dispatch c_help,guide
 dispatch c_ls,list
 dispatch c_cat,show
 dispatch c_echo,echo_text
 dispatch c_clear,home_core
 dispatch c_exit,quit
 say unknown_core
 jmp guide
list:
 lea rbx,[ramdisk]
.next:
 cmp byte [rbx],0
 je .skip
 mov rsi,rbx
 call puts
 call nl
.skip:
 add rbx,stride
 lea rax,[ramend]
 cmp rbx,rax
 jb .next
 jmp prompt
show:
 lea rbx,[ramdisk]
.next:
 cmp byte [rbx+96],0
 jne .skip
 mov rdi,rbx
 push rsi
.loop:
 lodsb
 scasb
 jne .miss
 test al,al
 jnz .loop
 pop rsi
 lea rsi,[rbx+112]
 jmp echo_text
.miss:
 pop rsi
.skip:
 add rbx,stride
 lea rax,[ramend]
 cmp rbx,rax
 jb .next
 say missing
 jmp prompt
echo_text:
 call puts
 call nl
 jmp prompt
%include "console.inc"
%include "kernel.inc"
%include "disk.inc"
align 4096,db 0
data_start:
anchor dq 0x20000000
%include "platform.inc"
graphics db 0
paper dd 0x101419
normal_ink dd 0xd1d7de
accent_ink dd 0x7affcc
title_ink dd 0x99ccff
med_root dq 0
returnstack dq 0
heading db 10,'  ASTRA CORE   /   1.1    x86-64   UEFI',10,10,0
datmsg db '  ASTRA4.DAT mounted read-only',10,0
nodat db '  No supported ASTRA4.DAT volume',10,0
usage db '  help   ls   cat /home/FILE   echo TEXT   clear   exit',10,10,0
missing db 'Text file not found. Use an absolute path.',10,0
marker db 'core> ',0
unknown_core db 'Unknown command.',10,0
c_help db 'help',0
c_ls db 'ls',0
c_cat db 'cat',0
c_echo db 'echo',0
c_clear db 'clear',0
c_exit db 'exit',0
line times 128 db 0
kernel_data
disk_data
align 4096,db 0
relocs:
dd data_start,12
dw 0xa000+(anchor-data_start),0
align 8192,db 0
image_end:
