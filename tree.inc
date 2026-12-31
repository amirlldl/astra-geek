; Read-only variable length RAM checkout outside the three guest memory regions.
%define SNAP (image_end+0x50000000)
git_fetch:
 mov eax,5
 jmp git_native
git_branches:
 mov eax,4
 jmp git_native
snapshot_ready:
 lea rbx,[SNAP]
 say ram_notice
 lea rsi,[rbx+4]
 call puts
 call nl
 mov eax,[rbx]
 call number
 say ram_files
 mov eax,[native_count]
 call number
 say ram_bytes
 jmp prompt
git_ls:
 xor r14d,r14d
 jmp tree_find
git_show:
 mov r14d,1
 jmp tree_find
git_save:
 mov r14d,2
tree_find:
 mov r13,rsi
 lea r12,[SNAP]
 mov r15d,[r12]
 test r15d,r15d
 jz .missing
 add r12,64
.next:
 lea rsi,[r12+8]
 mov rdi,r13
 test r14d,r14d
 jnz .match
.prefix:
 cmp byte [rdi],0
 je .show
 cmpsb
 je .prefix
 jmp .advance
.show:
 mov eax,[r12]
 call number
 say gap3
 lea rsi,[r12+8]
 call puts
 call nl
 jmp .advance
.match:
 call same
 jc .found
.advance:
 mov eax,[r12]
 lea r12,[r12+rax+265]
 dec r15d
 jnz .next
 test r14d,r14d
 jz prompt
.missing:
 say ram_missing
 jmp prompt
.found:
 cmp r14d,2
 je .save
 lea rsi,[r12+264]
 mov r13d,[r12]
 xor r14d,r14d
 xor r15d,r15d
.print:
 test r13d,r13d
 jz .end
 dec r13d
 lodsb
 test al,al
 jz .end
 cmp al,13
 je .print
 cmp al,10
 je .newline
 cmp al,32
 jae .visible
 mov al,32
.visible:
 call putc
 inc r15d
 cmp r15d,[cols]
 jb .print
 jmp .row
.newline:
 call nl
.row:
 xor r15d,r15d
 inc r14d
 mov eax,[rows]
 sub eax,3
 cmp r14d,eax
 jb .print
 say more11
 call key
 cmp al,'q'
 je .end
 cmp al,27
 je .end
 call nl
 xor r14d,r14d
 jmp .print
.end:
 call nl
 jmp prompt
.save:
 cmp dword [r12],65536
 ja .limit
 lea rsi,[r12+8]
 mov rdi,rsi
.scan:
 lodsb
 test al,al
 jz .copy
 cmp al,32
 jbe .limit
 cmp al,'/'
 jne .scan
 mov rdi,rsi
 jmp .scan
.copy:
 mov rax,rsi
 sub rax,rdi
 cmp rax,89
 ja .limit
 mov rsi,rdi
 lea rdi,[pathbuf]
 mov dword [rdi],'/hom'
 mov word [rdi+4],'e/'
 add rdi,6
 call strcopy
 call lookup
 jc .exists
 call newslot
 lea rsi,[r12+264]
 lea rdi,[rbx+112]
 mov ecx,[r12]
 mov [rbx+100],ecx
 push rdi
 rep movsb
 pop rdi
 mov ecx,[r12]
 test ecx,ecx
 jz .done
 xor eax,eax
 repne scasb
 jne .done
 mov word [rbx+96],0x0102
.done:
 say pathbuf
 call nl
 jmp changed
.exists:
 say conflictmsg
 jmp prompt
.limit:
 say ram_limit
 jmp prompt
%macro tree_data 0
more11 db '-- more --  Space: next   q: stop',0
ram_notice db 'RAM checkout  /  ',0
ram_files db ' files  /  ',0
ram_bytes db ' bytes including index. git ls | git show PATH | git save PATH',10,0
ram_missing db 'No matching file. Run git fetch [-b BRANCH] OWNER/REPO then git ls',10,0
ram_limit db 'DAT export needs a short filename without spaces and at most 64 KiB.',10,0
kwbranches db 'branches',0
kwfetch db 'fetch',0
kwlsram db 'ls',0
kwshowram db 'show',0
kwsaveram db 'save',0
retry_msg db 'Retrying DHCP...',10,0
retry_left db 0
%endmacro
