; x86-64 ring 3 and supervisor address spaces.
%define USER 0x200000
%define UMEM 0x18000000
%define UT (USER+UMEM)
%define LD USER
%define APP 0x400000
%define HEAP 0x3000000
%define LIMIT (UT-0x400000)
cpu_init:
 ; Only install the new tables on a compatible machine.
 lea rax,[rel $]
 cmp rax,UT
 jb .skip
 cmp qword [fb],UT
 jb .skip
 mov rax,cr4
 test eax,(1<<12)|(1<<21)
 jnz .skip
 lea rax,[image_end+3*UMEM+0x8000000]
 shr rax,36
 jnz .skip
 mov rax,[fb]
 mov edx,[fbbytes]
 add rax,rdx
 shr rax,36
 jnz .skip
 lea rax,[pdpt]
 or rax,7
 mov [pml4],rax
 lea rdi,[pdpt]
 lea rax,[pds]
 or rax,3
 mov ecx,64
.pd:
 stosq
 add rax,4096
 loop .pd
 or byte [pdpt],4
 lea rdi,[pds]
 mov eax,0x83
 mov ecx,64*512
.identity:
 stosq
 add rax,0x200000
 loop .identity
 lea rdi,[pds+8]
 lea rax,[upt]
 or rax,7
 mov ecx,UMEM/0x200000
.pt:
 stosq
 add rax,4096
 loop .pt
 lea rdi,[upt]
 lea rax,[image_end]
 or rax,7
 mov ecx,UMEM/4096
.page:
 stosq
 add rax,4096
 loop .page
 lea rax,[pml4]
 mov cr3,rax
 lea rax,[tss]
 mov [tssdesc+2],ax
 shr rax,16
 mov [tssdesc+4],al
 mov [tssdesc+7],ah
 shr rax,16
 mov [tssdesc+8],eax
 lea rax,[trapstack]
 mov [tss+4],rax
 mov word [tss+102],104
 lea rax,[gdt]
 mov [gdtr+2],rax
 lgdt [gdtr]
 push 8
 lea rax,[.reload]
 push rax
 retfq
.reload:
 mov ax,16
 mov ds,ax
 mov es,ax
 mov ss,ax
 mov ax,40
 ltr ax
 lea rdi,[idt]
 mov [idtr+2],rdi
 lea rbx,[traps]
 mov ecx,32
.gate:
 mov rax,rbx
 mov [rdi],ax
 mov word [rdi+2],8
 mov word [rdi+4],0x8e00
 shr rax,16
 mov [rdi+6],ax
 shr rax,16
 mov [rdi+8],eax
 add rdi,16
 add rbx,16
 loop .gate
 lidt [idtr]
 mov ecx,0xc0000080
 rdmsr
 or eax,1
 wrmsr
 mov ecx,0xc0000081
 xor eax,eax
 mov edx,0x00100008
 wrmsr
 inc ecx
 lea rax,[sys_entry]
 mov rdx,rax
 shr rdx,32
 wrmsr
 mov ecx,0xc0000084
 mov eax,0x47700
 xor edx,edx
 wrmsr
 mov byte [cpuok],1
.skip:
 ret
align 16,db 0x90
traps:
%assign vec 0
%rep 32
 align 16,db 0x90
%if vec!=8 && vec!=10 && vec!=11 && vec!=12 && vec!=13 && vec!=14 && vec!=17 && vec!=21 && vec!=29 && vec!=30
 push 0
%endif
 push vec
 jmp near fault
%assign vec vec+1
%endrep
fault:
 cli
 cld
 cmp word [rsp+24],59
 je compat_return
 pop rbx
 pop rdx
 pop rbp
 mov r12,cr2
 mov rsp,[stacktop]
 say traptext
 mov eax,ebx
 call number
 say iptext
 mov eax,ebp
 call number
 say addrtext
 mov eax,r12d
 call number
 call nl
 mov edi,128
 jmp appexit
sys_entry:
 mov [user_sp],rsp
 lea rsp,[sysstack]
 push r11
 push rcx
 push rdi
 push rsi
 push rdx
 push r10
 push r8
 push r9
 push rbx
 push rbp
 push r12
 push r13
 push r14
 push r15
 cld
 call dispatch
restore_regs:
 pop r15
 pop r14
 pop r13
 pop r12
 pop rbp
 pop rbx
 pop r9
 pop r8
 pop r10
 pop rdx
 pop rsi
 pop rdi
 pop rcx
 pop r11
 ; IRET restores user privilege without carrying privileged flags.
 and r11d,0x8d5
 or r11d,2
 push 27
 push qword [user_sp]
 push r11
 push 35
 push rcx
 iretq
%macro cpu_data 0
cpuok db 0
user_sp dq 0
traptext db 'Astra: exception ',0
iptext db ' at offset ',0
addrtext db ' address ',0
gdtr dw 79
 dq 0
gdt dq 0,0x00af9a000000ffff,0x00cf92000000ffff,0x00cff2000000ffff,0x00affa000000ffff
tssdesc dq 0x0000890000000067,0
code32 dq 0x00c0fa000000ffff
data32 dq 0x00c0f2000000ffff
teb32 dq 0x00c0f2000000ffdf
compat_data
tss times 104 db 0
idtr dw 511
 dq 0
idt times 512 db 0
align 16,db 0
times 16384 db 0
trapstack:
times 32768 db 0
sysstack:
align 4096,db 0
pml4 times 512 dq 0
pdpt times 512 dq 0
pds times 512*64 dq 0
upd times 512 dq 0
upt times 512*(UMEM/0x200000) dq 0
%endmacro
