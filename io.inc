; Read-only boot volume, HTTP/1.0 via EFI_TCP4.
%include "nic.inc"
offline:
 say offmsg
 jmp prompt
ioerror:
 say iomsg
 jmp prompt
readfile:
 cmp byte [bare],0
 jne offline
 lea rdi,[pathname]
.copy:
 lodsb
 movzx eax,al
 stosw
 test al,al
 jnz .copy
 mov rcx,[handle]
 lea rdx,[loadedguid]
 lea r8,[loaded]
 mov rax,[boot]
 fw [rax+152]
 test rax,rax
 jnz ioerror
 mov rcx,[loaded]
 mov rcx,[rcx+24]
 lea rdx,[fsguid]
 lea r8,[volume]
 mov rax,[boot]
 fw [rax+152]
 test rax,rax
 jnz ioerror
 mov rcx,[volume]
 lea rdx,[rootdir]
 fw [rcx+8]
 test rax,rax
 jnz ioerror
 mov rcx,[rootdir]
 lea rdx,[fileptr]
 lea r8,[pathname]
 mov r9d,1
 mov [savedsp],rsp
 and rsp,-16
 sub rsp,48
 mov qword [rsp+32],0
 call [rcx+8]
 mov rsp,[savedsp]
 mov rbx,rax
 mov rcx,[rootdir]
 fw [rcx+16]
 test rbx,rbx
 jnz ioerror
 mov rcx,[fileptr]
 mov qword [amount],65537
 lea rdx,[amount]
 lea r8,[download]
 fw [rcx+32]
 mov rbx,rax
 mov rcx,[fileptr]
 fw [rcx+16]
 test rbx,rbx
 jnz ioerror
received:
 lea rsi,[download]
 mov rcx,[amount]
accept_text:
 cmp byte [packrequest],0
 jne receivepack
 cmp qword [binaryslot],0
 jne receivebin
 test rcx,rcx
 jz ioerror
 cmp rcx,65536
 ja ioerror
 mov rdi,rsi
.check:
 lodsb
 cmp al,13
 je .skip
 cmp al,9
 je .skip
 cmp al,10
 je .skip
 cmp al,32
 jb ioerror
 cmp al,126
 ja ioerror
.skip:
 loop .check
 mov byte [rsi],0
 mov rsi,rdi
 call loadtext
 say loadedmsg
 jmp prompt
parse_ip:
 lea rdi,[remoteip]
 mov ecx,4
.octet:
 call decimal
 cmp eax,255
 ja usage
 stosb
 dec ecx
 jz .done
 lodsb
 cmp al,'.'
 jne usage
 jmp .octet
.done:
 ret
decimal:
 xor eax,eax
 movzx edx,byte [rsi]
 sub edx,48
 cmp edx,9
 ja usage
.loop:
 imul eax,10
 add eax,edx
 cmp eax,65535
 ja usage
 inc rsi
 movzx edx,byte [rsi]
 sub edx,48
 cmp edx,9
 jbe .loop
 ret
usage:
 say usagemsg
 jmp prompt
nodriver:
 say nodrivermsg
 jmp prompt
http:
 cmp byte [bare],0
 jne offline
 mov rax,'http://0'
 shl rax,8
 mov rdx,[rsi]
 shl rdx,8
 cmp rax,rdx
 jne usage
 add rsi,7
 mov r12,rsi
 call parse_ip
 mov word [port],80
 cmp byte [rsi],':'
 jne .path
 inc rsi
 call decimal
 test eax,eax
 jz usage
 mov [port],ax
.path:
 cmp byte [rsi],'/'
 jne usage
 mov r13,rsi
 lea rdi,[request]
 mov eax,'GET '
 stosd
.pathcopy:
 lodsb
 test al,al
 jz .header
 cmp al,32
 je usage
 stosb
 jmp .pathcopy
.header:
 lea rsi,[httpheader]
 mov ecx,headersize
 rep movsb
 mov rsi,r12
 mov rcx,r13
 sub rcx,r12
 rep movsb
 mov eax,0x0a0d0a0d
 stosd
 lea rax,[request]
 sub rdi,rax
 mov [txlen],edi
 cmp qword [binding],0
 jne .connected
 call connect_nic
.connected:
 mov byte [config+2],1
 mov qword [config+3],0
 inc word [localport]
 mov ax,[localport]
 mov [config+12],ax
 mov qword [token+16],0
 lea rcx,[bindingguid]
 xor edx,edx
 lea r8,[binding]
 mov rax,[boot]
 fw [rax+320]
 test rax,rax
 jnz nodriver
 mov rcx,[binding]
 mov qword [child],0
 lea rdx,[child]
 fw [rcx]
 test rax,rax
 jnz ioerror
 mov rcx,[child]
 lea rdx,[tcpguid]
 lea r8,[tcp]
 mov rax,[boot]
 fw [rax+152]
 test rax,rax
 jnz .destroy
 say dhcpmsg
 mov ebx,150
.config:
 mov rcx,[tcp]
 lea rdx,[config]
 fw [rcx+8]
 test rax,rax
 jz .event
 cmp eax,17
 jne .destroy
 mov ecx,100000
 mov rax,[boot]
 fw [rax+248]
 dec ebx
 jnz .config
 jmp .destroy
.event:
 mov ecx,0x200
 mov edx,8
 lea r8,[notify_done]
 xor r9d,r9d
 mov [savedsp],rsp
 and rsp,-16
 sub rsp,48
 lea rax,[token]
 mov [rsp+32],rax
 mov rax,[boot]
 call [rax+80]
 mov rsp,[savedsp]
 test rax,rax
 jnz .destroy
 mov r14d,15000
 mov ebx,24
 call tcp_wait
 test rax,rax
 jnz .error
 mov edx,[txlen]
 lea rax,[request]
 call packet_setup
 mov byte [packet],1
 mov ebx,40
 call tcp_wait
 test rax,rax
 jnz .error
 xor r12d,r12d
.read:
 lea rax,[download]
 add rax,r12
 mov edx,81920
 sub edx,r12d
 jbe .error
 call packet_setup
 mov ebx,48
 call tcp_wait
 cmp eax,104
 je .parse
 test rax,rax
 jnz .error
 mov eax,[packet+4]
 test eax,eax
 jz .parse
 add r12,rax
 jmp .read
.parse:
 cmp r12,16
 jb .error
 cmp dword [download],'HTTP'
 jne .error
 cmp dword [download+8],' 200'
 jne .error
 lea rsi,[download]
.find:
 cmp r12,4
 jb .error
 cmp dword [rsi],0x0a0d0a0d
 je .body
 inc rsi
 dec r12
 jmp .find
.body:
 add rsi,4
 sub r12,4
 push rsi
 mov qword [token+16],0
 mov ebx,56
 mov r14d,1500
 call tcp_wait
 pop rsi
 jmp .cleanup
.error:
 mov eax,ebx
 call number
 say tcpfail
 xor r12d,r12d
.cleanup:
 mov rcx,[tcp]
 xor edx,edx
 fw [rcx+8]
 mov rcx,[token]
 mov rax,[boot]
 fw [rax+112]
 call destroy_child
 mov rcx,r12
 jmp accept_text
.destroy:
 call destroy_child
 jmp ioerror
destroy_child:
 mov rcx,[binding]
 mov rdx,[child]
 fw [rcx+8]
 ret
packet_setup:
 mov qword [packet],0
 mov [packet+4],edx
 mov dword [packet+8],1
 mov [packet+16],edx
 mov [packet+24],rax
 lea rax,[packet]
 mov [token+16],rax
 ret
notify_done:
 mov byte [complete],1
 ret
tcp_wait:
 mov byte [complete],0
 mov rcx,[tcp]
 lea rdx,[token]
 fw [rcx+rbx]
 test rax,rax
 jnz .done
.wait:
 cmp byte [complete],0
 jne .result
 mov rcx,[tcp]
 fw [rcx+72]
 mov ecx,1000
 mov rax,[boot]
 fw [rax+248]
 dec r14d
 jnz .wait
 mov rcx,[tcp]
 xor edx,edx
 fw [rcx+64]
 mov eax,1
 ret
.result:
 mov rax,[token+8]
.done:
 ret
%macro io_data 0
nic_data
offmsg db 'Only available before kernel switch.',10,0
iomsg db 'Read or network error. Need ASCII text (1..65536 bytes).',10,0
loadedmsg db 'Loaded into main.c. Inspect with cat before go.',10,0
usagemsg db 'get http://IPv4[:port]/file.c',10,0
nodrivermsg db 'Required UEFI network driver not found.',10,0
dhcpmsg db 'Waiting for IPv4 and server...',10,0
loadedguid dd 0x5b1b31a1
 dw 0x9562,0x11d2
 db 0x8e,0x3f,0,0xa0,0xc9,0x69,0x72,0x3b
fsguid dd 0x964e5b22
 dw 0x6459,0x11d2
 db 0x8e,0x39,0,0xa0,0xc9,0x69,0x72,0x3b
bindingguid dd 0x00720665
 dw 0x67eb,0x4a99
 db 0xba,0xf7,0xd3,0xc3,0x3a,0x1c,0x7c,0xc9
tcpguid dd 0x65530bc7
 dw 0xa359,0x410f
 db 0xb0,0x10,0x5a,0xad,0xc7,0xec,0x2b,0x62
httpheader db ' HTTP/1.0',13,10,'Connection: close',13,10,'Host: '
headersize equ $-httpheader
align 8,db 0
loaded dq 0
volume dq 0
rootdir dq 0
fileptr dq 0
amount dq 0

binding dq 0
child dq 0
tcp dq 0
token times 3 dq 0
packet times 4 dq 0
config db 0,64,1
 times 11 db 0
remoteip dd 0
port dw 80
 db 1,0,0,0
 dq 0
localport dw 51000
tcpfail db ' TCP operation failed',10,0
txlen dd 0
complete db 0
request times 512 db 0
pathname times 256 dw 0
download times 81921 db 0
%endmacro









