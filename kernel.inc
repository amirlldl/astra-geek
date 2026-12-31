; Use GOP framebuffer for output with UEFI input still online.
prepare_video:
 lea rcx,[gopguid]
 xor edx,edx
 lea r8,[gop]
 mov rax,[boot]
 fw [rax+320]
 test rax,rax
 jnz .fail
 mov rax,[gop]
 mov rax,[rax+24]
 mov rdx,[rax+24]
 test rdx,rdx
 jz .fail
 mov [fb],rdx
 mov rdx,[rax+8]
 cmp dword [rdx+12],1
 ja .fail
 mov al,[rdx+12]
 mov [goporder],al
 mov ecx,[rdx+32]
 cmp ecx,16384
 ja .fail
 cmp ecx,[rdx+4]
 jb .fail
 shl ecx,2
 mov [pitch],ecx
 mov ebx,[rdx+4]
 shr ebx,3
 cmp ebx,40
 jb .fail
 mov [cols],ebx
 shl ebx,3
 mov [pixel_w],ebx
 mov ebx,[rdx+8]
 and ebx,-16
 cmp ebx,320
 jb .fail
 imul rcx,rbx
 cmp rcx,[rax+32]
 ja .fail
 mov [fbbytes],ecx
 mov [pixel_h],ebx
 mov [scrollbytes],ecx
 shr ebx,4
 mov [rows],ebx
 mov byte [graphics],1
.fail:
 ret
reset_cpu:
 mov al,0xfe
 out 0x64,al
 lidt [nullidt]
 int 3
fb_color:
 mov eax,[normal_ink]
 cmp cl,10
 jne .other
 mov eax,[accent_ink]
.other:
 cmp cl,11
 jne .set
 mov eax,[title_ink]
.set:
 mov [ink],eax
 ret
fb_clear:
 push rdi
 mov rdi,[fb]
 mov ecx,[fbbytes]
 shr ecx,2
 mov eax,[paper]
 rep stosd
 mov qword [cxpos],0
 pop rdi
 ret
fb_put:
 push rsi
 push rdi
 push rbx
 cmp al,10
 je .lf
 cmp al,8
 je .bs
 sub al,32
 cmp al,94
 ja .done
 movzx eax,al
%ifdef GEEK
 call render_glyph
%else
 lea rsi,[font]
 lea rsi,[rsi+rax*8]
 mov eax,[cypos]
 shl eax,4
 imul eax,[pitch]
 mov edi,[cxpos]
 shl edi,5
 add rdi,rax
 add rdi,[fb]
 mov r8d,[pitch]
 mov ebx,8
.row:
 lodsb
 mov ecx,8
.col:
 mov edx,[paper]
 shl al,1
 cmovc edx,[ink]
 mov [rdi+r8],edx
 mov [rdi],edx
 add rdi,4
 loop .col
 lea rdi,[rdi+r8*2-32]
 dec ebx
 jnz .row
%endif
 inc dword [cxpos]
 mov eax,[cols]
 cmp [cxpos],eax
 jb .done
.lf:
 mov dword [cxpos],0
 inc dword [cypos]
 mov eax,[rows]
 cmp [cypos],eax
 jb .done
 dec dword [cypos]
 mov edi,[pitch]
 imul edi,[cell_h]
 mov ecx,[scrollbytes]
 sub ecx,edi
 mov edx,edi
 mov rdi,[fb]
 lea rsi,[rdi+rdx]
 shr ecx,2
 rep movsd
 mov ecx,edx
 shr ecx,2
 mov eax,[paper]
 rep stosd
 jmp .done
.bs:
 cmp dword [cxpos],0
 je .done
 dec dword [cxpos]
.done:
 pop rbx
 pop rdi
 pop rsi
 ret
ps2key:
 pause
 in al,0x64
 test al,1
 jz ps2key
 mov ah,al
 in al,0x60
 test ah,32
 jnz ps2key
 mov dl,al
 and dl,127
 cmp dl,42
 je .shift
 cmp dl,54
 je .shift
 cmp al,57
 ja ps2key
 lea rdx,[keys]
 cmp byte [shifted],0
 je .normal
 lea rdx,[shiftkeys]
.normal:
 movzx eax,al
 movzx eax,byte [rdx+rax]
 test al,al
 jz ps2key
 ret
.shift:
 not al
 and al,128
 mov [shifted],al
 jmp ps2key
%macro glyph 7
 db %1*4,%2*4,%3*4,%4*4,%5*4,%6*4,%7*4,0
%endmacro
%macro kernel_data 0
unavailable db 'No compatible linear framebuffer or memory map.',10,0
gopguid dd 0x9042a9de
 dw 0x23dc,0x4a38
 db 0x96,0xfb,0x7a,0xde,0xd0,0x80,0x51,0x6a
gop dq 0
maplen dq 0
mapkey dq 0
descsize dq 0
version dd 0
fb dq 0
fbbytes dd 0
pitch dd 0
pixel_w dd 0
pixel_h dd 0
scrollbytes dd 0
cell_w dd 8
cell_h dd 16
cols dd 0
rows dd 0
cxpos dd 0
cypos dd 0
ink dd 0xd7e3ed
nullidt times 10 db 0
shifted db 0
keys db 0,27,'1234567890-=',8,0,'qwertyuiop[]',13,0,"asdfghjkl;'",96,0,92,'zxcvbnm,./',0,0,0,32
shiftkeys db 0,27,'!@#$%^&*()_+',8,0,'QWERTYUIOP{}',13,0,'ASDFGHJKL:',34,126,0,124,'ZXCVBNM<>?',0,0,0,32
font:
 glyph 0,0,0,0,0,0,0
 glyph 4,4,4,4,4,0,4
 glyph 10,10,10,0,0,0,0
 glyph 10,10,31,10,31,10,10
 glyph 4,15,20,14,5,30,4
 glyph 17,18,2,4,8,9,17
 glyph 12,18,20,8,21,18,13
 glyph 4,4,8,0,0,0,0
 glyph 2,4,8,8,8,4,2
 glyph 8,4,2,2,2,4,8
 glyph 0,4,21,14,21,4,0
 glyph 0,4,4,31,4,4,0
 glyph 0,0,0,0,0,4,8
 glyph 0,0,0,31,0,0,0
 glyph 0,0,0,0,0,0,4
 glyph 1,2,2,4,8,8,16
 glyph 14,17,19,21,25,17,14
 glyph 4,12,4,4,4,4,14
 glyph 14,17,1,2,4,8,31
 glyph 30,1,1,14,1,1,30
 glyph 2,6,10,18,31,2,2
 glyph 31,16,16,30,1,1,30
 glyph 14,16,16,30,17,17,14
 glyph 31,1,2,4,8,8,8
 glyph 14,17,17,14,17,17,14
 glyph 14,17,17,15,1,1,14
 glyph 0,0,4,0,4,0,0
 glyph 0,0,4,0,4,4,8
 glyph 0,2,4,8,4,2,0
 glyph 0,0,31,0,31,0,0
 glyph 0,8,4,2,4,8,0
 glyph 14,17,1,2,4,0,4
 glyph 14,17,23,21,23,16,14
 glyph 14,17,17,31,17,17,17
 glyph 30,17,17,30,17,17,30
 glyph 15,16,16,16,16,16,15
 glyph 30,17,17,17,17,17,30
 glyph 31,16,16,30,16,16,31
 glyph 31,16,16,30,16,16,16
 glyph 15,16,16,23,17,17,15
 glyph 17,17,17,31,17,17,17
 glyph 14,4,4,4,4,4,14
 glyph 7,2,2,2,2,18,12
 glyph 17,18,20,24,20,18,17
 glyph 16,16,16,16,16,16,31
 glyph 17,27,21,21,17,17,17
 glyph 17,25,25,21,19,19,17
 glyph 14,17,17,17,17,17,14
 glyph 30,17,17,30,16,16,16
 glyph 14,17,17,17,21,18,13
 glyph 30,17,17,30,20,18,17
 glyph 15,16,16,14,1,1,30
 glyph 31,4,4,4,4,4,4
 glyph 17,17,17,17,17,17,14
 glyph 17,17,17,17,17,10,4
 glyph 17,17,17,21,21,21,10
 glyph 17,17,10,4,10,17,17
 glyph 17,17,10,4,4,4,4
 glyph 31,1,2,4,8,16,31
 glyph 14,8,8,8,8,8,14
 glyph 16,8,8,4,2,2,1
 glyph 14,2,2,2,2,2,14
 glyph 4,10,17,0,0,0,0
 glyph 0,0,0,0,0,0,31
 glyph 8,4,2,0,0,0,0
 glyph 0,0,14,1,15,17,15
 glyph 16,16,30,17,17,17,30
 glyph 0,0,15,16,16,16,15
 glyph 1,1,15,17,17,17,15
 glyph 0,0,14,17,31,16,14
 glyph 6,8,8,30,8,8,8
 glyph 0,0,15,17,15,1,14
 glyph 16,16,30,17,17,17,17
 glyph 4,0,12,4,4,4,14
 glyph 2,0,6,2,2,18,12
 glyph 16,16,18,20,24,20,18
 glyph 12,4,4,4,4,4,14
 glyph 0,0,26,21,21,21,17
 glyph 0,0,30,17,17,17,17
 glyph 0,0,14,17,17,17,14
 glyph 0,0,30,17,30,16,16
 glyph 0,0,15,17,15,1,1
 glyph 0,0,22,25,16,16,16
 glyph 0,0,15,16,14,1,30
 glyph 8,8,30,8,8,8,6
 glyph 0,0,17,17,17,19,13
 glyph 0,0,17,17,17,10,4
 glyph 0,0,17,17,21,21,10
 glyph 0,0,17,10,4,10,17
 glyph 0,0,17,17,15,1,14
 glyph 0,0,31,2,4,8,31
 glyph 2,4,4,8,4,4,2
 glyph 4,4,4,4,4,4,4
 glyph 8,4,4,2,4,4,8
 glyph 0,0,9,21,18,0,0
align 16,db 0
mapbuf times 131072 db 0
times 32768 db 0
native_stack_end:
%endmacro
