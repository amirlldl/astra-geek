; Astra <-> local VirtualBox COM2. Only a fixed status request is sent.
; No sound samples, tokens, clipboard, screen pixels or commands on this channel.
voice_probe:
 cmp byte [interface_desc+5],1
 jne .done
 inc dword [audio_interfaces]
 cmp byte [interface_desc+6],2
 jne .done
 inc dword [stream_interfaces]
 ; Only inspect the active alternate setting. Do not start isochronous I/O.
 xor esi,esi
.next:
 movzx eax,byte [interface_desc+4]
 cmp esi,eax
 jae .done
 mov rcx,[usbio]
 mov edx,esi
 lea r8,[ep_desc]
 fw [rcx+72]
 inc esi
 test rax,rax
 jnz .next
 test byte [ep_desc+2],128
 jz .next
 mov al,[ep_desc+3]
 and al,0x33
 cmp al,1
 jne .next
 inc dword [audio_in]
 jmp .next
.done:
 ret

miccmd:
 cmp byte [bare],0
 jne offline
 call usbscan
 say mic1
 mov eax,[audio_interfaces]
 call number
 say mic2
 mov eax,[stream_interfaces]
 call number
 say mic3
 mov eax,[audio_in]
 call number
 say mic4
 call host_status
 jmp prompt
discordcmd:
 call accent
 say discord_title
 call normalcolor
 call host_status
 say share_guide
 jmp prompt

host_status:
 cmp byte [bare],0
 jne .absent
 ; Require a virtual machine with VirtualBox graphics, not a physical UART.
 mov eax,1
 cpuid
 test ecx,0x80000000
 jz .absent
 mov ecx,0x80000000
.scan:
 mov dx,0xcf8
 mov eax,ecx
 out dx,eax
 mov dx,0xcfc
 in eax,dx
 cmp eax,0xbeef80ee
 je .uart
 add ecx,0x800
 cmp ecx,0x80010000
 jb .scan
 jmp .absent
.uart:
 mov dx,0x2fd
 in al,dx
 cmp al,255
 je .absent
 mov dx,0x2f9
 xor al,al
 out dx,al
 mov dx,0x2fb
 mov al,0x80
 out dx,al
 mov dx,0x2f8
 mov al,1
 out dx,al
 inc dx
 xor al,al
 out dx,al
 mov dx,0x2fb
 mov al,3
 out dx,al
 dec dx
 mov al,7
 out dx,al
 mov dx,0x2fc
 mov al,3
 out dx,al
 lea rsi,[handshake]
.send:
 lodsb
 test al,al
 jz .listen
 mov bl,al
 mov ecx,200000
 mov dx,0x2fd
.wait:
 in al,dx
 test al,32
 jnz .write
 pause
 loop .wait
 jmp .absent
.write:
 mov dx,0x2f8
 mov al,bl
 out dx,al
 jmp .send
.listen:
 lea rdi,[host_reply]
 say waiting_host
 mov ebx,3000
 mov esi,250
.next:
 mov dx,0x2fd
 in al,dx
 test al,1
 jnz .read
 mov ecx,1000
 mov rax,[boot]
 fw [rax+248]
 dec ebx
 jnz .next
 jmp .absent
.read:
 mov dx,0x2f8
 in al,dx
 cmp al,10
 je .end
 cmp al,32
 jb .next
 cmp al,126
 ja .absent
 stosb
 dec esi
 jnz .next
 jmp .absent
.end:
 mov byte [rdi],0
 cmp dword [host_reply],'AST1'
 jne .absent
 say host_reply+4
 jmp nl
.absent:
 say no_host_bridge
 ret
%macro voice_data 0
audio_interfaces dd 0
stream_interfaces dd 0
audio_in dd 0
ep_desc times 16 db 0
waiting_host db 'Querying host via COM2...',10,0
host_reply times 256 db 0
handshake db 10,'ASTRA-VOICE-1',10,0
mic1 db 'UEFI USB audio interfaces: ',0
mic2 db '   streaming: ',0
mic3 db '   active IN: ',0
mic4 db 10,'Descriptor scan only. An idle USB microphone may report no active endpoints.',10,0
discord_title db 10,'   DISCORD   /   Windows companion',10,10,0
no_host_bridge db 'No local bridge. Use host/Start-Astra.ps1 in Windows with VirtualBox.',10,0
share_guide db 10,'   1   In Discord select your microphone in Voice & Video.',10
 db '   2   Join a voice channel. Choose Share Your Screen > Applications.',10
 db '   3   Select only the AstraShow VirtualBox window, then Go Live.',10
 db '   No call or screen share starts automatically. Host handles voice.',10,10,0
%endmacro
