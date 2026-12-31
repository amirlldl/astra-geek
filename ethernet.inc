; Start a boot service driver from this image, never from a network or DAT.
; UEFI keeps successful driver images resident. Retry binding, not loading.
snp_available:
 lea rcx,[snp_guid]
 xor edx,edx
 lea r8,[snp_instance]
 mov rax,[boot]
 fw [rax+320]
 test rax,rax
 ret

ensure_ethernet:
 cmp byte [driver_started],0
 je .initial
 call snp_available
 jz .ok
.initial:
 call connect_nic
 call snp_available
 jz .ok
 cmp byte [supported_nic],0
 je .missing
 cmp byte [driver_started],0
 jne .bind
 say loading_nic
 ; iPXE opens DevicePath on the loaded image's source device.
 mov rcx,[nic_controller]
 lea rdx,[path_protocol]
 lea r8,[nic_path]
 mov rax,[boot]
 fw [rax+152]
 test rax,rax
 jnz .failed
 xor ecx,ecx
 mov rdx,[handle]
 mov r8,[nic_path]
 lea r9,[nic_start]
 mov [savedsp],rsp
 and rsp,-16
 sub rsp,48
 mov qword [rsp+32],nic_end-nic_start
 lea rax,[driver_image]
 mov [rsp+40],rax
 mov rax,[boot]
 call [rax+200]
 mov rsp,[savedsp]
 test rax,rax
 jnz .failed
 mov rcx,[driver_image]
 xor edx,edx
 xor r8d,r8d
 mov rax,[boot]
 fw [rax+208]
 test rax,rax
 jnz .failed
 mov byte [driver_started],1
.bind:
 call connect_nic
 call snp_available
 jz .ok
 say bind_failed
 jmp .missing
.failed:
 push rax
 say load_failed
 pop rax
 call number
 call nl
.missing:
 say native_nic
 mov eax,920
 call number
 call nl
 stc
 ret
.ok:
 clc
 ret

nic_info:
 cmp dword [nic_id],0
 je .none
 say pci_text
 movzx eax,word [nic_id]
 call .hex
 mov al,':'
 call putc
 movzx eax,word [nic_id+2]
 call .hex
 call nl
.none:
 ret
.hex:
 push rbx
 mov ebx,eax
 mov ecx,4
.loop:
 rol bx,4
 mov eax,ebx
 and al,15
 add al,48
 cmp al,57
 jbe .out
 add al,7
.out:
 push rcx
 call putc
 pop rcx
 loop .loop
 pop rbx
 ret

%macro ethernet_data 0
path_protocol dd 0x09576e91,0x11d26d3f,0xa000398e,0x3b7269c9
nic_controller dq 0
nic_path dq 0
binding_protocol dd 0x18a031ab,0x4d1ab443,0x090cc0a5,0x719f1e26
nic_binding dq 0
driver_image dq 0
driver_started db 0
supported_nic db 0
nic_id dd 0
pci_text db 'PCI Ethernet  ',0
loading_nic db 'No firmware SNP. Starting bundled iPXE Realtek / Intel driver...',10,0
bind_failed db 'Driver started but no Ethernet interface was published.',10,0
load_failed db 'Firmware refused EFI driver load/start. EFI code ',0
driver_up db 'Bundled iPXE driver active.',10,0
align 16,db 0
nic_start: incbin '.net-build/nic.efidrv'
nic_end:
%endmacro
