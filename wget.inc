; Query SNP availability before initiating DHCP. No disk or IP changes.
netcheck:
 cmp byte [bare],0
 jne offline
 call connect_nic
 lea rcx,[snp_guid]
 xor edx,edx
 lea r8,[snp_instance]
 mov rax,[boot]
 fw [rax+320]
 test rax,rax
 jnz .missing
 say net_present
 jmp prompt
.missing:
 say native_nic
 mov eax,920
 call number
 call nl
 jmp prompt

; Use local UEFI networking, retaining the explicit VirtualBox COM3 option.
git_list_files:
 mov eax,2
 jmp git_native
git_list_head:
 mov eax,3
 jmp git_native
git_checkout:
 mov eax,1
 cmp byte [updating],0
 jne git_native
 cmp byte [rsi],'-'
 jne git_native
 ; A branch without a path requests the whole tree.
 mov rdi,rsi
 xor edx,edx
.token:
 inc edx
.scan:
 cmp byte [rdi],0
 je .end
 cmp byte [rdi],32
 je .spaces
 inc rdi
 jmp .scan
.spaces:
 inc rdi
 cmp byte [rdi],32
 je .spaces
 cmp byte [rdi],0
 jne .token
.end:
 cmp edx,3
 je git_fetch
git_native:
 cmp byte [bare],0
 jne offline
 cmp byte [rsi],0
 je packhelp
 mov [native_mode],eax
 lea rdi,[git_args]
 cmp byte [updating],0
 je .repo
 mov rdx,[updateptr]
 cmp dword [rdx+META+640],'BR11'
 jne .repo
 cmp byte [rdx+META+723],0
 jne packerror
 mov dword [rdi],'-b '
 add rdi,3
 push rsi
 lea rsi,[rdx+META+644]
 call strcopy
 mov byte [rdi-1],32
 pop rsi
.repo:
 call strcopy
 dec rdi
 cmp byte [updating],0
 je .ready
 mov byte [rdi],32
 inc rdi
 mov rsi,[updateptr]
 add rsi,META+144
 call strcopy
 dec rdi
.ready:
 lea rax,[git_args]
 mov [wget_url],rax
 mov [wget_end],rdi
 say git_wait
 jmp wget_cmd.direct
wget_cmd:
 mov dword [native_mode],0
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
 mov byte [web_direct],0
 mov eax,1
 cpuid
 test ecx,0x80000000
 jz .direct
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
 jmp .direct
.uart:
 mov dx,0x3ed
 in al,dx
 cmp al,255
 je .direct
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
.classify:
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
 cmp byte [web_direct],1
 je .store
 cmp eax,[wget_header+8]
 jne .corrupt
.store:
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
.direct:
 say native_wait
 mov byte [web_direct],1
 call connect_nic
 mov rsi,[wget_url]
 mov rcx,[wget_end]
 sub rcx,rsi
 cmp rcx,255
 ja .usage
 lea rdi,[native_url]
 rep movsb
 mov byte [rdi],0
 lea rax,[download]
 cmp dword [native_mode],5
 jne .destination
 lea rax,[SNAP]
 mov dword [rax],0
.destination:
 mov [native_dest],rax
 mov byte [retry_left],1
.retry:
 mov dword [native_status],922
 mov qword [native_count],0
 xor ecx,ecx
 mov rdx,[handle]
 xor r8d,r8d
 lea r9,[native_bin]
 mov [savedsp],rsp
 and rsp,-16
 sub rsp,48
 mov qword [rsp+32],native_end-native_bin
 lea rax,[native_handle]
 mov [rsp+40],rax
 mov rax,[boot]
 call [rax+200]
 mov rsp,[savedsp]
 test rax,rax
 jnz .loadfail
 mov rcx,[native_handle]
 lea rdx,[loadedguid]
 lea r8,[loaded]
 mov rax,[boot]
 fw [rax+152]
 test rax,rax
 jnz .unload
 mov rax,[loaded]
 lea rdx,[native_job]
 mov dword [rax+48],288
 mov [rax+56],rdx
 mov rcx,[native_handle]
 xor edx,edx
 xor r8d,r8d
 mov rax,[boot]
 fw [rax+208]
 cmp dword [native_status],3
 je snapshot_ready
 cmp dword [native_status],914
 jne .result
 cmp byte [retry_left],0
 je .result
 dec byte [retry_left]
 say retry_msg
 mov ecx,1200000
 mov rax,[boot]
 fw [rax+248]
 jmp .retry
.result:
 cmp dword [native_status],2
 je .report
 cmp dword [native_status],1
 jne .native_error
 cmp dword [native_mode],0
 je .normal
 lea rsi,[download]
 lea rdi,[download+48]
 mov [expected],rdi
 mov ecx,[native_count]
 jmp receivepack
.report:
 mov ecx,[native_count]
 cmp ecx,65535
 ja packerror
 lea rsi,[download]
 mov byte [rsi+rcx],0
 call puts
 jmp prompt
.normal:
 mov ecx,[native_count]
 test ecx,ecx
 jz .corrupt
 cmp ecx,65536
 ja .large
 mov [wget_header+4],ecx
 lea rsi,[download]
 jmp .classify
.unload:
 mov rcx,[native_handle]
 mov rax,[boot]
 fw [rax+224]
.loadfail:
 say native_load
 jmp prompt
.native_error:
 mov eax,[native_status]
 cmp eax,930
 jae .git_error
 cmp eax,413
 jne .other_status
 cmp dword [native_mode],0
 jne .git_large
.other_status:
 mov [wget_header+8],eax
 cmp eax,900
 jb .error
 cmp eax,914
 je .dhcp
 cmp eax,915
 je .dns
 cmp eax,917
 je .tls
 cmp eax,920
 jae .nic
 say native_failed
 mov eax,[native_status]
 call number
 call nl
 jmp prompt
.git_large:
 say git_too_big
 jmp prompt
.git_error:
 say git_failure
 mov eax,[native_status]
 call number
 call nl
 jmp prompt
.dhcp:
 say native_dhcp
 jmp prompt
.dns:
 say native_dns
 jmp prompt
.tls:
 say native_tls
 mov eax,[native_detail]
 call number
 call nl
 jmp prompt
.nic:
 say native_nic
 mov eax,[native_status]
 call number
 call nl
 jmp prompt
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
snp_guid dd 0xa19832b9,0x11d3ac25,0x90002d9a,0x4dc13f27
snp_instance dq 0
net_present db 'UEFI SNP detected. Use wget to test DHCP, DNS and TLS.',10,0
native_wait db 'HTTPS via UEFI Ethernet / DHCP / DNS / TLS...',10,0
native_load db 'Cannot load embedded network module. Check firmware policy.',10,0
native_nic db 'Check Ethernet and enable UEFI Network Stack / IPv4. Code ',0
native_dhcp db 'DHCP timeout. Check Ethernet cable and router.',10,0
native_dns db 'DNS lookup failed. Check hostname and router.',10,0
native_tls db 'TLS verification or handshake failed. Check clock. TLS code ',0
native_failed db 'Network failure. See README. Code ',0
web_direct db 0
align 8,db 0
native_handle dq 0
native_job dd 0x3254454e
native_status dd 0
native_count dd 0
native_detail dd 0
native_dest dq 0
native_url times 256 db 0
native_mode dd 0,0
git_args times 352 db 0
git_wait db 'GitHub / smart HTTP / HTTPS',10,0
git_too_big db 'Git transfer exceeds 64 MiB. Try wget for a single raw file.',10,0
git_failure db 'Git: 930 usage / 931 unknown ref / 932 invalid or oversized pack. Code ',0
native_bin: incbin '.net-build/web.efi'
native_end:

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
