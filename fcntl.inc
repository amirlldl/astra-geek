; F_DUPFD and F_DUPFD_CLOEXEC. Guest shells duplicate source files above fd 9.
guest_fcntl:
 test esi,esi
 jz .dup
 cmp esi,1030
 jne zero
.dup:
 cmp rdx,32
 jae invalid
 call fdlookup
 jc badfd
 mov eax,3
 cmp rdx,rax
 cmovb rdx,rax
 lea r8,[fds]
.next:
 mov rsi,rdx
 shl rsi,4
 cmp qword [r8+rsi],0
 je .set
 inc rdx
 cmp rdx,32
 jb .next
 mov rax,-24
 ret
.set:
 mov [r8+rsi],rbx
 mov rcx,[r11+8]
 mov [r8+rsi+8],rcx
 mov rax,rdx
 ret
