; Linux x86-64 ABI subset. Guest addresses must remain in the user arena.
%macro rangecheck 2
 mov rax,USER
 cmp %1,rax
 jb invalidptr
 mov rax,UT
 sub rax,%1
 jc invalidptr
 cmp rax,%2
 jb invalidptr
%endmacro
%macro syscallcase 2
 cmp eax,%1
 je %2
%endmacro
dispatch:
 mov [lastcall],eax
%ifdef GEEK
 cmp byte [vim_active],0
 je .general
 syscallcase 7,vim_poll
 syscallcase 23,vim_select
 syscallcase 270,vim_select
 syscallcase 271,vim_poll
 syscallcase 74,zero
 syscallcase 75,zero
 syscallcase 91,zero
 syscallcase 93,zero
.general:
%endif
%ifdef GEEK
 syscallcase 610,neo_snapshot
%endif
 syscallcase 607,pcm_play
 syscallcase 606,pointer_poll
 syscallcase 605,app_stall
 syscallcase 604,video_poll
 syscallcase 608,media_read
 syscallcase 602,compat_run
 syscallcase 600,present
 syscallcase 601,video_key
 syscallcase 0,sysread
 syscallcase 1,syswrite
 syscallcase 2,sysopen
 syscallcase 3,sysclose
 syscallcase 4,sysstat
 syscallcase 5,sysfstat
 syscallcase 6,sysstat
 syscallcase 8,seek
 syscallcase 9,map
 syscallcase 10,zero
 syscallcase 11,zero
 syscallcase 12,brk
 syscallcase 13,sigaction
 syscallcase 14,sigmask
 syscallcase 16,ioctl
 syscallcase 17,pread
 syscallcase 19,readvec
 syscallcase 20,writevec
 syscallcase 21,accessfile
 syscallcase 22,pipepair
 syscallcase 293,pipepair
 syscallcase 24,zero
 syscallcase 28,advise
 syscallcase 202,guest_futex
 syscallcase 204,affinity
 syscallcase 7,guestpoll
 syscallcase 33,duplicate
 syscallcase 292,duplicate
 syscallcase 56,forkone
 syscallcase 57,forkone
 syscallcase 58,forkone
 syscallcase 59,execguest
 syscallcase 61,waitone
 syscallcase 35,nanosleep
 syscallcase 230,clock_nanosleep
 syscallcase 39,pid
 syscallcase 60,appexit
 syscallcase 63,uname
 syscallcase 72,guest_fcntl
 syscallcase 79,getcwd
 syscallcase 87,unlinkguest
 syscallcase 89,readlink
 syscallcase 96,timeval
 syscallcase 97,limit
 syscallcase 102,zero
 syscallcase 104,zero
 syscallcase 107,zero
 syscallcase 108,zero
 syscallcase 109,zero
 syscallcase 110,one
 syscallcase 111,pid
 syscallcase 121,pid
 syscallcase 131,zero
 syscallcase 158,arch
 syscallcase 186,pid
 syscallcase 218,pid
 syscallcase 228,clocktime
 syscallcase 231,appexit
 syscallcase 257,openat
 syscallcase 262,statat
 syscallcase 269,accessat
 syscallcase 273,zero
 syscallcase 302,prlimit
 syscallcase 318,random
 mov rax,-38
 ret
affinity:
 cmp rsi,8
 jb invalid
 rangecheck rdx,8
 mov qword [rdx],1
 mov eax,8
 ret
advise:
 rangecheck rdi,rsi
 cmp edx,4
 jne zero
 mov rcx,rsi
 xor eax,eax
 rep stosb
 jmp zero
guestpoll:
 test rsi,rsi
 jz zero
 cmp rsi,256
 ja invalid
 lea rcx,[rsi*8]
 rangecheck rdi,rcx
 xor eax,eax
.next:
 mov ecx,[rdi]
 xor edx,edx
 test ecx,ecx
 js .save
 mov dx,32
 cmp ecx,2
 ja .save
 mov dx,[rdi+4]
 and dx,4
 test ecx,ecx
 jnz .save
 xor edx,edx
.save:
 mov [rdi+6],dx
 test dx,dx
 jz .skip
 inc eax
.skip:
 add rdi,8
 dec rsi
 jnz .next
 ret
badfd:
 mov rax,-9
 ret
invalidptr:
 mov rax,-14
 ret
missing:
 mov rax,-2
 ret
invalid:
 mov rax,-22
 ret
denied:
 mov rax,-13
 ret
zero:
 xor eax,eax
 ret
one:
 mov eax,1
 ret
pid:
 movzx eax,byte [childactive]
 add eax,42
 ret
brk:
 lea rax,[extrec]
 cmp [toolrec],rax
 je ext_brk
 mov rax,USER+0x100000
 ret
arch:
 cmp edi,0x1002
 jne invalid
 rangecheck rsi,1
 mov ecx,0xc0000100
 mov rax,rsi
 mov rdx,rsi
 shr rdx,32
 wrmsr
 jmp zero
map:
 test rsi,rsi
 jz invalid
 cmp rsi,UMEM
 ja invalid
 add rsi,4095
 and rsi,-4096
 test r10d,16
 jnz .fixed
 mov rdi,[nextmem]
.fixed:
 rangecheck rdi,rsi
 lea rax,[rdi+rsi]
 mov rbx,LIMIT
 cmp rax,rbx
 ja invalid
 cmp rax,[nextmem]
 jbe .clear
 mov [nextmem],rax
.clear:
 mov rbp,rdi
 mov rcx,rsi
 xor eax,eax
 rep stosb
 test r10d,32
 jnz .done
 mov rdi,r8
 call fdlookup
 jc badfd
 cmp r9,[rbx+8]
 ja .done
 mov rcx,[rbx+8]
 sub rcx,r9
 cmp rcx,rsi
 cmova rcx,rsi
 mov rsi,[rbx]
 add rsi,r9
 mov rdi,rbp
 rep movsb
.done:
 mov rax,rbp
 ret
; File descriptors reference a private array of file objects.
%include "fcntl.inc"
fdlookup:
 cmp rdi,32
 jae .bad
 lea rax,[fds]
 mov rbx,rdi
 shl rbx,4
 add rax,rbx
 mov rbx,[rax]
 test rbx,rbx
 jz .bad
 mov r11,rax
 clc
 ret
.bad:
 stc
 ret
; Match final path component, only files explicitly exposed to guests.
lookupguest:
 mov rax,USER
 cmp rdi,rax
 jb .fail
 mov rax,UT
 mov rsi,rdi
 mov ecx,512
.scan:
 cmp rdi,rax
 jae .fail
 mov dl,[rdi]
 inc rdi
 test dl,dl
 jz .found
 cmp dl,'/'
 jne .next
 mov rsi,rdi
.next:
 loop .scan
.fail:
 stc
 ret
.found:
 sub rdi,rsi
 cmp rdi,96
 ja .fail
 cmp rdi,1
 je .fail
 mov r12,rsi
 mov r13,rdi
%ifdef GEEK
 cmp byte [vim_active],1
 jne .normal
 lea rbx,[vim_obj]
 lea rdi,[rbx+16]
 mov rcx,r13
 repe cmpsb
 jne .normal
 cmp byte [vim_exists],1
 je .ok
 stc
 ret
.normal:
%endif
 lea rbx,[objects]
.loop:
 lea rdi,[rbx+16]
 mov rsi,r12
 mov rcx,r13
 repe cmpsb
 je .ok
 add rbx,112
 lea rax,[objectsend]
 cmp rbx,rax
 jb .loop
 stc
 ret
.ok:
 clc
 ret
setupfiles:
 lea rbx,[assets]
 lea rdi,[objects]
.asset:
 lea rax,[rel $$]
 mov edx,[rbx]
 add rax,rdx
 stosq
 mov eax,[rbx+4]
 stosq
 lea rsi,[rbx+8]
 mov ecx,96
 rep movsb
 add rbx,104
 lea rax,[assetend]
 cmp rbx,rax
 jb .asset
 lea rbx,[ramdisk]
.ram:
 mov rax,rdi
 mov r8,rdi
 xor eax,eax
 mov ecx,112
 rep stosb
 cmp byte [rbx],0
 je .next
 cmp byte [rbx+96],0
 je .txt
 cmp word [rbx+96],0x0102
 jne .next
 mov eax,[rbx+100]
 cmp eax,65536
 ja .next
 mov [r8+8],rax
 lea rax,[rbx+112]
 mov [r8],rax
 jmp .binary_name
.txt:
 lea rax,[rbx+112]
 mov [r8],rax
 mov rsi,rax
.len:
 cmp byte [rsi],0
 je .name
 inc rsi
 jmp .len
.name:
 sub rsi,rax
 mov [r8+8],rsi
.binary_name:
 mov rsi,rbx
 mov rdx,rsi
.base:
 lodsb
 cmp al,'/'
 jne .more
 mov rdx,rsi
.more:
 test al,al
 jnz .base
 push rdi
 lea rdi,[r8+16]
 mov rsi,rdx
 call strcopy
 pop rdi
.next:
 add rbx,66560
 lea rax,[ramend]
 cmp rbx,rax
 jb .ram
 ret
openat:
 mov rdi,rsi
 mov rsi,rdx
sysopen:
 mov r14d,esi
 xor r13d,r13d
 call lookupguest
 jnc .exists
%ifdef GEEK
 cmp byte [vim_active],1
 jne .ordinary
 test r14d,64
 jz missing
 lea rax,[vim_obj]
 cmp rbx,rax
 jne denied
 test r13,r13
 jz denied
 mov byte [vim_exists],1
 jmp .exists
.ordinary:
%endif
 test r14d,64
 jz missing
 test r13,r13
 jz missing
 lea rbx,[scratch]
 lea rdx,[scratchdata]
.find:
 cmp byte [rbx+16],0
 je .make
 add rbx,112
 add rdx,65536
 lea rax,[objectsend]
 cmp rbx,rax
 jb .find
 mov rax,-28
 ret
.make:
 mov [rbx],rdx
 mov qword [rbx+8],0
 mov rsi,r12
 lea rdi,[rbx+16]
 mov rcx,r13
 rep movsb
.exists:
%ifdef GEEK
 cmp byte [vim_active],1
 jne .ordinary_file
 test r14d,3
 jz .fd
 lea rax,[vim_obj]
 cmp rbx,rax
 jne denied
 mov byte [vim_dirty],1
.ordinary_file:
%endif
 test r14d,3
 jz .fd
 lea rax,[scratch]
 cmp rbx,rax
 jb denied
 test r14d,512
 jz .fd
 mov qword [rbx+8],0
.fd:
 lea rdi,[fds+48]
 mov eax,3
.free:
 cmp qword [rdi],0
 je .use
 add rdi,16
 inc eax
 cmp eax,32
 jb .free
 mov rax,-24
 ret
.use:
 mov [rdi],rbx
 mov qword [rdi+8],0
 test r14d,1024
 jz .ok
 mov rcx,[rbx+8]
 mov [rdi+8],rcx
.ok:
 ret
sysclose:
 cmp rdi,2
 jbe zero
 call fdlookup
 jc badfd
 mov qword [r11],0
 jmp zero
seek:
 call fdlookup
 jc badfd
 test edx,edx
 jz .go
 cmp edx,1
 je .cur
 add rsi,[rbx+8]
 jmp .go
.cur:
 add rsi,[r11+8]
.go:
 cmp rsi,UMEM
 ja invalid
 mov [r11+8],rsi
 mov rax,rsi
 ret
pread:
 rangecheck rsi,rdx
 call fdlookup
 jc badfd
 mov rax,[r11+8]
 push rax
 push r11
 mov [r11+8],r10
 call readfd
 pop r11
 pop qword [r11+8]
 ret
sysread:
 rangecheck rsi,rdx
 test rdx,rdx
 jz zero
 test edi,edi
 jz consoleinput
 call fdlookup
 jc badfd
readfd:
 mov rdi,rsi
 mov rsi,[rbx]
 add rsi,[r11+8]
 mov rcx,[rbx+8]
 sub rcx,[r11+8]
 jbe zero
 cmp rcx,rdx
 cmova rcx,rdx
 mov rax,rcx
 add [r11+8],rcx
 rep movsb
 ret
consoleinput:
%ifdef GEEK
 cmp byte [vim_active],1
 je vim_read
%endif
 cmp qword [inputleft],0
 jne .available
 push rsi
 push rdx
 call guest_input
 lea rsi,[line]
 mov byte [rsi+rcx],10
 inc rcx
 mov [inputleft],rcx
 mov [inputpos],rsi
 pop rdx
 pop rsi
.available:
 mov rdi,rsi
 mov rsi,[inputpos]
 mov rcx,[inputleft]
 cmp rcx,rdx
 cmova rcx,rdx
 mov rax,rcx
 sub [inputleft],rcx
 rep movsb
 mov [inputpos],rsi
 ret
syswrite:
 rangecheck rsi,rdx
 cmp rdi,2
 jbe .tty
 call fdlookup
 jc badfd
 lea rax,[scratch]
 cmp rbx,rax
 jb denied
 mov rdi,[r11+8]
 lea rcx,[rdi+rdx]
 cmp rcx,65536
 ja .space
 cmp rcx,[rbx+8]
 jbe .copy
 mov [rbx+8],rcx
.copy:
 mov [r11+8],rcx
 add rdi,[rbx]
 mov rcx,rdx
 mov rax,rdx
 rep movsb
 ret
.space:
%ifdef GEEK
 mov byte [vim_overflow],1
%endif
 mov rax,-28
 ret
.tty:
 push rdx
 mov rbx,rdx
.loop:
 test rbx,rbx
 jz .done
 lodsb
 dec rbx
 cmp al,9
 jne .put
 mov al,32
.put:
 call ansi_put
 jmp .loop
.done:
 pop rax
 ret
readvec:
 lea r15,[sysread]
 jmp vecio
writevec:
 lea r15,[syswrite]
vecio:
 cmp rdx,1024
 ja invalid
 mov rcx,rdx
 shl rcx,4
 rangecheck rsi,rcx
 mov r12,rsi
 mov r13,rdx
 xor r14d,r14d
.loop:
 test r13,r13
 jz .done
 mov rsi,[r12]
 mov rdx,[r12+8]
 push rdi
 call r15
 pop rdi
 test rax,rax
 js .err
 add r14,rax
 cmp rax,[r12+8]
 jb .done
 add r12,16
 dec r13
 jmp .loop
.err:
 test r14,r14
 jz .ret
.done:
 mov rax,r14
.ret:
 ret
accessat:
 mov rdi,rsi
accessfile:
 call lookupguest
 jc missing
 jmp zero
statat:
 test r10d,0x1000
 jz .path
 rangecheck rsi,1
 cmp byte [rsi],0
 jne .path
 mov rsi,rdx
 jmp sysfstat
.path:
 mov rdi,rsi
 mov rsi,rdx
 jmp sysstat
unlinkguest:
%ifdef GEEK
 cmp byte [vim_active],1
 je denied
%endif
 call lookupguest
 jc missing
 lea rax,[scratch]
 cmp rbx,rax
 jb denied
 mov byte [rbx+16],0
 mov qword [rbx+8],0
 jmp zero
sysstat:
 mov rbp,rsi
 call lookupguest
 jc missing
 mov rsi,rbp
 jmp writestat
sysfstat:
 cmp rdi,2
 ja .file
 xor ebx,ebx
 jmp writestat
.file:
 call fdlookup
 jc badfd
writestat:
 rangecheck rsi,144
 mov rdi,rsi
 xor eax,eax
 mov ecx,18
 rep stosq
 mov qword [rsi],1
 mov [rsi+8],rbx
 mov qword [rsi+16],1
 mov dword [rsi+24],0x2190
 test rbx,rbx
 jz zero
 lea rax,[emptydir]
 cmp [rbx],rax
 jne .regular
 mov dword [rsi+24],0x41ed
 jmp zero
.regular:
 mov dword [rsi+24],0x81ed
 mov rax,[rbx+8]
 mov [rsi+48],rax
 mov qword [rsi+56],4096
 jmp zero
ioctl:
%ifdef GEEK
 cmp byte [vim_active],1
 jne .normal
 cmp edi,2
 ja .normal
 cmp esi,0x5401
 je vim_tcget
 cmp esi,0x5402
 jb .normal
 cmp esi,0x5404
 jbe zero
.normal:
%endif
 cmp esi,0x540f
 je .group
 cmp esi,0x5410
 je zero
 cmp esi,0x5413
 je .winsize
 mov rax,-25
 ret
.group:
 rangecheck rdx,4
 mov dword [rdx],42
 jmp zero
.winsize:
 rangecheck rdx,8
 mov eax,[rows]
 mov [rdx],ax
 mov eax,[cols]
 mov [rdx+2],ax
 mov dword [rdx+4],0
 jmp zero
getcwd:
 cmp rsi,6
 jb invalid
 rangecheck rdi,6
 mov dword [rdi],'/hom'
 mov word [rdi+4],'e'
 mov eax,6
 ret
readlink:
 jmp missing
uname:
 rangecheck rdi,390
 xor eax,eax
 mov ecx,390
 mov rsi,rdi
 rep stosb
 mov rax,'Astra'
 mov [rsi],rax
 mov [rsi+65],rax
%ifdef GEEK
 mov dword [rsi+130],'1.12'
%else
 mov dword [rsi+130],'1.0'
%endif
 lea rax,[extrec]
 cmp [toolrec],rax
 jne .machine
 mov rax,'3.2.0-as'
 mov [rsi+130],rax
 mov dword [rsi+138],'tra1'
.machine:
 mov rax,'x86_64'
 mov [rsi+260],rax
 jmp zero
sigaction:
 test rdx,rdx
 jz zero
 rangecheck rdx,32
 mov rdi,rdx
 mov ecx,4
 xor eax,eax
 rep stosq
 ret
sigmask:
 test rdx,rdx
 jz zero
 rangecheck rdx,8
 mov qword [rdx],0
 jmp zero
limit:
 mov r10,rsi
prlimit:
 test r10,r10
 jz zero
 rangecheck r10,16
 mov qword [r10],1024
 mov qword [r10+8],1024
 jmp zero
timeval:
 mov rsi,rdi
clocktime:
 rangecheck rsi,16
 mov qword [rsi],1700000000
 mov qword [rsi+8],0
 jmp zero
pipepair:
 rangecheck rdi,8
 mov ebx,3
 mov edx,-1
 lea rsi,[fds+48]
.scan:
 cmp qword [rsi],0
 jne .step
 cmp edx,-1
 jne .found
 mov edx,ebx
 mov r8,rsi
.step:
 inc ebx
 add rsi,16
 cmp ebx,32
 jb .scan
 mov rax,-24
 ret
.found:
 lea rax,[pipeobj]
 lea rcx,[pipebuf]
 mov [rax],rcx
 mov qword [rax+8],0
 mov [r8],rax
 mov qword [r8+8],0
 mov [rsi],rax
 mov qword [rsi+8],0
 mov [rdi],edx
 mov [rdi+4],ebx
 jmp zero
; Single runnable context: no sleeping peers. Never report a fake wakeup.
guest_futex:
 rangecheck rdi,4
 test edi,3
 jnz invalid
 and esi,0x7f
 cmp esi,1
 je zero
 cmp esi,10
 je zero
 test esi,esi
 jz .wait
 cmp esi,9
 jne no_abi
.wait:
 mov rax,-11
 cmp [rdi],edx
 jne .done
 mov rax,-35
.done:
 ret
no_abi:
 mov rax,-38
 ret
random:
 test edx,~7
 jnz invalid
 test rsi,rsi
 jz zero
 rangecheck rdi,rsi
 mov eax,1
 cpuid
 bt ecx,30
 jnc no_abi
 xor r8d,r8d
.next:
 mov ecx,10
.retry:
 rdrand rdx
 jc .ok
 loop .retry
 mov rax,-11
 test r8,r8
 cmovnz rax,r8
 ret
.ok:
 mov ecx,8
.byte:
 mov [rdi+r8],dl
 inc r8
 cmp r8,rsi
 je .end
 shr rdx,8
 loop .byte
 jmp .next
.end:
 mov rax,r8
 ret
%macro abi_data 0
lastcall dd 0
nextmem dq 0
inputleft dq 0
inputpos dq 0
fds times 32*16 db 0
objects times (((assetend-assets)/104)+24)*112 db 0
libfiles times LIBMAX*112 db 0
libend:
scratch times 8*112 db 0
objectsend:
scratchdata times 8*65536 db 0
%ifdef GEEK
vim_obj times 112 db 0
vim_buf times 65537 db 0
%endif
pipeobj times 112 db 0
pipebuf times 65536 db 0
%endmacro

