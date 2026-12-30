; Astra syscall 600: present 800x450 BGRX, letterboxed. NULL clears.
present:
 cmp byte [graphics],1
 jne invalid
 test rdi,rdi
 jnz .draw
 call fb_clear
 jmp zero
.draw:
 rangecheck rdi,800*450*4
 mov rsi,rdi
 mov r8d,[cols]
 shl r8d,3
 mov r9d,[rows]
 shl r9d,4
 ; reserve two lines of text if possible
 sub r9d,32
 mov eax,r8d
 imul eax,9
 shr eax,4
 cmp eax,r9d
 jbe .width
 mov eax,r9d
 shl eax,4
 xor edx,edx
 mov ecx,9
 div ecx
 mov r8d,eax
 jmp .size
.width:
 mov r9d,eax
.size:
 mov eax,[rows]
 shl eax,4
 sub eax,r9d
 shr eax,1
 imul eax,[pitch]
 mov edi,[cols]
 shl edi,3
 sub edi,r8d
 lea rdi,[rax+rdi*2]
 add rdi,[fb]
 mov eax,800<<16
 xor edx,edx
 div r8d
 mov r10d,eax
 xor r11d,r11d
.line:
 mov eax,r11d
 imul eax,450
 xor edx,edx
 div r9d
 imul eax,3200
 lea rbx,[rsi+rax]
 xor edx,edx
 xor ecx,ecx
.pixel:
 mov eax,edx
 shr eax,16
 mov eax,[rbx+rax*4]
 cmp byte [goporder],1
 je .store
 bswap eax
 shr eax,8
.store:
 mov [rdi+rcx*4],eax
 add edx,r10d
 inc ecx
 cmp ecx,r8d
 jb .pixel
 mov eax,[pitch]
 add rdi,rax
 inc r11d
 cmp r11d,r9d
 jb .line
 jmp zero
; 601: firmware key (blocking). Keep guest pointers off firmware stack.
app_stall:
 cmp byte [bare],0
 jne invalid
 cmp rdi,50000
 ja invalid
 mov rbx,rdi
 call leave_vm
 mov [vm_saved_sp],rsp
 lea rsp,[fwstack]
 mov rcx,rbx
 mov rax,[boot]
 fw [rax+248]
 mov rsp,[vm_saved_sp]
 call enter_vm
 jmp zero
video_poll:
 mov ebx,1
 jmp video_common
video_key:
 xor ebx,ebx
video_common:
 cmp byte [bare],0
 jne invalid
 call leave_vm
 mov [vm_saved_sp],rsp
 lea rsp,[fwstack]
.poll:
 mov rcx,[cin]
 lea rdx,[keystroke]
 fw [rcx+8]
 test rax,rax
 jz .ready
 test ebx,ebx
 jz .sleep
 mov dword [keystroke],0
 jmp .ready
.sleep:
 mov ecx,5000
 mov rax,[boot]
 fw [rax+248]
 jmp .poll
.ready:
 mov rsp,[vm_saved_sp]
 call enter_vm
 movzx eax,word [keystroke+2]
 test ebx,ebx
 jz .esc
 test eax,eax
 jnz .esc
 movzx eax,word [keystroke]
 shl eax,8
.esc:
 cmp word [keystroke],23
 jne .done
 mov eax,27
.done:
 ret
