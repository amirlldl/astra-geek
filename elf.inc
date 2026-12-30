; Bounded interpreter. Never jump to guest bytes.
linux_exec:
 mov r12d,[rbx+100]
 cmp r12d,120
 jb unsupported
 lea r13,[rbx+112]
 cmp dword [r13],0x464c457f
 jne unsupported
 cmp word [r13+4],0x0102
 jne unsupported
 cmp dword [r13+16],0x003e0002
 jne unsupported
 cmp qword [r13+32],64
 jne unsupported
 cmp dword [r13+54],0x00010038
 jne unsupported
 cmp dword [r13+64],1
 jne unsupported
 cmp qword [r13+72],0
 jne unsupported
 cmp [r13+96],r12
 jne unsupported
 mov r14,[r13+80]
 mov rsi,[r13+24]
 sub rsi,r14
 cmp rsi,r12
 jae unsupported
 add rsi,r13
 lea r15,[r13+r12]
 lea rdi,[guest]
 xor eax,eax
 mov ecx,8
 rep stosq
 mov ebp,8192
.next:
 cmp rsi,r15
 jae unsupported
 lodsb
 cmp al,0x0f
 je .sys
 cmp al,0x31
 je .xor
 cmp al,0x48
 je .wide
 cmp al,0xb8
 jb unsupported
 cmp al,0xbf
 ja unsupported
 and eax,7
 mov edx,eax
 lea rcx,[rsi+4]
 cmp rcx,r15
 ja unsupported
 lodsd
 lea rdi,[guest]
 mov [rdi+rdx*8],rax
 jmp .next
.xor:
 cmp rsi,r15
 jae unsupported
 lodsb
 cmp al,0xc0
 jb unsupported
 movzx ecx,al
 and eax,7
 shr ecx,3
 and ecx,7
 lea rdi,[guest]
 mov edx,[rdi+rcx*8]
 xor edx,[rdi+rax*8]
 mov [rdi+rax*8],rdx
 jmp .next
.wide:
 lea rcx,[rsi+6]
 cmp rcx,r15
 ja unsupported
 lodsw
 cmp ax,0x358d
 jne unsupported
 lodsd
 cdqe
 add rax,rsi
 sub rax,r13
 add rax,r14
 mov [guest+48],rax
 jmp .next
.sys:
 cmp rsi,r15
 jae unsupported
 lodsb
 cmp al,5
 jne unsupported
 mov rax,[guest]
 cmp rax,60
 je .exit
 cmp rax,231
 je .exit
 cmp rax,1
 jne unsupported
 mov rax,[guest+56]
 dec rax
 cmp rax,1
 ja unsupported
 mov rdi,[guest+48]
 sub rdi,r14
 cmp rdi,r12
 ja unsupported
 mov rbx,[guest+16]
 mov rax,r12
 sub rax,rdi
 cmp rbx,rax
 ja unsupported
 sub ebp,ebx
 js unsupported
 add rdi,r13
 mov [guest],rbx
.out:
 test ebx,ebx
 jz .next
 mov al,[rdi]
 inc rdi
 dec ebx
 cmp al,10
 je .put
 cmp al,32
 jb .out
 cmp al,126
 ja .out
.put:
 call putc
 jmp .out
.exit:
 movzx ebx,byte [guest+56]
 say statusmsg
 mov eax,ebx
 call number
 call nl
 jmp prompt
unsupported:
 say unsupportedmsg
 jmp prompt
fetchbin:
 cmp byte [bare],0
 jne offline
 call resolve
 jc badname
 test rbx,rbx
 jz full
 mov [binaryslot],rbx
 jmp http
receivebin:
 cmp rcx,120
 jb unsupported
 cmp rcx,65536
 ja unsupported
 cmp dword [rsi],0x464c457f
 jne unsupported
 mov rbx,[binaryslot]
 push rcx
 call newslot
 pop rcx
 mov byte [rbx+96],2
 mov [rbx+100],ecx
 lea rdi,[rbx+112]
 rep movsb
 jmp changed
%macro elf_data 0
guest times 8 dq 0
binaryslot dq 0
unsupportedmsg db 'ELF: unsupported format, instruction, syscall or range.',10,0
elfstart: incbin 'hello.elf'
elfend:
%endmacro


