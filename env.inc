; A local command path, searched before /bin. No privilege boundary.
venv:
 call resolve
 jc badname
 call newslot
 mov byte [rbx+96],1
 call commit
 jmp selectenv
activate:
 cmp byte [rsi],0
 je badname
 call resolve
 call dircheck
selectenv:
 lea rsi,[pathbuf]
 lea rdi,[envpath]
 call strcopy
 jmp prompt
deactivate:
 mov byte [envpath],0
 jmp prompt
which:
 mov byte [locateonly],1
 jmp launch
rmdir:
 call resolve
 jnc badname
 cmp byte [rbx+96],1
 jne badname
 lea rax,[ramdisk+stride*2]
 cmp rbx,rax
 jb badname
 mov r15,rbx
 lea rbx,[ramdisk]
.loop:
 mov rsi,rbx
 call inside
 jc .busy
 add rbx,stride
 lea rax,[ramend]
 cmp rbx,rax
 jb .loop
 lea rsi,[workdir]
 call inuse
 jc .busy
 lea rsi,[envpath]
 call inuse
 jc .busy
 mov rdi,r15
 mov ecx,stride
 xor eax,eax
 rep stosb
 jmp changed
.busy:
 say busymsg
 jmp prompt
inuse:
 call inside
 jc .yes
 cmp byte [rdi],0
 jne .no
 cmp byte [rsi],0
 jne .no
.yes:
 stc
 ret
.no:
 clc
 ret
inside:
 lea rdi,[pathbuf]
.next:
 mov al,[rdi]
 test al,al
 jz .end
 cmp al,[rsi]
 jne .no
 inc rdi
 inc rsi
 jmp .next
.end:
 cmp byte [rsi],'/'
 jne .no
 stc
 ret
.no:
 clc
 ret
%macro env_data 0
busymsg db 'Directory not empty or in use.',10,0
envpath times 96 db 0
locateonly db 0
previous times 256 db 0
recall db 0
%endmacro
