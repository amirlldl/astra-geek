; Native user-mode ELF64 loader. Accept only trusted binaries.
; Reserve a private staging area following the user and two parent snapshots.
%define STAGE (image_end+3*UMEM)
%define LIBSTORE (STAGE+0x4000000)
%define APP_END 0x8000000
%define EXT_MMAP 0xc000000
%define LIBMAX 8
%define LIBSIZE 0x800000

cmdlinux:
 mov byte [elfmode],0
 jmp elffile
cmdelfinfo:
 mov byte [elfmode],1
 jmp elffile
cmdlibadd:
 mov byte [elfmode],2
 cmp byte [rsi],0
 jne elffile
 lea rbx,[libfiles]
.list:
 cmp byte [rbx+16],0
 je .end
 lea rsi,[rbx+16]
 call puts
 call nl
 add rbx,112
 lea rax,[libend]
 cmp rbx,rax
 jb .list
.end:
 say libusage
 jmp prompt
elffile:
 cmp byte [cpuok],1
 jne neednative
 cmp byte [rsi],0
 je badname
 lea rdi,[extrec+8]
 xor ecx,ecx
.name:
 cmp byte [rsi+rcx],32
 jbe .parsed
 cmp ecx,94
 jae badname
 mov al,[rsi+rcx]
 mov [rdi+rcx],al
 inc ecx
 jmp .name
.parsed:
 mov byte [rdi+rcx],0
 call resolve
 mov [extargs],rsi
 jnc .usb
 cmp byte [rbx+96],2
 jne badname
 mov ecx,[rbx+100]
 cmp ecx,65536
 ja badelf
 mov [extsize],rcx
 lea rsi,[rbx+112]
 lea rdi,[STAGE]
 rep movsb
 jmp .loaded
.usb:
 cmp byte [mounted],1
 jne noelf
 cmp byte [bare],0
 jne noelf
 lea rsi,[extrec+8]
 lea rdi,[med_name]
 xor ecx,ecx
.char:
 movzx eax,byte [rsi+rcx]
 test eax,eax
 jz .read
 cmp ecx,15
 jae noelf
 cmp al,'A'
 jb .copy
 cmp al,'Z'
 ja .copy
 add al,32
.copy:
 stosw
 inc ecx
 jmp .char
.read:
 mov [med_len],cl
 lea rax,[STAGE]
 mov [med_dest],rax
 mov qword [med_cap],67108864
 call read_addon
 mov rax,[med_size]
 cmp rax,67108864
 ja noelf
 mov [extsize],rax
.loaded:
 lea rbx,[STAGE]
 mov r15,[extsize]
 cmp r15,120
 jb badelf
 cmp dword [rbx],0x464c457f
 jne badelf
 cmp word [rbx+4],0x0102
 jne badelf
 cmp byte [rbx+6],1
 jne badelf
 cmp word [rbx+18],62
 jne badelf
 cmp dword [rbx+20],1
 jne badelf
 cmp qword [rbx+32],64
 jne badelf
 cmp dword [rbx+52],0x00380040
 jne badelf
 movzx ebp,word [rbx+56]
 test ebp,ebp
 jz badelf
 cmp ebp,256
 ja badelf
 imul r14,rbp,56
 add r14,64
 cmp r14,r15
 ja badelf
 xor r13d,r13d
 mov byte [extkind],0
 mov byte [entryvalid],0
 mov qword [extphdr],0
 cmp word [rbx+16],2
 je .typeok
 cmp word [rbx+16],3
 jne badelf
 mov r13,APP
.typeok:
 mov r12,[rbx+24]
 add r12,r13
 jc badelf
 lea rsi,[rbx+64]
 xor r10d,r10d
.ph:
 mov rax,[rsi+8]
 mov rcx,[rsi+32]
 add rcx,rax
 jc badelf
 cmp rcx,r15
 ja badelf
 cmp dword [rsi],3
 je .interpreter
 cmp dword [rsi],1
 jne .next
 mov rdx,[rsi+16]
 add rdx,r13
 jc badelf
 cmp rdx,USER
 jb badelf
 mov r8,[rsi+40]
 cmp r8,[rsi+32]
 jb badelf
 add r8,rdx
 jc badelf
 cmp r8,APP_END
 ja badelf
 cmp r8,r10
 cmova r10,r8
 test rax,rax
 jnz .entry
 cmp [rsi+32],r14
 jb .entry
 lea rax,[rdx+64]
 mov [extphdr],rax
.entry:
 test byte [rsi+4],1
 jz .next
 cmp r12,rdx
 jb .next
 cmp r12,r8
 jae .next
 mov byte [entryvalid],1
 jmp .next
.interpreter:
 cmp byte [extkind],0
 jne badelf
 cmp qword [rsi+32],2
 jb badelf
 cmp byte [rbx+rcx-1],0
 jne badelf
 lea r9,[rbx+rax]
 mov byte [extkind],3
 push rsi
 mov rsi,r9
 lea rdi,[muslpath]
 call same
 jnc .other
 mov byte [extkind],1
 jmp .back
.other:
 lea rdi,[gnupath]
 call same
 jnc .back
 mov byte [extkind],2
.back:
 pop rsi
.next:
 add rsi,56
 dec ebp
 jnz .ph
 cmp qword [extphdr],0
 je badelf
 cmp byte [elfmode],2
 je register_lib
 cmp byte [entryvalid],1
 jne badelf
 cmp byte [extkind],0
 je .ready
 cmp qword [extphdr],APP+64
 jb badelf
.ready:
 say elfline
 mov eax,[extsize]
 call number
 cmp byte [extkind],0
 je .static
 cmp byte [extkind],1
 je .musl
 cmp byte [extkind],2
 jne .otherloader
 say gnulabel
 cmp qword [gnuld],0
 jne .start
 say gnuneed
 jmp prompt
.otherloader:
 say badinterp
 jmp prompt
.musl:
 say musllabel
 jmp .start
.static:
 say staticlabel
.start:
 cmp byte [elfmode],1
 je prompt
 lea rbx,[extrec]
 lea rax,[STAGE]
 lea rdx,[rel $$]
 sub rax,rdx
 mov [rbx],eax
 mov eax,[extsize]
 mov [rbx+4],eax
 mov rsi,[extargs]
 jmp starttool

register_lib:
 cmp word [rbx+16],3
 jne badelf
 cmp r15,LIBSIZE
 ja badelf
 lea rdx,[libfiles]
.find:
 cmp byte [rdx+16],0
 je .slot
 lea rdi,[rdx+16]
 call libname
 call same
 jc badname
 add rdx,112
 lea rax,[libend]
 cmp rdx,rax
 jb .find
 jmp full
.slot:
 call libname
 xor ecx,ecx
.check:
 mov al,[rsi+rcx]
 test al,al
 jz .named
 cmp al,32
 jbe badname
 cmp al,47
 je badname
 inc ecx
 cmp ecx,95
 ja badname
 jmp .check
.named:
 lea rdi,[ldname]
 call same
 jnc .copy
 cmp r10,APP+0x200000
 ja badelf
 cmp byte [entryvalid],1
 jne badelf
 cmp byte [extkind],0
 jne badelf
.copy:
 lea rdi,[rdx+16]
 call strcopy
 lea rax,[libfiles]
 mov rdi,rdx
 sub rdi,rax
 imul rdi,rdi,LIBSIZE
 mov rax,rdi
 mov r9,rdx
 xor edx,edx
 mov ecx,112
 div rcx
 lea rdi,[LIBSTORE]
 add rdi,rax
 mov [r9],rdi
 mov [r9+8],r15
 lea rsi,[STAGE]
 mov rcx,r15
 rep movsb
 lea rsi,[r9+16]
 lea rdi,[ldname]
 call same
 jnc .print
 mov rax,[r9]
 mov [gnuld],rax
.print:
 say libok
 call puts
 call nl
 jmp prompt
libname:
 mov rsi,[extargs]
 cmp byte [rsi],0
 jne .ok
 lea rsi,[extrec+8]
.ok:
 ret
noelf:
 say elfmissing
 jmp prompt
badelf:
 say elfreject
 jmp prompt

; brk for external programs uses a separate area below mmap.
ext_brk:
 cmp rdi,APP_END
 jb .current
 cmp rdi,EXT_MMAP
 ja .current
 mov [extbreak],rdi
.current:
 mov rax,[extbreak]
 ret
%macro linux_data 0
extrec times 104 db 0
elfmode db 0
entryvalid db 0
extkind db 0
extphdr dq 0
extargs dq 0
extsize dq 0
extbreak dq APP_END
gnuld dq 0
muslpath db '/lib/ld-musl-x86_64.so.1',0
gnupath db '/lib64/ld-linux-x86-64.so.2',0
ldname db 'ld-linux-x86-64.so.2',0
libusage db 'libadd FILE [SONAME]   8 slots, 8 MiB each, until reboot.',10,0
libok db 'Library ready: ',0
elfline db 'ELF64 x86-64  /  bytes ',0
staticlabel db '  /  static or static PIE',10,0
musllabel db '  /  musl',10,0
gnulabel db '  /  glibc (experimental)',10,0
gnuneed db 'Use libadd ld.so ld-linux-x86-64.so.2 and libadd libc.so.6 from the same system.',10,0
badinterp db '  /  unknown interpreter',10,0
elfmissing db 'Use an ELF in DAT or a contiguous USB root file, up to 64 MiB / 15 ASCII characters.',10,0
elfreject db 'Unsupported ELF layout. Expected little-endian Linux x86-64 EXEC or PIE.',10,0
%endmacro
