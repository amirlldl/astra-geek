; A minimal CSI parser for terminal programs. Only clear and cursor motion.
ansi_put:
%ifdef GEEK
 cmp byte [vim_active],1
 je vim_out
%endif
 cmp byte [escstate],0
 jne .esc
 cmp al,27
 jne putc
 mov byte [escstate],1
 ret
.esc:
 cmp byte [escstate],1
 jne .arg
 mov byte [escstate],0
 cmp al,'['
 jne .return
 mov byte [escstate],2
 mov dword [escarg],0
.return:
 ret
.arg:
 cmp al,'0'
 jb .final
 cmp al,'9'
 ja .final
 sub al,'0'
 movzx eax,al
 imul edx,[escarg],10
 add eax,edx
 and eax,4095
 mov [escarg],eax
 ret
.final:
 mov byte [escstate],0
%ifdef GEEK
 cmp al,'m'
 jne .motion
 lea rdx,[neo_app]
 cmp [toolrec],rdx
 jne .return
 cmp dword [escarg],36
 je accent
 cmp dword [escarg],34
 je titlecolor
 jmp normalcolor
.motion:
%endif
 cmp al,'H'
 je .home
 cmp al,'J'
 je clear
 cmp al,'A'
 jne .return
 mov eax,[escarg]
 test eax,eax
 jnz .up
 inc eax
.up:
 sub [cypos],eax
 jnc .return
 mov dword [cypos],0
 ret
.home:
 mov qword [cxpos],0
 ret
clock_nanosleep:
 mov rdi,rdx
nanosleep:
 rangecheck rdi,16
 mov rax,[rdi]
 cmp rax,30
 ja invalid
 mov rdx,[rdi+8]
 cmp rdx,1000000000
 jae invalid
 imul rax,1000000000
 add rax,rdx
 mov rbx,rax
%ifdef GEEK
 cmp byte [vim_active],1
 je vim_sleep
%endif
 call guest_pause
 test eax,eax
 jz zero
 call nl
 xor edi,edi
 jmp appexit


rawpause:
 imul rbx,2
 rdtsc
 shl rdx,32
 or rax,rdx
 add rbx,rax
.wait:
 cmp byte [usbactive],1
 jne .ps
 call xpoll
 cmp eax,27
 je one
 jmp .delay
.ps:
 in al,0x64
 test al,1
 jz .delay
 in al,0x60
 cmp al,1
 je one
.delay:
 pause
 rdtsc
 shl rdx,32
 or rax,rdx
 cmp rax,rbx
 jb .wait
 jmp zero
