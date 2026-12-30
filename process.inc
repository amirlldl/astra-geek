; Two nested synchronous child processes. The suspended parent lives in supervisor RAM.
forkone:
 cmp dword [lastcall],56
 jne .single
 test edi,0x10000
 jnz .busy
.single:
 cmp byte [childactive],2
 jae .busy
 mov [clonearg],rsi
 cmp byte [childactive],0
 je .first
 lea rsi,[parentframe]
 lea rdi,[outerstate]
 mov ecx,statesize
 rep movsb
.first:
 inc byte [childactive]
 mov rax,[toolrec]
 mov [parenttool],rax
 mov byte [waitable],0
 mov rsi,USER
 lea rdi,[image_end+UMEM]
 cmp byte [childactive],1
 je .save
 add rdi,UMEM
.save:
 mov ecx,UMEM/8
 rep movsq
 lea rsi,[sysstack-112]
 lea rdi,[parentframe]
 mov ecx,14
 rep movsq
 lea rsi,[fds]
 lea rdi,[parentfds]
 mov ecx,64
 rep movsq
 mov rax,[user_sp]
 mov [parentsp],rax
 mov rax,[nextmem]
 mov [parentnext],rax
 mov rax,[extbreak]
 mov [parentbrk],rax
 mov rax,[inputleft]
 mov [parentleft],rax
 mov rax,[inputpos]
 mov [parentpos],rax
 mov ecx,0xc0000100
 rdmsr
 mov [parentfs],eax
 mov [parentfs+4],edx
 fxsave64 [parentfp]
 cmp dword [lastcall],56
 jne zero
 mov rax,[clonearg]
 test rax,rax
 jz zero
 mov [user_sp],rax
 jmp zero
.busy:
 mov rax,-11
 ret
resumeparent:
 movzx eax,dil
 shl eax,8
 mov [childstatus],eax
 mov byte [waitable],1
 dec byte [childactive]
 lea rsi,[image_end+UMEM]
 cmp byte [childactive],0
 je .restore
 add rsi,UMEM
.restore:
 mov rdi,USER
 mov ecx,UMEM/8
 rep movsq
 lea rsi,[parentfds]
 lea rdi,[fds]
 mov ecx,64
 rep movsq
 lea rsi,[parentframe]
 lea rdi,[sysstack-112]
 mov ecx,14
 rep movsq
 mov rax,[parentsp]
 mov [user_sp],rax
 mov rax,[parentbrk]
 mov [extbreak],rax
 mov rax,[parentnext]
 mov [nextmem],rax
 mov rax,[parentleft]
 mov [inputleft],rax
 mov rax,[parentpos]
 mov [inputpos],rax
 mov rax,[parenttool]
 mov [toolrec],rax
 mov ecx,0xc0000100
 mov eax,[parentfs]
 mov edx,[parentfs+4]
 wrmsr
 fxrstor64 [parentfp]
 cmp byte [childactive],0
 je .back
 lea rdi,[parentframe]
 lea rsi,[outerstate]
 mov ecx,statesize
 rep movsb
.back:
 lea rsp,[sysstack-112]
 movzx eax,byte [childactive]
 add eax,43
 jmp restore_regs
waitone:
 cmp byte [waitable],0
 je .none
 test rsi,rsi
 jz .return
 rangecheck rsi,4
 mov eax,[childstatus]
 mov [rsi],eax
.return:
 mov byte [waitable],0
 movzx eax,byte [childactive]
 add eax,43
 ret
.none:
 mov rax,-10
 ret
execguest:
 mov r14,rsi
 call lookupguest
 jc missing
 lea rax,[objects]
 sub rbx,rax
 cmp rbx,((exec_end-assets)/104)*112
 jae denied
 mov rax,rbx
 xor edx,edx
 mov ecx,112
 div ecx
 imul eax,104
 lea rbx,[assets]
 add rbx,rax
 lea rax,[zapp]
 cmp rbx,rax
 jne .safe
 cmp byte [zready],1
 jne denied
.safe:
 lea rdi,[childargs]
 lea r8,[childargs+2000]
 mov ecx,64
.args:
 add r14,8
 rangecheck r14,8
 mov rsi,[r14]
 test rsi,rsi
 jz .done
 mov al,39
 stosb
.copy:
 rangecheck rsi,1
 lodsb
 test al,al
 jz .next
 cmp al,39
 je invalid
 cmp rdi,r8
 jae invalid
 stosb
 jmp .copy
.next:
 mov al,39
 stosb
 mov al,32
 stosb
 cmp rdi,r8
 jae invalid
 dec ecx
 jnz .args
 jmp invalid
.done:
 mov byte [rdi],0
 lea rsi,[childargs]
 jmp starttool
duplicate:
 cmp rsi,32
 jae badfd
 call fdlookup
 jc badfd
 mov rax,rsi
 shl rsi,4
 lea rdi,[fds]
 mov [rdi+rsi],rbx
 mov rdx,[r11+8]
 mov [rdi+rsi+8],rdx
 ret
artifacts:
 lea rbx,[scratch]
.next:
 cmp byte [rbx+16],0
 je .advance
 lea rsi,[rbx+16]
 call puts
 say space3
 mov eax,[rbx+8]
 call number
 say byte3
 mov rsi,[rbx]
 mov ebp,[rbx+8]
 cmp ebp,16
 jbe .loop
 mov ebp,16
.loop:
 test ebp,ebp
 jz .end
 lodsb
 push rax
 shr al,4
 call hexchar
 pop rax
 and al,15
 call hexchar
 mov al,32
 call putc
 dec ebp
 jmp .loop
.end:
 call nl
.advance:
 add rbx,112
 lea rax,[objectsend]
 cmp rbx,rax
 jb .next
 jmp prompt
hexchar:
 cmp al,10
 jb .num
 add al,7
.num:
 add al,48
 jmp putc
%macro process_data 0
space3 db '  ',0
byte3 db ' bytes   ',0
childactive db 0
waitable db 0
childstatus dd 0
parentframe times 112 db 0
parentfds times 512 db 0
parentsp dq 0
parentnext dq 0
parentbrk dq 0
parentfs dq 0
parentleft dq 0
parentpos dq 0
childargs times 2048 db 0
align 16,db 0
parentfp times 512 db 0
parenttool dq 0
statesize equ $-parentframe
outerstate times statesize db 0
clonearg dq 0
%endmacro






