 mov r8,[med_root]
 mov r9d,131072
 call diskread
 jc .error
 lea rbx,[sectorbuf]
.next:
 cmp byte [rbx],0
 je .error
 cmp word [rbx],0x0285
 jne .skip
 test byte [rbx+4],0x10
 jnz .skip
 cmp word [rbx+32],0x03c0
 jne .skip
 cmp byte [rbx+64],0xc1
 jne .skip
 movzx ecx,byte [med_len]
 cmp [rbx+35],cl
 jne .skip
.compare:
 mov ax,[rbx+64+rcx*2]
 cmp ax,'A'
 jb .match
 cmp ax,'Z'
 ja .match
 add ax,32
.match:
 lea rdx,[med_name]
 cmp ax,[rdx+rcx*2-2]
 jne .skip
 loop .compare
 mov rax,[rbx+40]
 test rax,rax
 jz .error
 cmp rax,[rbx+56]
 jne .error
 cmp rax,[med_cap]
 ja .error
 mov [med_size],rax
 mov [med_left],rax
 mov r8d,[rbx+52]
 sub r8d,2
 cmp r8d,[clusters]
 jae .error
 shl r8,8
 mov eax,[heap]
 add r8,rax
 mov [med_lba],r8
 jmp .chunk
.skip:
 add rbx,32
 lea rax,[sectorbuf+131072-96]
 cmp rbx,rax
 jbe .next
.error:
 mov qword [med_size],-1
 jmp .return
.chunk:
 mov r8,[med_lba]
 mov rax,[med_left]
 mov ecx,131072
 cmp rax,rcx
 cmova rax,rcx
 mov [med_count],rax
 lea r9,[rax+511]
 and r9,-512
 mov rax,r9
 shr rax,9
 add rax,r8
 mov [med_lba],rax
 dec rax
 cmp rax,[lastblock]
 ja .error
 call diskread
 jc .error
 mov rdi,[med_dest]
 lea rsi,[sectorbuf]
 mov rcx,[med_count]
 rep movsb
 mov [med_dest],rdi
 mov rax,[med_count]
 sub [med_left],rax
 jz .done
 jmp .chunk
.return:
.done:
 ret

