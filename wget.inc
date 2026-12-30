; COM3 in the Web launcher, read-only host HTTPS bridge.
wget_cmd:
 cmp byte [bare],0
 jne .offline
 cmp dword [rsi],'http'
 jne .usage
 cmp dword [rsi+4],'s://'
 jne .usage
 mov [wget_url],rsi
 add rsi,8
 mov rdi,rsi
.find:
 lodsb
 cmp al,32
 jbe .name
 cmp al,'/'
 jne .find
 mov rdi,rsi
 jmp .find
.name:
 dec rsi
 mov [wget_end],rsi
 test al,al
 jz .default
 call skip
 cmp word [rsi],'-O'
 jne .usage
 cmp byte [rsi+2],32
 jne .usage
 add rsi,2
 call skip
 mov rdi,rsi
.default:
 mov rsi,rdi
 xor ecx,ecx
.valid:
 mov al,[rdi+rcx]
 cmp al,32
 jbe .validend
 cmp al,'.'
 je .more
 cmp al,'-'
 je .more
 cmp al,'_'
 je .more
 cmp al,'0'
 jb .usage
 cmp al,'9'
 jbe .more
 or al,32
 cmp al,'a'
 jb .usage
 cmp al,'z'
 ja .usage
.more:
 inc ecx
 cmp ecx,63
 jbe .valid
 jmp .usage
.validend:
 test al,al
 jnz .usage
 test ecx,ecx
 jz .usage
 cmp byte [rsi],'.'
 je .usage
 call resolve
 jc .exists
 test rbx,rbx
 jz full
 mov [wget_slot],rbx
 mov eax,1
 cpuid
 test ecx,0x80000000
 jz .offline
 ; Match the VirtualBox graphics device before touching COM3.
 mov ecx,0x80000000
.pci:
 mov dx,0xcf8
 mov eax,ecx
 out dx,eax
 mov dx,0xcfc
 in eax,dx
 cmp eax,0xbeef80ee
 je .uart
 add ecx,0x800
 cmp ecx,0x80010000
 jb .pci
 jmp .offline
.uart:
 mov dx,0x3ed
 in al,dx
 cmp al,255
 je .offline
 mov dx,0x3e9
 xor al,al
 out dx,al
 mov dx,0x3eb
 mov al,128
 out dx,al
 mov dx,0x3e8
 mov al,1
 out dx,al
 inc dx
 xor al,al
 out dx,al
 mov dx,0x3eb
 mov al,3
 out dx,al
 dec dx
 mov al,7
 out dx,al
 mov dx,0x3ec
 mov al,3
 out dx,al
 say wget_wait
 mov rsi,[wget_url]
.send:
 mov bl,10
 cmp rsi,[wget_end]
 jae .sendbyte
 mov bl,[rsi]
 inc rsi
.sendbyte:
 mov ecx,200000
 mov dx,0x3ed
.wait:
 in al,dx
 test al,32
 jnz .write
 pause
 loop .wait
 jmp .offline
.write:
 mov dx,0x3e8
 mov al,bl
 out dx,al
 cmp bl,10
 jne .send
 lea rdi,[wget_header]
 mov esi,12
 mov ebx,30000
 call .receive
 cmp dword [wget_header],'AW01'
 jne .corrupt
 mov esi,[wget_header+4]
 test esi,esi
 jz .error
 cmp esi,65536
 ja .corrupt
 lea rdi,[download]
 mov ebx,12000
 call .receive
 mov ecx,[wget_header+4]
 lea rsi,[download]
 mov eax,2166136261
 xor edx,edx
 xor r8d,r8d
.hash:
 mov dl,[rsi]
 cmp dl,9
 je .char
 cmp dl,10
 je .char
 cmp dl,13
 je .char
 cmp dl,32
 jb .binary
 cmp dl,126
 jbe .char
.binary:
 mov r8d,0x0102
.char:
 xor eax,edx
 imul eax,16777619
 inc rsi
 loop .hash
 cmp eax,[wget_header+8]
 jne .corrupt
 mov rbx,[wget_slot]
 push r8
 call newslot
 pop r8
 mov [rbx+96],r8w
 mov ecx,[wget_header+4]
 mov [rbx+100],ecx
 lea rdi,[rbx+112]
 lea rsi,[download]
 rep movsb
 say wget_ok
 lea rsi,[pathbuf]
 call puts
 say wget_size
 mov eax,[wget_header+4]
 call number
 call nl
 jmp changed
.receive:
 mov dx,0x3ed
 in al,dx
 test al,14
 jnz .corrupt
 test al,1
 jnz .read
 mov ecx,1000
 mov rax,[boot]
 fw [rax+248]
 dec ebx
 jnz .receive
 jmp .offline
.read:
 mov dx,0x3e8
 in al,dx
 stosb
 dec esi
 jnz .receive
 ret
.error:
 mov eax,[wget_header+8]
 cmp eax,413
 je .large
 cmp eax,900
 jae .network
 say wget_http
 mov eax,[wget_header+8]
 call number
 call nl
 jmp prompt
.large:
 say wget_large
 jmp prompt
.network:
 say wget_net
 jmp prompt
.corrupt:
 say wget_fail
 jmp prompt
.exists:
 say wget_exists
 jmp prompt
.offline:
 say wget_host
 jmp prompt
.usage:
 say wget_use
 jmp prompt
%macro wget_data 0
wget_url dq 0
wget_end dq 0
wget_slot dq 0
wget_header times 12 db 0
wget_wait db 'Fetching HTTPS via Windows...',10,0
wget_use db 'wget https://host/path [-O name.png]  /  new short file name',10,0
wget_ok db 'Saved ',0
wget_size db '   bytes: ',0
wget_http db 'HTTP error ',0
wget_net db 'HTTPS failed. Check URL, certificate and Internet access.',10,0
wget_host db 'No reply. Start Geek with the Windows Web launcher.',10,0
wget_exists db 'File exists. Choose another name with -O.',10,0
wget_large db 'Too large for Astra storage (64 KiB maximum).',10,0
wget_fail db 'Transfer interrupted or invalid checksum. No file saved.',10,0
%endmacro
