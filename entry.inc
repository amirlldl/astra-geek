db 'MZ'
times 60-($-$$) db 0
dd 64
db 'PE',0,0
dw 0x8664,4
dd 0,0,0
dw 240,0x22
dw 0x20b,0
dd data_start-4096,relocs-data_start,0,entry,4096
dq 0x20000000
dd 4096,512
dw 0,0,0,0,2,0
dd 0,image_end+ARENASIZE,4096,0
dw 10,0x140
dq 0x100000,4096,0x100000,4096
dd 0,16
times 5 dq 0
dd relocs,12
times 10 dq 0
%macro sectionhdr 4
%%base: db %1
times 8-($-%%base) db 0
dd %3-%2,%2,%3-%2,%2,0,0,0,%4
%endmacro
sectionhdr '.text',4096,data_start,0x60000020
sectionhdr '.data',data_start,relocs,0xc0000040
sectionhdr '.reloc',relocs,image_end,0x42000040
db '.arena',0,0
dd ARENASIZE,image_end,0,0,0,0,0,0xc0000080
align 4096,db 0
; Internal ABI: preserve RBX, RSI, RDI, RBP, R12..R15 unless noted.
%macro fw 1
 mov [savedsp],rsp
 and rsp,-16
 sub rsp,48
 call %1
 mov rsp,[savedsp]
%endmacro
%macro say 1
 push rsi
 lea rsi,[%1]
 call puts
 pop rsi
%endmacro
entry:
 cld
 push rbx
 push rbp
 push rsi
 push rdi
 push r12
 push r13
 push r14
 push r15
 mov [returnstack],rsp
 lea rsp,[shellstack]
 mov [stacktop],rsp
 mov [handle],rcx
 mov rax,[rdx+88]
 mov [runtime_table],rax
 mov rax,[rdx+96]
 mov [boot],rax
 mov rcx,[rdx+48]
 mov [cin],rcx
 mov rcx,[rdx+64]
 mov [cout],rcx
 xor ecx,ecx
 xor edx,edx
 xor r8d,r8d
 xor r9d,r9d
 fw [rax+256]
 mov [watch],rax
