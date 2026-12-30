; Single-CPU compatibility context. rdi = 10 x u32, rsi = 256 MiB
; mapped inside the caller. Guest CS/DS/SS share this linear base.
%macro setbase 1
 mov [%1+2],ax
 ror eax,16
 mov [%1+4],al
 mov [%1+7],ah
 rol eax,16
%endmacro
compat_run:
 cmp rdx,8
 jae invalid
 shl edx,9
 mov [fpindex],rdx
 rangecheck rdi,40
 rangecheck rsi,0x10000000
 cmp dword [rdi+32],0x10000000
 jae invalid
 cmp dword [rdi+16],0x10000000
 jae invalid
 mov [ctx32],rdi
 mov eax,esi
 setbase code32
 setbase data32
 add eax,0x20000
 setbase teb32
 mov ecx,0xc0000100
 rdmsr
 mov [oldtls],eax
 mov [oldtls+4],edx
 fxsave64 [oldfp]
 cmp dword [rdi+36],0
 je .first
 lea rax,[fp32]
 add rax,[fpindex]
 fxrstor64 [rax]
 jmp .regs
.first:
 fninit
.regs:
 push 67
 mov eax,[rdi+16]
 push rax
 mov eax,[rdi+36]
 and eax,0xcd5
 or eax,2
 push rax
 push 59
 mov eax,[rdi+32]
 push rax
 mov ax,67
 mov ds,ax
 mov es,ax
 mov ax,75
 mov fs,ax
 mov eax,[rdi]
 mov ecx,[rdi+4]
 mov edx,[rdi+8]
 mov ebx,[rdi+12]
 mov ebp,[rdi+20]
 mov esi,[rdi+24]
 mov edi,[rdi+28]
 iretq
compat_return:
 ; Exception stack: vector, error, ip, cs, flags, sp, ss
 mov r8,[ctx32]
 mov [r8],eax
 mov [r8+4],ecx
 mov [r8+8],edx
 mov [r8+12],ebx
 mov [r8+20],ebp
 mov [r8+24],esi
 mov [r8+28],edi
 mov eax,[rsp+40]
 mov [r8+16],eax
 mov eax,[rsp+16]
 mov [r8+32],eax
 mov eax,[rsp+32]
 mov [r8+36],eax
 mov ax,27
 mov ds,ax
 mov es,ax
 xor eax,eax
 mov fs,ax
 mov ecx,0xc0000100
 mov eax,[oldtls]
 mov edx,[oldtls+4]
 wrmsr
 lea rax,[fp32]
 add rax,[fpindex]
 fxsave64 [rax]
 fxrstor64 [oldfp]
 mov eax,[rsp]
 lea rsp,[sysstack-112]
 jmp restore_regs
%macro compat_data 0
ctx32 dq 0
oldtls dq 0
align 16,db 0
oldfp times 512 db 0
fp32 times 4096 db 0
fpindex dq 0
%endmacro
