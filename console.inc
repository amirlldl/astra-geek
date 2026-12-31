quit:
 cmp byte [bare],0
 jne reset_cpu
 mov rsp,[returnstack]
 pop r15
 pop r14
 pop r13
 pop r12
 pop rdi
 pop rsi
 pop rbp
 pop rbx
 xor eax,eax
 ret
clear:
 cmp byte [graphics],0
 jne fb_clear
 mov rcx,[cout]
 fw [rcx+48]
 ret
color:
 cmp byte [graphics],0
 jne fb_color
 mov edx,ecx
 mov rcx,[cout]
 fw [rcx+40]
 ret
nl:
 mov al,10
putc:
 cmp byte [graphics],0
 jne fb_put
 movzx eax,al
 mov [wide],ax
 lea rdx,[wide]
 cmp al,10
 jne .out
 lea rdx,[crlf]
.out:
 mov rcx,[cout]
 fw [rcx+8]
 ret
puts:
 push rsi
.loop:
 lodsb
 test al,al
 jz .done
 cmp al,10
 je .put
 cmp al,32
 jb .loop
.put:
 call putc
 jmp .loop
.done:
 pop rsi
 ret
number:
 test eax,eax
 jns positive
 neg eax
 push rax
 mov al,'-'
 call putc
 pop rax
positive:
 xor edx,edx
 mov ecx,10
 div ecx
 push rdx
 test eax,eax
 jz .last
 call positive
.last:
 pop rax
 add al,'0'
 jmp putc
key:
%ifndef CORE
 cmp byte [bare],0
 je .fwkey
 cmp byte [usbactive],1
 je usbkey
 jmp ps2key
%endif
.fwkey:
 mov rcx,[cin]
 lea rdx,[keystroke]
 fw [rcx+8]
 test rax,rax
 jz .got
 mov rax,[boot]
 mov ecx,1
 mov rdx,[cin]
 add rdx,16
 lea r8,[index]
 fw [rax+96]
 jmp key
.got:
 cmp word [keystroke],2
 jne .notdown
 mov eax,257
 ret
.notdown:
 cmp word [keystroke],1
 jne .esc
 mov eax,256
 ret
.esc:
 cmp word [keystroke],23
 jne .ascii
 mov eax,27
 ret
.ascii:
 movzx eax,word [keystroke+2]
 ret
skip:
 mov al,[rsi]
 test al,al
 jz .end
 cmp al,32
 ja .end
 inc rsi
 jmp skip
.end:
 ret
wordmatch:
 push rsi
.loop:
 mov al,[rdi]
 test al,al
 jz .end
 inc rdi
 cmp al,[rsi]
 jne .no
 inc rsi
 jmp .loop
.end:
 mov al,[rsi]
 cmp al,'a'
 jb .ok
 cmp al,'z'
 jbe .no
.ok:
 add rsp,8
 stc
 ret
.no:
 pop rsi
 clc
 ret
