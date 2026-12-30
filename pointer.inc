; EFI_SIMPLE_POINTER_PROTOCOL, relative counts and buttons.
pointer_poll:
 cmp byte [bare],0
 jne invalid
 rangecheck rdi,16
 cmp byte [aux_init],0
 jne .aux
 mov byte [aux_init],1
 call aux_start
.aux:
 cmp byte [aux_ready],1
 je aux_poll
 call leave_vm
 mov [vm_saved_sp],rsp
 lea rsp,[fwstack]
 mov rcx,[ptr_protocol]
 test rcx,rcx
 jnz .read
 lea rcx,[ptr_guid]
 xor edx,edx
 lea r8,[ptr_protocol]
 mov rax,[boot]
 fw [rax+320]
 test rax,rax
 jnz .fail
 mov rcx,[ptr_protocol]
.read:
 cmp byte [ptr_initialized],0
 jne .event
 mov byte [ptr_initialized],1
 xor edx,edx
 fw [rcx]
.event:
 mov rcx,[ptr_protocol]
 mov rcx,[rcx+16]
 test rcx,rcx
 jz .get
 mov rax,[boot]
 fw [rax+120]
.get:
 mov rcx,[ptr_protocol]
 lea rdx,[ptr_state]
 fw [rcx+8]
 test rax,rax
 setz byte [ptr_ok]
 jmp .back
.fail:
 mov byte [ptr_ok],2
.back:
 mov rsp,[vm_saved_sp]
 call enter_vm
 movzx eax,byte [ptr_ok]
 cmp eax,2
 je invalid
 test eax,eax
 jz .done
 mov rdx,[ptr_state]
 mov [rdi],rdx
 mov rdx,[ptr_state+8]
 mov [rdi+8],rdx
.done:
 ret
; VirtualBox only. Poll the i8042 AUX channel, leaving keyboard bytes alone.
aux_wait:
 mov ecx,4096
.loop:
 in al,0x64
 test al,2
 jz .ok
 pause
 loop .loop
 stc
 ret
.ok:
 clc
 ret
aux_start:
 ; VirtualBox VGA must be present at PCI 00:02.0.
 mov dx,0xcf8
 mov eax,0x80001000
 out dx,eax
 mov dx,0xcfc
 in eax,dx
 cmp eax,0xbeef80ee
 jne .done
 call aux_wait
 jc .done
 mov al,0xa8
 out 0x64,al
 call aux_wait
 jc .done
 mov al,0xd4
 out 0x64,al
 call aux_wait
 jc .done
 mov al,0xf4
 out 0x60,al
 mov ecx,65536
.ack:
 in al,0x64
 and al,0x21
 cmp al,0x21
 je .get
 pause
 loop .ack
 ret
.get:
 in al,0x60
 cmp al,0xfa
 sete byte [aux_ready]
.done:
 ret
aux_poll:
 mov ecx,3
.next:
 in al,0x64
 and al,0x21
 cmp al,0x21
 jne .idle
 in al,0x60
 movzx edx,byte [aux_n]
 test edx,edx
 jnz .store
 test al,8
 jz .idle
.store:
 lea r8,[aux_packet]
 mov [r8+rdx],al
 inc byte [aux_n]
 cmp dl,2
 je .event
 loop .next
.idle:
 xor eax,eax
 ret
.event:
 mov byte [aux_n],0
 movzx eax,byte [r8]
 movzx ecx,byte [r8+1]
 movzx edx,byte [r8+2]
 test al,16
 jz .posx
 sub ecx,256
.posx:
 test al,32
 jz .posy
 sub edx,256
.posy:
 neg edx
 mov [rdi],ecx
 mov [rdi+4],edx
 mov qword [rdi+8],0
 test al,1
 setnz byte [rdi+12]
 test al,2
 setnz byte [rdi+13]
 mov eax,1
 ret

%macro pointer_data 0
aux_ready db 0
aux_init db 0
aux_n db 0
aux_packet times 3 db 0
align 8,db 0
ptr_guid dd 0x31878c87
 dw 0x0b75,0x11d5
 db 0x9a,0x4f,0,0x90,0x27,0x3f,0xc1,0x4d
ptr_direct dq 0
ptr_initialized db 0
ptr_protocol dq 0
ptr_state times 16 db 0
ptr_ok db 0
%endmacro
