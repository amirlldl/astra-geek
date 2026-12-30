; Preserve Boot Services. Detect USB boot keyboards without claiming
; endpoints already owned by the firmware keyboard driver.
usbscan:
 mov dword [keycount],0
 mov dword [audio_interfaces],0
 mov dword [stream_interfaces],0
 mov dword [audio_in],0
 mov ecx,2
 lea rdx,[usbio_guid]
 xor r8d,r8d
 lea r9,[usbcount]
 mov [savedsp],rsp
 and rsp,-16
 sub rsp,48
 lea rax,[usbhandles]
 mov [rsp+32],rax
 mov rax,[boot]
 call [rax+312]
 mov rsp,[savedsp]
 test rax,rax
 jnz .ret
 xor ebx,ebx
.loop:
 cmp rbx,[usbcount]
 jae .done
 mov rax,[usbhandles]
 mov rcx,[rax+rbx*8]
 inc rbx
 lea rdx,[usbio_guid]
 lea r8,[usbio]
 mov rax,[boot]
 fw [rax+152]
 test rax,rax
 jnz .loop
 mov rcx,[usbio]
 lea rdx,[interface_desc]
 fw [rcx+64]
 test rax,rax
 jnz .loop
 call voice_probe
 cmp word [interface_desc+5],0x0103
 jne .loop
 cmp byte [interface_desc+7],2
 jne .keyboard
 ; Connect only the USB boot mouse, never take over the controller.
 mov rax,[usbhandles]
 mov rcx,[rax+rbx*8-8]
 xor edx,edx
 xor r8d,r8d
 xor r9d,r9d
 mov rax,[boot]
 fw [rax+264]
 mov rax,[usbhandles]
 mov rcx,[rax+rbx*8-8]
 lea rdx,[ptr_guid]
 lea r8,[ptr_direct]
 mov rax,[boot]
 fw [rax+152]
 test rax,rax
 jnz .loop
 mov rax,[ptr_direct]
 mov [ptr_protocol],rax
 jmp .loop
.keyboard:
 cmp byte [interface_desc+7],1
 jne .loop
 inc dword [keycount]
 jmp .loop
.done:
 mov rcx,[usbhandles]
 mov rax,[boot]
 fw [rax+72]
.ret:
 ret
startup:
 mov rcx,[cin]
 test rcx,rcx
 jz .noinput
 cmp qword [rcx+8],0
 je .noinput
 cmp qword [rcx+16],0
 je .noinput
 jmp .input
.noinput:
 say noinputmsg
 jmp quit
.input:
 call usbscan
 call prepare_video
 cmp byte [graphics],0
 je .fallback
 fxsave64 [guestfp]
 call enter_vm
 call leave_vm
.fallback:
 call restore_profile
 call load_addon
 jmp welcome
kernel:
diagnose:
 cmp byte [bare],0
 je .normal
 say native_banner
 jmp prompt
.normal:
 call usbscan
 call showstatus
 jmp prompt
showstatus:
 say keymsg
 mov eax,[keycount]
 call number
 call nl
 cmp byte [mounted],1
 jne .ram
 say storemsg
 jmp .cpu
.ram:
 say volmsg
.cpu:
 cmp byte [cpuok],1
 jne .no
 say cpumsg
 ret
.no:
 cmp byte [graphics],0
 je .novideo
 lea rax,[rel $$]
 cmp rax,UT
 jb .low
 cmp qword [fb],UT
 jb .low
 mov rax,cr4
 test eax,1<<12
 jnz .la57
 test eax,1<<21
 jnz .smap
 say highmsg
 ret
.smap:
 say smapmsg
 ret
.la57:
 say la57msg
 ret
.low:
 say lowmsg
 ret
.novideo:
 say unavailable
 ret
%macro startup_data 0
usbio_guid dd 0x2b2f68d6
 dw 0x0cd2,0x44cf
 db 0x8e,0x8b,0xbb,0xa2,0x0b,0x1b,0x5b,0x75
usbhandles dq 0
usbcount dq 0
usbio dq 0
interface_desc times 16 db 0
keycount dd 0
emptyarg db 0
noinputmsg db 'Astra: UEFI keyboard input unavailable. Returning to firmware.',10,0
keymsg db '  Input: UEFI console   |   USB HID boot keyboards detected: ',0
storemsg db '  Storage: ASTRA4.DAT mounted   |   Astra files autosave',10,0
volmsg db '  Storage: RAM only   |   ASTRA4.DAT not mounted',10,0
cpumsg db '  Astra kernel: ready   |   network via UEFI TCP4 on request',10,0
bashintro db 10,'  Media: photo / audio / video [file]   Test: avtest / dx9',10
 db '  Type astra or exit for pkg, git, edit and diag. Return with bash.',10,10,0
smapmsg db '  CPU: SMAP enabled. Firmware shell only.',10,0
la57msg db '  CPU: five-level paging active. Firmware shell only.',10,0
lowmsg db '  Address conflict: image or screen overlaps user memory.',10,0
highmsg db '  Memory above 64 GiB. Firmware shell only.',10,0
%endmacro

