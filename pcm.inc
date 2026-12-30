; 607: play 1..8192 stereo signed 16-bit frames, 48 kHz.
; Restrict PCI I/O and DMA to VirtualBox graphics + Intel ICH AC97.
pcm_play:
 cmp byte [bare],0
 jne invalid
 test esi,esi
 jz invalid
 cmp rsi,8192
 ja invalid
 lea rcx,[rsi*4]
 rangecheck rdi,rcx
 lea rax,[pcm_end]
 shr rax,32
 jnz invalid
 mov r8,rdi
 mov r9d,esi
 xor r10d,r10d
 xor r11d,r11d
 mov ecx,0x80000000
.scan:
 mov dx,0xcf8
 mov eax,ecx
 out dx,eax
 mov dx,0xcfc
 in eax,dx
 cmp eax,0xbeef80ee
 jne .sound
 inc r10d
.sound:
 cmp eax,0x24158086
 cmove r11d,ecx
 add ecx,0x800
 cmp ecx,0x80010000
 jb .scan
 test r10d,r10d
 jz invalid
 test r11d,r11d
 jz invalid
 mov eax,0x10
 call pcm_pci
 test al,1
 jz invalid
 and eax,0xfffc
 cmp eax,0x1000
 jb invalid
 mov ebx,eax
 mov eax,0x14
 call pcm_pci
 test al,1
 jz invalid
 and eax,0xfffc
 cmp eax,0x1000
 jb invalid
 mov edi,eax
 mov eax,4
 call pcm_pci
 mov [pcm_cmd],ax
 or ax,5
 out dx,ax
 lea edx,[rdi+0x2c]
 mov eax,2
 out dx,eax
 mov edx,ebx
 xor eax,eax
 out dx,ax
 add dx,2
 mov ax,0x0808
 out dx,ax
 lea edx,[rbx+0x18]
 mov ax,0x0808
 out dx,ax
 lea edx,[rdi+0x1b]
 mov al,2
 out dx,al
 mov ecx,100000
.wait:
 in al,dx
 test al,2
 jz .copy
 pause
 loop .wait
 jmp .timeout
.copy:
 mov ebx,edi
 mov rsi,r8
 lea rdi,[pcm_samples]
 mov ecx,r9d
 rep movsd
 mov edi,ebx
 lea rax,[pcm_samples]
 mov [pcm_bdl],eax
 lea eax,[r9*2]
 mov [pcm_bdl+4],eax
 mfence
 lea edx,[rdi+0x10]
 lea rax,[pcm_bdl]
 out dx,eax
 add dx,5
 xor eax,eax
 out dx,al
 add dx,6
 mov al,1
 out dx,al
 lea edx,[rdi+0x16]
 mov ecx,16000000
.poll:
 in ax,dx
 test al,4
 jnz .ok
 pause
 loop .poll
.timeout:
 mov r9,-5
.ok:
 lea edx,[rdi+0x1b]
 xor eax,eax
 out dx,al
 mov al,2
 out dx,al
 mov eax,4
 call pcm_pci
 mov ax,[pcm_cmd]
 out dx,ax
 mov rax,r9
 ret
pcm_pci:
 add eax,r11d
 mov dx,0xcf8
 out dx,eax
 mov dx,0xcfc
 in eax,dx
 ret
%macro pcm_data 0
pcm_cmd dw 0
align 16,db 0
pcm_bdl times 32 dq 0
pcm_samples times 8192 dd 0
pcm_end:
%endmacro
