; 24 directory entries. Paths canonicalized into pathbuf, data offset 112.
%define stride 66560
%include "disk.inc"
initfs:
 call mount
 cmp byte [ramdisk],0
 jne .done
 lea rsi,[home]
 lea rdi,[ramdisk]
 call strcopy
 mov byte [ramdisk+96],1
 lea rsi,[bin]
 lea rdi,[ramdisk+stride]
 call strcopy
 mov byte [ramdisk+stride+96],1
 lea rsi,[helloname]
 lea rdi,[ramdisk+stride*2]
 call strcopy
 mov byte [ramdisk+stride*2+96],2
 mov dword [ramdisk+stride*2+100],elfend-elfstart
 lea rdi,[ramdisk+stride*2+112]
 lea rsi,[elfstart]
 mov ecx,elfend-elfstart
 rep movsb
 lea rsi,[primename]
 lea rdi,[ramdisk+stride*3]
 call strcopy
 lea rsi,[primefile]
 lea rdi,[ramdisk+stride*3+112]
 call strcopy
.done:
 ret
strcopy:
 lodsb
 stosb
 test al,al
 jnz strcopy
 ret
resolve:
 lea rdx,[workdir]
resolvebase:
 call skip
 lea rdi,[pathbuf]
 cmp al,'/'
 je .root
 push rsi
 mov rsi,rdx
 call strcopy
 dec rdi
 pop rsi
 jmp .part
.root:
 mov al,'/'
 stosb
.part:
 cmp byte [rsi],'/'
 jne .test
 inc rsi
 jmp .part
.test:
 cmp byte [rsi],32
 jbe .done
 mov rdx,rsi
.scan:
 cmp byte [rsi],32
 jbe .got
 cmp byte [rsi],'/'
 je .got
 inc rsi
 jmp .scan
.got:
 mov rcx,rsi
 sub rcx,rdx
 cmp ecx,1
 jne .parent
 cmp byte [rdx],'.'
 je .part
.parent:
 cmp ecx,2
 jne .add
 cmp word [rdx],'..'
 jne .add
 lea rax,[pathbuf+1]
.back:
 cmp rdi,rax
 je .part
 dec rdi
 cmp byte [rdi],'/'
 jne .back
 jmp .part
.add:
 lea rax,[pathbuf+1]
 cmp rdi,rax
 je .copy
 mov al,'/'
 stosb
.copy:
 lea rax,[rdi+rcx]
 lea r8,[pathbuf+95]
 cmp rax,r8
 ja badname
 push rsi
 mov rsi,rdx
 rep movsb
 pop rsi
 jmp .part
.done:
 mov byte [rdi],0
 call skip
 jmp lookup
lookup:
 lea rbx,[ramdisk]
 xor r8d,r8d
.next:
 cmp byte [rbx],0
 jne .compare
 mov r8,rbx
 jmp .advance
.compare:
 push rsi
 lea rsi,[pathbuf]
 mov rdi,rbx
.loop:
 lodsb
 scasb
 jne .no
 test al,al
 jnz .loop
 pop rsi
 stc
 ret
.no:
 pop rsi
.advance:
 add rbx,stride
 lea rax,[ramend]
 cmp rbx,rax
 jb .next
 mov rbx,r8
 clc
 ret
dircheck:
 cmp word [pathbuf],'/'
 je .ok
 call lookup
 jnc badname
 cmp byte [rbx+96],1
 jne badname
.ok:
 ret
newslot:
 test rbx,rbx
 jz full
 cmp word [pathbuf],'/'
 je badname
 push rbx
 lea rdi,[pathbuf]
.find:
 cmp byte [rdi],0
 je .last
 inc rdi
 jmp .find
.last:
 dec rdi
 cmp byte [rdi],'/'
 jne .last
 lea rax,[pathbuf]
 cmp rdi,rax
 je .root
 push rdi
 mov byte [rdi],0
 call dircheck
 pop rdi
 mov byte [rdi],'/'
.root:
 pop rbx
 mov rdi,rbx
 xor eax,eax
 mov ecx,stride
 rep stosb
 push rsi
 lea rsi,[pathbuf]
 mov rdi,rbx
 call strcopy
 pop rsi
 ret
target:
 cmp byte [rsi],0
 je badname
 call resolve
 jc .existing
 jmp newslot
.existing:
 cmp byte [rbx+96],0
 jne badname
 ret
require_file:
 call resolve
 jnc badname
 cmp byte [rbx+96],1
 je badname
 ret
textfile:
 call require_file
 cmp byte [rbx+96],0
 jne badname
 ret
badname:
 say namemsg
 jmp prompt
changed:
 call commit
 jmp prompt
save:
 call target
savebuffer:
 lea rdi,[rbx+112]
 lea rsi,[source]
 call strcopy
 jmp changed
editfile:
 call target
 mov [edtarget],rbx
 lea rsi,[rbx+112]
 call loadtext
 say source
 jmp appendline
finish_edit:
 mov rbx,[edtarget]
 test rbx,rbx
 jz prompt
 jmp savebuffer
openfile:
 call textfile
 lea rsi,[rbx+112]
 call loadtext
 jmp showbuf
catfile:
 call textfile
 lea rsi,[rbx+112]
 call puts
 call nl
 jmp prompt
pwd:
 say workdir
 call nl
 jmp prompt
cd:
 cmp byte [rsi],0
 jne .path
 lea rsi,[home]
.path:
 call resolve
 call dircheck
 lea rsi,[pathbuf]
 lea rdi,[workdir]
 call strcopy
 jmp prompt
mkdir:
 call resolve
 jc badname
 call newslot
 mov byte [rbx+96],1
 jmp changed
touch:
 call target
 jmp changed
remove:
 call require_file
 cmp byte [rsi],0
 jne badname
 mov rdi,rbx
 mov ecx,stride
 xor eax,eax
 rep stosb
 jmp changed
copyfile:
 xor r14d,r14d
 jmp transfer
movefile:
 mov r14d,1
 jmp transfer
install:
 mov r14d,2
transfer:
 call require_file
 mov r15,rbx
 cmp r14d,2
 jne .normal
 cmp byte [rsi],0
 je badname
 mov rdi,rsi
.check:
 cmp byte [rdi],'/'
 je badname
 cmp byte [rdi],0
 je .install
 inc rdi
 jmp .check
.install:
 lea rdx,[envpath]
 cmp byte [rdx],0
 jne .local
 lea rdx,[bin]
.local:
 call resolvebase
 jmp .dst
.normal:
 cmp byte [rsi],0
 je badname
 call resolve
.dst:
 jc badname
 cmp byte [rsi],0
 jne badname
 call newslot
 lea rsi,[r15+96]
 lea rdi,[rbx+96]
 mov ecx,65664-96
 rep movsb
 cmp r14d,1
 jne changed
 mov rdi,r15
 xor eax,eax
 mov ecx,stride
 rep stosb
 jmp changed
listfiles:
 call resolve
 call dircheck
 lea rbx,[ramdisk]
.next:
 cmp byte [rbx],0
 je .advance
 lea rdi,[pathbuf]
 mov rsi,rbx
.prefix:
 cmp byte [rdi],0
 je .end
 lodsb
 scasb
 jne .advance
 jmp .prefix
.end:
 cmp word [pathbuf],'/'
 je .leaf
 lodsb
 cmp al,'/'
 jne .advance
.leaf:
 cmp byte [rsi],0
 je .advance
 mov rdi,rsi
.scan:
 cmp byte [rdi],'/'
 je .advance
 cmp byte [rdi],0
 je .print
 inc rdi
 jmp .scan
.print:
 call puts
 cmp byte [rbx+96],1
 jne .newline
 mov al,'/'
 call putc
.newline:
 call nl
.advance:
 add rbx,stride
 lea rax,[ramend]
 cmp rbx,rax
 jb .next
 jmp prompt
echo:
 mov r12,rsi
.scan:
 lodsb
 test al,al
 jz .stdout
 cmp al,'>'
 jne .scan
 lea r13,[rsi-1]
 cmp r13,r12
 je .mode
 cmp byte [r13-1],32
 jne .mode
 dec r13
.mode:
 mov byte [r13],0
 xor r14d,r14d
 cmp byte [rsi],'>'
 jne .path
 inc rsi
 inc r14d
.path:
 call skip
 call target
 lea rdi,[rbx+112]
 test r14d,r14d
 jz .write
.seek:
 cmp byte [rdi],0
 je .write
 inc rdi
 jmp .seek
.write:
 sub r13,r12
 lea rax,[rdi+r13+1]
 sub rax,rbx
 cmp rax,112+65536
 ja full
 mov rsi,r12
 mov rcx,r13
 rep movsb
 mov word [rdi],10
 jmp changed
.stdout:
 mov rsi,r12
 call puts
 call nl
 jmp prompt
launch:
 mov rdi,rsi
.scan:
 cmp byte [rdi],'/'
 je .path
 cmp byte [rdi],32
 jbe .bin
 inc rdi
 jmp .scan
.bin:
 cmp byte [envpath],0
 je .global
 push rsi
 lea rdx,[envpath]
 call resolvebase
 pop rax
 jc execute
 mov rsi,rax
.global:
 lea rdx,[bin]
 call resolvebase
 jnc badname
 jmp execute
.path:
 call require_file
execute:
 cmp byte [locateonly],0
 je .run
 mov rsi,rbx
 call puts
 call nl
 jmp prompt
.run:
 cmp byte [rsi],0
 jne badname
 cmp word [rbx+96],0x0102
 je badname
 cmp byte [rbx+96],2
 je linux_exec
 cmp byte [rbx+96],0
 jne badname
 lea rsi,[rbx+112]
 call loadtext
 jmp go_buffer
%macro ram_data 0
disk_data
namemsg db 'Check path, type or arguments. cp/mv/install need a new name.',10,0
workdir db '/home',0
 times 90 db 0
home db '/home',0
bin db '/bin',0
helloname db '/bin/hello',0
primename db '/home/prime.c',0
primefile: incbin 'prime.c'
 db 0
edtarget dq 0
pathbuf times 96 db 0
ramdisk times 24*stride db 0
ramend:
%endmacro





