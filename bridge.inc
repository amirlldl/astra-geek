; A UEFI application owns the outer console, network and storage.
; Switch into Astra's own mappings and IDT for ring 3. Do not call firmware
; until the original processor environment has been restored.
%macro save_msr 2
 mov ecx,%1
 rdmsr
 mov [%2],eax
 mov [%2+4],edx
%endmacro
%macro load_msr 2
 mov ecx,%1
 mov eax,[%2]
 mov edx,[%2+4]
 wrmsr
%endmacro
enter_vm:
 push rbx
 push rbp
 push rdi
 push rsi
 pushfq
 pop qword [fwflags]
 cli
 cld
 fxsave64 [fwfp]
 sgdt [fwgdt]
 sidt [fwidt]
 cmp byte [tr_saved],1
 je .have_tr
 str [fwtr]
 mov byte [tr_saved],1
.have_tr:
 mov [fwcs],cs
 mov [fwds],ds
 mov [fwss],ss
 mov [fwes],es
 mov [fwfs],fs
 mov [fwgs],gs
 mov rax,cr3
 mov [fwcr3],rax
 save_msr 0xc0000100,fwfsbase
 save_msr 0xc0000101,fwgsbase
 save_msr 0xc0000080,fwefer
 save_msr 0xc0000081,fwstar
 save_msr 0xc0000082,fwlstar
 save_msr 0xc0000084,fwmask
 mov byte [tssdesc+5],0x89
 call cpu_init
 cmp byte [cpuok],0
 je .skip
 mov byte [invm],1
 load_msr 0xc0000100,guestfsbase
 fxrstor64 [guestfp]
 jmp .done
.skip:
 push qword [fwflags]
 popfq
.done:
 pop rsi
 pop rdi
 pop rbp
 pop rbx
 ret
leave_vm:
 cmp byte [invm],0
 je .ret
 push rbx
 push rbp
 push rdi
 push rsi
 cli
 cld
 fxsave64 [guestfp]
 save_msr 0xc0000100,guestfsbase
 load_msr 0xc0000084,fwmask
 load_msr 0xc0000082,fwlstar
 load_msr 0xc0000081,fwstar
 load_msr 0xc0000080,fwefer
 mov rax,[fwcr3]
 mov cr3,rax
 ; Reload a busy firmware TSS from a temporary copy of its descriptor.
 movzx ebx,word [fwtr]
 test ebx,ebx
 jz .restored
 mov rsi,[fwgdt+2]
 add rsi,rbx
 lea rdi,[gdtcopy]
 mov [tempgdt+2],rdi
 add rdi,rbx
 movsq
 movsq
 and byte [rdi-11],0xfd
 lgdt [tempgdt]
 ltr bx
.restored:
 lgdt [fwgdt]
 movzx eax,word [fwcs]
 push rax
 lea rax,[.cs]
 push rax
 retfq
.cs:
 mov ds,[fwds]
 mov es,[fwes]
 mov ss,[fwss]
 mov fs,[fwfs]
 mov gs,[fwgs]
 load_msr 0xc0000100,fwfsbase
 load_msr 0xc0000101,fwgsbase
 lidt [fwidt]
 fxrstor64 [fwfp]
 mov byte [invm],0
 push qword [fwflags]
 popfq
 pop rsi
 pop rdi
 pop rbp
 pop rbx
.ret:
 ret
; Firmware uses an independent stack, never a caller-controlled user stack.
guest_input:
 cmp byte [bare],1
 je readline
 call leave_vm
 mov [vm_saved_sp],rsp
 lea rsp,[fwstack]
 call readline
 mov rsp,[vm_saved_sp]
 push rcx
 call enter_vm
 pop rcx
 ret
guest_pause:
 cmp byte [bare],1
 je rawpause
 ; rbx = nominal duration in nanoseconds.
 call leave_vm
 mov [vm_saved_sp],rsp
 lea rsp,[fwstack]
 mov rax,rbx
 xor edx,edx
 mov ecx,1000
 div rcx
 mov rbx,rax
.wait:
 mov ecx,10000
 cmp rbx,rcx
 cmovb rcx,rbx
 sub rbx,rcx
 mov rax,[boot]
 fw [rax+248]
 mov rcx,[cin]
 lea rdx,[keystroke]
 fw [rcx+8]
 test rax,rax
 jnz .next
 cmp word [keystroke],23
 je .break
 cmp word [keystroke+2],27
 je .break
.next:
 test rbx,rbx
 jnz .wait
 xor ebx,ebx
 jmp .resume
.break:
 mov ebx,1
.resume:
 mov rsp,[vm_saved_sp]
 call enter_vm
 mov eax,ebx
 ret
%macro bridge_data 0
invm db 0
graphics db 0
fwflags dq 0
fwcr3 dq 0
fwcs dw 0
fwss dw 0
fwds dw 0
fwes dw 0
fwfs dw 0
fwgs dw 0
tr_saved db 0
fwtr dw 0
fwgdt times 10 db 0
fwidt times 10 db 0
tempgdt dw 65535
 dq 0
fwfsbase dq 0
fwgsbase dq 0
fwefer dq 0
fwstar dq 0
fwlstar dq 0
fwmask dq 0
guestfsbase dq 0
vm_saved_sp dq 0
returnstack dq 0
align 16,db 0
fwfp times 512 db 0
guestfp times 512 db 0
gdtcopy times 65552 db 0
times 262144 db 0
fwstack:
times 262144 db 0
shellstack:
%endmacro





