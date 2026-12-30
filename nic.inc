; Connect firmware drivers only on PCI network controllers.
connect_nic:
 push rbx
 push r12
 mov ecx,2
 lea rdx,[pci_guid]
 xor r8d,r8d
 lea r9,[devcount]
 mov [savedsp],rsp
 and rsp,-16
 sub rsp,48
 lea rax,[devices]
 mov [rsp+32],rax
 mov rax,[boot]
 call [rax+312]
 mov rsp,[savedsp]
 test rax,rax
 jnz .end
 xor ebx,ebx
.loop:
 cmp rbx,[devcount]
 jae .done
 mov rax,[devices]
 mov r12,[rax+rbx*8]
 inc rbx
 mov rcx,r12
 lea rdx,[pci_guid]
 lea r8,[pci]
 mov rax,[boot]
 fw [rax+152]
 test rax,rax
 jnz .loop
 mov rcx,[pci]
 xor edx,edx
 mov r8d,11
 mov r9d,1
 mov [savedsp],rsp
 and rsp,-16
 sub rsp,48
 lea rax,[devclass]
 mov [rsp+32],rax
 call [rcx+48]
 mov rsp,[savedsp]
 test rax,rax
 jnz .loop
 cmp byte [devclass],2
 jne .loop
 mov rcx,r12
 xor edx,edx
 xor r8d,r8d
 mov r9d,1
 mov rax,[boot]
 fw [rax+264]
 jmp .loop
.done:
 mov rcx,[devices]
 mov rax,[boot]
 fw [rax+72]
.end:
 pop r12
 pop rbx
 ret
%macro nic_data 0
pci_guid dd 0x4cf5b200
 dw 0x68b8,0x4ca5
 db 0x9e,0xec,0xb2,0x3e,0x3f,0x50,0x02,0x9a
devcount dq 0
devices dq 0
pci dq 0
devclass db 0
%endmacro
