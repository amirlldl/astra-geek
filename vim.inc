; One user-selected text file, staged separately from the read-only ELF assets.
neo_cmd:
 lea rsi,[neo_empty]
 lea rbx,[neo_app]
 jmp starttool
neo_snapshot:
 rangecheck rdi,209
 lea rsi,[activecfg]
 mov ecx,192
 rep movsb
 mov eax,[pixel_w]
 stosd
 mov eax,[pixel_h]
 stosd
 mov eax,[cols]
 stosd
 mov eax,[rows]
 stosd
 mov al,[mounted]
 cmp byte [bare],0
 je .store
 xor al,al
.store:
 stosb
 jmp zero
vim_cmd:
 cmp byte [graphics],1
 jne neednative
 cmp byte [bare],0
 jne offline
 cmp byte [cpuok],1
 jne neednative
 cmp byte [rsi],0
 jne .name
 lea rsi,[vim_default]
.name:
 lea rdi,[vim_version]
 call same
 jc .version
 cmp byte [rsi],'-'
 je .invalid
 call resolve
 mov byte [vim_exists],0
 jnc .new
 cmp byte [rbx+96],0
 jne .invalid
 mov byte [vim_exists],1
 jmp .target
.new:
 test rbx,rbx
 jz full
.target:
 cmp byte [rsi],0
 jne .invalid
 mov [vim_slot],rbx
 mov al,[vim_exists]
 mov [vim_exists_before],al
 lea rsi,[pathbuf]
 mov rdx,rsi
.scan:
 lodsb
 test al,al
 jz .args
 cmp al,34
 je .invalid
 cmp al,39
 je .invalid
 cmp al,'/'
 jne .scan
 mov rdx,rsi
 jmp .scan
.args:
 cmp byte [rdx],0
 je .invalid
 cmp byte [rdx],'-'
 je .invalid
 cmp byte [rdx],'+'
 je .invalid
 lea rsi,[pathbuf]
 lea rdi,[vim_path]
 call strcopy
 mov rsi,rdx
 lea rdi,[vim_obj+16]
 call strcopy
 lea rsi,[vim_flags]
 lea rdi,[vim_args]
 call strcopy
 dec rdi
 lea rsi,[vim_obj+16]
 call strcopy
 lea rdi,[vim_buf]
 mov [vim_obj],rdi
 cmp byte [vim_exists],1
 jne .empty
 lea rsi,[rbx+112]
 call strcopy
 dec rdi
.empty:
 sub rdi,[vim_obj]
 mov [vim_obj+8],rdi
 mov byte [vim_active],1
 mov byte [vim_dirty],0
 mov byte [vim_overflow],0
 mov dword [vim_pending],0
 call clear
 lea rsi,[vim_args]
.version:
 lea rbx,[vimapp]
 jmp starttool
.invalid:
 say vim_usage
 jmp prompt
vim_exit:
 mov r12d,edi
 mov byte [vim_active],0
 call leave_vm
 call normalcolor
 test r12d,r12d
 jnz .error
 call clear
 cmp byte [vim_dirty],0
 je prompt
 cmp byte [vim_overflow],0
 jne .error
 mov rcx,[vim_obj+8]
 cmp rcx,65536
 ja .error
 lea rdi,[vim_buf]
 test rcx,rcx
 jz .ok
 xor eax,eax
 repne scasb
 je .error
.ok:
 mov rbx,[vim_slot]
 cmp byte [vim_exists_before],1
 je .save
 lea rsi,[vim_path]
 lea rdi,[pathbuf]
 call strcopy
 call newslot
.save:
 lea rsi,[vim_buf]
 lea rdi,[rbx+112]
 mov rcx,[vim_obj+8]
 rep movsb
 mov byte [rdi],0
 say vim_written
 say vim_path
 call nl
 jmp changed
.error:
 say vim_error
 mov eax,r12d
 call number
 call nl
 jmp prompt

; Linux x86-64 terminal calls, enabled only for the editor.
vim_tcget:
 rangecheck rdx,36
 mov rdi,rdx
 xor eax,eax
 mov ecx,36
 rep stosb
 mov dword [rdx+8],0xbf
 mov dword [rdx+12],0x8a3b
 mov dword [rdx+17],0x157f1c03
 mov byte [rdx+21],4
 mov byte [rdx+23],1
 jmp zero
vim_select:
 cmp edi,1
 jne zero
 test rsi,rsi
 jz zero
 rangecheck rsi,8
 test byte [rsi],1
 jz zero
 mov ebx,-1
 test r8,r8
 jz .go
 rangecheck r8,16
 mov ebx,0
 cmp qword [r8],0
 jne .go_long
 cmp qword [r8+8],0
 je .go
 mov ebx,1
 jmp .go
.go_long:
 mov ebx,-1
.go:
 call vim_wait
 ret
vim_poll:
 cmp esi,1
 jne zero
 rangecheck rdi,8
 mov word [rdi+6],0
 cmp dword [rdi],0
 jne zero
 test byte [rdi+4],1
 jz zero
 mov ebx,edx
 cmp dword [lastcall],271
 jne .go
 mov ebx,-1
 test rdx,rdx
 jz .go
 rangecheck rdx,16
 cmp qword [rdx],0
 jne .go
 xor ebx,ebx
 cmp qword [rdx+8],0
 setne bl
.go:
 push rdi
 call vim_wait
 pop rdi
 mov [rdi+6],ax
 ret
vim_read:
 ; Batch consecutive keystrokes, including arrow key escape sequences.
 mov r12,rsi
 mov r13,rdx
 xor r14d,r14d
 mov ebx,-1
.more:
 call vim_wait
 test eax,eax
 jz .done
 mov eax,[vim_pending]
 mov [r12+r14],al
 shr eax,8
 mov [vim_pending],eax
 inc r14
 xor ebx,ebx
 cmp r14,r13
 jb .more
.done:
 mov rax,r14
 ret
vim_sleep:
 ; Keep keys pending during redraws. The game delay consumes Escape.
 call leave_vm
 mov [vm_saved_sp],rsp
 lea rsp,[fwstack]
 mov rax,rbx
 xor edx,edx
 mov ecx,1000
 div rcx
 mov rcx,rax
 mov rax,[boot]
 fw [rax+248]
 mov rsp,[vm_saved_sp]
 call enter_vm
 jmp zero
vim_wait:
 cmp dword [vim_pending],0
 jne .ready
 call leave_vm
 mov [vm_saved_sp],rsp
 lea rsp,[fwstack]
 call vim_cursor
.next:
 mov rcx,[cin]
 lea rdx,[keystroke]
 fw [rcx+8]
 test rax,rax
 jz .got
 test ebx,ebx
 jz .empty
 mov ecx,2000
 mov rax,[boot]
 fw [rax+248]
 test ebx,ebx
 js .next
 dec ebx
 jmp .next
.got:
 movzx eax,word [keystroke+2]
 test eax,eax
 jnz .byte
 movzx eax,word [keystroke]
 cmp eax,23
 je .escape
 cmp eax,1
 jb .next
 cmp eax,4
 ja .next
 lea rdx,[vim_arrows]
 movzx eax,byte [rdx+rax-1]
 shl eax,16
 or eax,0x5b1b
 jmp .store
.escape:
 mov eax,27
.byte:
 and eax,127
.store:
 mov [vim_pending],eax
.empty:
 call vim_cursor
 mov rsp,[vm_saved_sp]
 call enter_vm
 cmp dword [vim_pending],0
 je zero
.ready:
 jmp one
vim_cursor:
 mov eax,[cypos]
 imul eax,[cell_h]
 add eax,[cell_h]
 dec eax
 imul eax,[pitch]
 mov ecx,[cell_w]
 mov edx,[cxpos]
 imul edx,ecx
 lea rax,[rax+rdx*4]
 add rax,[fb]
.loop:
 xor dword [rax],0xffffff
 add rax,4
 loop .loop
 ret

%include "vimterm.inc"
%macro vim_data 0
vim_active db 0
vim_dirty db 0
vim_overflow db 0
vim_exists db 0
vim_exists_before db 0
vim_arrows db 'ABCD'
vim_pending dd 0
vim_slot dq 0
neo_empty db 0
vim_default db 'notes.txt',0
vim_version db '--version',0
vim_flags db "-Nu NONE -i NONE -n -N -T builtin_xterm --cmd 'set nobackup nowritebackup noswapfile nofsync nomodeline nottyfast t_RV= t_u7= t_Co=0' -- ",0
vim_args times 384 db 0
vim_path times 96 db 0
vim_usage db 'vim [FILE]    One Astra text file at a time.',10,0
vim_written db 'Saved ',0
vim_error db 'Editor stopped or file exceeds 64 KiB. Original unchanged. Code ',0
vim_term_data
%endmacro
