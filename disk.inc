; Restricted exFAT container. Only 512-byte volumes, 128 KiB clusters,
; contiguous ASTRA4.DAT in first root cluster. Refuse all other layouts.
%define BANK 2097152
%define RECORDS (24*stride)
mount:
 mov byte [mounted],0
 mov ecx,2
 lea rdx,[blockguid]
 xor r8d,r8d
 lea r9,[diskcount]
 mov [savedsp],rsp
 and rsp,-16
 sub rsp,48
 lea rax,[disks]
 mov [rsp+32],rax
 mov rax,[boot]
 call [rax+312]
 mov rsp,[savedsp]
 test rax,rax
 jnz .ret
 xor ebp,ebp
.next:
 cmp rbp,[diskcount]
 jae .done
 mov rax,[disks]
 mov rcx,[rax+rbp*8]
 inc rbp
 lea rdx,[blockguid]
 lea r8,[blockio]
 mov rax,[boot]
 fw [rax+152]
 test rax,rax
 jnz .next
 mov rax,[blockio]
 mov rax,[rax+8]
 cmp byte [rax+5],1
 jne .next
 cmp byte [rax+6],1
 jne .next
 cmp byte [rax+7],0
 jne .next
 cmp dword [rax+12],512
 jne .next
 cmp dword [rax+16],4096
 ja .next
 mov edx,[rax]
 mov [mediaid],edx
 mov rax,[rax+24]
 mov [lastblock],rax
 call locate_store
 jc .next
 mov [baseblock],r8
 xor r12d,r12d
 mov qword [generation],0
 mov byte [validbank],0
.scan:
 call readbank
 jc .next
 call unpack
 jc .skip
 mov byte [validbank],1
 mov rax,[payload]
 cmp rax,[generation]
 jbe .skip
 mov [generation],rax
 mov [currentbank],r12d
 lea rsi,[payload+16]
 lea rdi,[ramdisk]
 mov ecx,RECORDS
 rep movsb
.skip:
 inc r12d
 cmp r12d,2
 jb .scan
 cmp byte [validbank],0
 je .next
 cmp qword [generation],0
 je .empty
 call validate_records
 jc .invalid
.empty:
 mov byte [mounted],1
 jmp .done
.invalid:
 lea rdi,[ramdisk]
 mov ecx,RECORDS
 xor eax,eax
 rep stosb
.done:
 mov rcx,[disks]
 mov rax,[boot]
 fw [rax+72]
.ret:
 cmp byte [mounted],0
 jne .ok
 lea rdi,[ramdisk]
 mov ecx,RECORDS
 xor eax,eax
 rep stosb
.ok:
 ret
validate_records:
 lea rbx,[ramdisk]
.loop:
 cmp byte [rbx+65664+47],0
 jne .bad
 cmp byte [rbx+65664+143],0
 jne .bad
 cmp byte [rbx+65664+239],0
 jne .bad
 cmp byte [rbx+65664+280],0
 jne .bad
 cmp byte [rbx+65664+770],0
 jne .bad
 cmp byte [rbx+95],0
 jne .bad
 cmp byte [rbx+96],2
 ja .bad
 cmp dword [rbx+100],65536
 ja .bad
 cmp byte [rbx+112+65536],0
 jne .bad
 add rbx,stride
 lea rax,[ramend]
 cmp rbx,rax
 jb .loop
 clc
 ret
.bad:
 stc
 ret
locate_store:
 xor r8d,r8d
 mov r9d,512
 call diskread
 jc .bad
 mov rax,'EXFAT   '
 cmp [sectorbuf+3],rax
 jne .bad
 cmp word [sectorbuf+108],0x0809
 jne .bad
 cmp byte [sectorbuf+110],1
 jne .bad
 test word [sectorbuf+106],7
 jnz .bad
 cmp word [sectorbuf+510],0xaa55
 jne .bad
 mov eax,[sectorbuf+88]
 mov [heap],eax
 mov eax,[sectorbuf+92]
 mov [clusters],eax
 mov eax,[sectorbuf+96]
 sub eax,2
 cmp eax,[clusters]
 jae .bad
 mov r8d,eax
 shl r8,8
 mov eax,[heap]
 add r8,rax
 mov [med_root],r8
 mov r9d,131072
 call diskread
 jc .bad
 lea rbx,[sectorbuf]
.loop:
 cmp byte [rbx],0
 je .bad
 cmp word [rbx],0x0285
 jne .next
 test byte [rbx+4],0x11
 jnz .next
 cmp word [rbx+32],0x03c0
 jne .next
 cmp byte [rbx+35],10
 jne .next
 cmp byte [rbx+64],0xc1
 jne .next
 lea rsi,[rbx+66]
 lea rdi,[store_name]
 mov ecx,10
 repe cmpsw
 jne .next
 cmp qword [rbx+40],BANK*2
 jne .bad
 cmp qword [rbx+56],BANK*2
 jne .bad
 mov r8d,[rbx+52]
 sub r8d,2
 mov eax,[clusters]
 cmp eax,32
 jb .bad
 sub eax,32
 cmp r8d,eax
 ja .bad
 shl r8,8
 mov eax,[heap]
 add r8,rax
 lea rax,[r8+8191]
 cmp rax,[lastblock]
 ja .bad
 clc
 ret
.next:
 add rbx,32
 lea rax,[sectorbuf+131072-96]
 cmp rbx,rax
 jbe .loop
.bad:
 stc
 ret
diskread:
 mov r10d,24
diskio:
 mov rcx,[blockio]
 mov edx,[mediaid]
 mov [savedsp],rsp
 and rsp,-16
 sub rsp,48
 lea rax,[sectorbuf]
 mov [rsp+32],rax
 call [rcx+r10]
 mov rsp,[savedsp]
 test rax,rax
 jnz .bad
 clc
 ret
.bad:
 stc
 ret
bankaddr:
 mov r8d,r12d
 shl r8,12
 add r8,[baseblock]
 mov r9d,BANK
 ret
readbank:
 call bankaddr
 call diskread
 jc .bad
 lea rsi,[sectorbuf]
 mov edx,r12d
 shl edx,12
 mov ecx,4096
 mov rax,'ASTRA04!'
.loop:
 cmp [rsi],rax
 jne .bad
 cmp dword [rsi+8],0x15a871d3
 jne .bad
 cmp [rsi+12],edx
 jne .bad
 inc edx
 add rsi,512
 loop .loop
 clc
 ret
.bad:
 stc
 ret
checksum:
 mov eax,2166136261
 lea rsi,[payload]
 mov ecx,RECORDS+16
.loop:
 xor al,[rsi]
 imul eax,16777619
 inc rsi
 loop .loop
 ret
unpack:
 lea rsi,[sectorbuf]
 lea rdi,[payload]
 mov edx,4096
.next:
 add rsi,16
 mov ecx,496
 rep movsb
 dec edx
 jnz .next
 cmp qword [payload],0
 jne .check
 cmp qword [payload+8],0
 jne .bad
 clc
 ret
.check:
 mov ebx,[payload+8]
 mov dword [payload+8],0
 call checksum
 cmp eax,ebx
 jne .bad
 clc
 ret
.bad:
 stc
 ret
%ifndef CORE
commit:
 cmp byte [mounted],1
 jne .ram
 cmp byte [bare],0
 jne .ram
 call locate_store
 jc .fail
 cmp r8,[baseblock]
 jne .fail
 mov r12d,[currentbank]
 xor r12d,1
 call readbank
 jc .fail
 mov rax,[generation]
 inc rax
 mov [payload],rax
 mov qword [payload+8],0
 lea rsi,[ramdisk]
 lea rdi,[payload+16]
 mov ecx,RECORDS
 rep movsb
 call checksum
 mov [payload+8],eax
 lea rsi,[payload]
 lea rdi,[sectorbuf]
 mov edx,4096
.pack:
 add rdi,16
 mov ecx,496
 rep movsb
 dec edx
 jnz .pack
 call bankaddr
 mov r10d,32
 call diskio
 jc .fail
 mov rcx,[blockio]
 fw [rcx+40]
 test rax,rax
 jnz .fail
 call readbank
 jc .fail
 call unpack
 jc .fail
 mov rax,[generation]
 inc rax
 cmp rax,[payload]
 jne .fail
 mov [generation],rax
 mov [currentbank],r12d
 ret
.fail:
 mov byte [mounted],0
 say diskerr
.ram:
 ret
%endif
%macro disk_data 0
blockguid dd 0x964e5b21
 dw 0x6459,0x11d2
 db 0x8e,0x39,0,0xa0,0xc9,0x69,0x72,0x3b
store_name dw 'A','S','T','R','A','4','.','D','A','T'
mounted db 0
validbank db 0
diskerr db 'Storage check failed. Changes in RAM only.',10,0
disks dq 0
diskcount dq 0
blockio dq 0
lastblock dq 0
baseblock dq 0
mediaid dd 0
clusters dd 0
heap dd 0
currentbank dd 0
generation dq 0
align 4096,db 0
%ifndef CORE
sectorbuf times BANK db 0
payload times 4096*496 db 0
%endif
%endmacro


