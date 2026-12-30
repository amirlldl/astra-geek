; Astra / x86-64. Build with NASM -f bin astra.asm -o ASTRA.EFI
bits 64
default rel
org 0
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
dd 0,image_end+0x50000000,4096,0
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
dd 0x50000000,image_end,0,0,0,0,0,0xc0000080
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
 lea rsi,[demo]
 call loadtext
 call initfs


 jmp startup
welcome:
 call dashboard
prompt:
 mov rsp,[stacktop]
 mov byte [locateonly],0
 mov byte [packrequest],0
 mov byte [updating],0
 mov qword [binaryslot],0
 mov qword [edtarget],0
 call draw_prompt
 mov byte [recall],1
 call readline
 mov byte [recall],0
 lea rsi,[line]
 cmp byte [rsi],0
 je prompt
 call remember
 lea rsi,[line]
 call skip
 cmp byte [rsi],0
 je prompt
 lea rbx,[commands]
.next:
 movsxd rdi,dword [rbx]
 test edi,edi
 jz unknown
 lea rax,[rel $$]
 add rdi,rax
 push rsi
 call wordmatch
 jnc .miss
 cmp byte [rsi],32
 jbe .found
.miss:
 pop rsi
 add rbx,8
 jmp .next
.found:
 pop rax
 call skip
 movsxd rax,dword [rbx+4]
 lea rdx,[rel $$]
 add rax,rdx
 jmp rax
unknown:
 jmp launch
help:
 jmp topics
 say helpmsg
 jmp prompt
cls:
 call clear
 jmp welcome
cat:
 cmp byte [rsi],0
 jne catfile
showbuf:
 say source
 call nl
 jmp prompt
sample:
 lea rsi,[demo]
 call loadtext
 jmp showbuf
example2:
 lea rsi,[squares]
 call loadtext
 jmp showbuf
quit:
 cmp byte [bare],0
 jne reset_cpu
 mov rsp,[returnstack]
 pop r15
 pop r14
 pop r13
 pop r12
 pop rdi
 pop rsi
 pop rbp
 pop rbx
 xor eax,eax
 ret
loadtext:
 lea rdi,[source]
.copy:
 lodsb
 stosb
 test al,al
 jnz .copy
 mov dword [sizecode],0
 ret
edit:
 cmp byte [rsi],0
 jne editfile
 mov byte [source],0
append:
appendline:
 mov dword [sizecode],0
 say edmsg
 lea rdi,[source]
.find:
 cmp byte [rdi],0
 je .line
 inc rdi
 jmp .find
.line:
 say edps
 call readline
 lea rsi,[line]
 cmp word [rsi],'.'
 je finish_edit
 cmp word [rsi],'-'
 je .undo
 lea rax,[source+65534]
 sub rax,rdi
 cmp rax,rcx
 jl full
 rep movsb
 mov word [rdi],10
 inc rdi
 jmp .line
.undo:
 lea rax,[source]
 cmp rdi,rax
 je .line
 dec rdi
.scan:
 cmp rdi,rax
 je .end
 cmp byte [rdi-1],10
 je .end
 dec rdi
 jmp .scan
.end:
 mov byte [rdi],0
 jmp .line
full:
 say fullmsg
 jmp prompt
clear:
 cmp byte [graphics],0
 jne fb_clear
 mov rcx,[cout]
 fw [rcx+48]
 ret
color:
 cmp byte [graphics],0
 jne fb_color
 mov edx,ecx
 mov rcx,[cout]
 fw [rcx+40]
 ret
nl:
 mov al,10
putc:
 cmp byte [graphics],0
 jne fb_put
 movzx eax,al
 mov [wide],ax
 lea rdx,[wide]
 cmp al,10
 jne .out
 lea rdx,[crlf]
.out:
 mov rcx,[cout]
 fw [rcx+8]
 ret
puts:
 push rsi
.loop:
 lodsb
 test al,al
 jz .done
 cmp al,10
 je .put
 cmp al,32
 jb .loop
.put:
 call putc
 jmp .loop
.done:
 pop rsi
 ret
number:
 test eax,eax
 jns positive
 neg eax
 push rax
 mov al,'-'
 call putc
 pop rax
positive:
 xor edx,edx
 mov ecx,10
 div ecx
 push rdx
 test eax,eax
 jz .last
 call positive
.last:
 pop rax
 add al,'0'
 jmp putc
key:
 cmp byte [bare],0
 je .fwkey
 cmp byte [usbactive],1
 je usbkey
 jmp ps2key
.fwkey:
 mov rcx,[cin]
 lea rdx,[keystroke]
 fw [rcx+8]
 test rax,rax
 jz .got
 mov rax,[boot]
 mov ecx,1
 mov rdx,[cin]
 add rdx,16
 lea r8,[index]
 fw [rax+96]
 jmp key
.got:
 cmp word [keystroke],2
 jne .notdown
 mov eax,257
 ret
.notdown:
 cmp word [keystroke],1
 jne .esc
 mov eax,256
 ret
.esc:
 cmp word [keystroke],23
 jne .ascii
 mov eax,27
 ret
.ascii:
 movzx eax,word [keystroke+2]
 ret
readline:
 mov dword [hpos],0
 push rdi
 lea rdi,[line]
.again:
 call key
 cmp byte [recall],1
 jne .normal
 cmp eax,256
 je .older
 cmp eax,257
 je .newer
 cmp eax,9
 jne .normal
 call complete_line
 jmp .again
.older:
 mov eax,[hpos]
 cmp eax,[hcount]
 jae .again
 inc eax
 jmp .pick
.newer:
 mov eax,[hpos]
 test eax,eax
 jz .again
 dec eax
.pick:
 mov [hpos],eax
 call recall_line
 jmp .again
.normal:
 cmp eax,13
 je .done
 cmp eax,8
 je .back
 cmp eax,32
 jb .again
 cmp eax,126
 ja .again
 lea rdx,[line+254]
 cmp rdi,rdx
 jae .again
 stosb
 call putc
 jmp .again
.back:
 lea rdx,[line]
 cmp rdi,rdx
 je .again
 dec rdi
 call putc
 mov al,32
 call putc
 mov al,8
 call putc
 jmp .again
.done:
 mov byte [rdi],0
 call nl
 lea rcx,[line]
 neg rcx
 add rcx,rdi
 pop rdi
 ret
skip:
 mov al,[rsi]
 test al,al
 jz .end
 cmp al,32
 ja .end
 inc rsi
 jmp skip
.end:
 ret
wordmatch:
 push rsi
.loop:
 mov al,[rdi]
 test al,al
 jz .end
 inc rdi
 cmp al,[rsi]
 jne .no
 inc rsi
 jmp .loop
.end:
 mov al,[rsi]
 cmp al,'a'
 jb .ok
 cmp al,'z'
 jbe .no
.ok:
 add rsp,8
 stc
 ret
.no:
 pop rsi
 clc
 ret

%include "cpu.inc"
%include "bridge.inc"
%include "boot.inc"
%include "xhci.inc"
%include "headers.inc"
%include "linux.inc"
%include "tools.inc"
%include "abi.inc"
%include "compat.inc"
%include "process.inc"
%include "ram.inc"
%include "packages.inc"
%include "env.inc"
%include "elf.inc"
%include "compiler.inc"
%include "io.inc"
%include "media.inc"
%include "pointer.inc"
%include "pcm.inc"
%include "video.inc"
%include "kernel.inc"
%include "shell.inc"
%include "voice.inc"
%ifdef GEEK
%include "wget.inc"
%endif
align 4096,db 0
data_start:
anchor dq 0x20000000
%include "desktop.inc"
%ifdef GEEK
wget_data
%endif
voice_data
linux_data
goporder db 1

savedsp dq 0
stacktop dq 0
handle dq 0
cin dq 0
cout dq 0
boot dq 0
watch dq 0
index dq 0
keystroke dd 0
wide dd 0
crlf dw 13,10,0
bare db 0
%ifdef GEEK
titlemsg db '  G E E K   /   ASTRA 1.02',10,0
%else
titlemsg db '  ASTRA   /   MINIMAL 1.0',10,0
%endif
intro db '  bash   |   pkg run donut   |   diag   |   help',10,10,0
ps1 db '$ ',0
usbmsg db 'astra[DAT]:',0
rammsg db 'astra[RAM]:',0
badcmd db 'Unknown command. Try help or man NAME.',10,0
edmsg db 'Line editor   . finish   - delete last line   254 chars per line',10,0
edps db '> ',0
fullmsg db 'Buffer full.',10,0
helpmsg db '  pkg install donut   pkg list   pkg run donut   git status   git log',10
 db '  Native: bash   bash test.sh   tcc -run test.c   nasm -v   lua test.lua',10
 db '  gcc --version   gcc -c -ffreestanding test.c -o x.o   tcc -run x.o   bash   exit',10
 db '  artifacts   list binary output and first bytes (RAM only)',10
 db '  pwd  cd [DIR]  ls [DIR]  mkdir DIR  touch FILE  rm FILE',10
 db '  cp SRC DST   mv SRC DST   cat [FILE]   echo TEXT > FILE  or >>',10
 db '  edit [FILE]   open FILE   save FILE   append   demo   squares',10
 db '  go [FILE]   cc [FILE]   run   ./FILE   install FILE NAME   hello',10
 db '  get URL (text buffer)   getbin FILE URL (ELF)   load FILE (ISO)',10
 db '  venv DIR   activate DIR   deactivate   which APP   rmdir DIR',10
 db '  native = experimental standalone USB mode (no network or disk)',10
 db '  Try: install prime.c primes    then: primes    or: ls /bin',10
 db '  DAT = autosave   RAM = volatile   diag = system status   exit',10,0
demo db 'int main() {',10,'  int n = 6;',10,'  int f = 1;',10
 db '  while (n > 1) { f = f * n; n = n - 1; }',10
 db '  puts("6 factorial");',10,'  print(f);',10,'  return 0;',10,'}',10,0
squares db 'int main() {',10,'  int i = 1;',10,'  while (i <= 12) {',10
 db '    print(i*i); i = i+1;',10,'  }',10,'  return 0;',10,'}',10,0
%macro command 2
%%name db %1,0
%define cmd_%2 %%name
%endmacro
%macro row 1
 dd cmd_%1,%1
%endmacro
command 'help',help
command 'cat',cat
command 'demo',sample
command 'squares',example2
command 'edit',edit
command 'append',append
command 'clear',cls
command 'exit',quit
command 'cc',compile
command 'go',go
command 'run',run
command 'load',readfile
command 'save',save
command 'open',openfile
command 'ls',listfiles
command 'get',http

command 'kernel',kernel
command 'diag',diagnose
command 'pwd',pwd
command 'cd',cd
command 'mkdir',mkdir
command 'touch',touch
command 'rm',remove
command 'mv',movefile
command 'cp',copyfile
command 'echo',echo
command 'install',install
command 'getbin',fetchbin
command 'venv',venv
command 'activate',activate
command 'deactivate',deactivate
command 'which',which
command 'rmdir',rmdir
command 'bash',bashcmd
command 'tcc',tcccmd
command 'nasm',nasmcmd
command 'lua',luacmd
command 'luac',luaccmd
command 'artifacts',artifacts
%ifdef GEEK
command 'gcc',gcccmd
command 'cc1',cc1cmd
command 'as',ascmd
%endif
command 'git',gitcmd
command 'pkg',pkgcmd
command 'native',nativecmd
command 'man',helpindex
command 'theme',settheme
command 'accent',cmdaccent
command 'style',setstyle
command 'nick',setnick
command 'profile',profilecmd
command 'history',historycmd
command 'home',homecmd
command 'fetch',fetchcmd
command 'zsh',zshcmd
command 'astra',homecmd2
command 'start',startcmd
command 'donut',quickdonut
%ifdef GEEK
command 'netcheck',netcheck
command 'wget',wget_cmd
command 'audio',qaudio
command 'video',qvideo
command 'photo',qphoto
command 'dx9',qdx9
command 'avtest',qavtest
command 'peinfo',qpeinfo
command 'doom',qdoom
command 'doomstart',qdoomstart
command 'doommenu',qdoommenu
command 'games',gamescmd
%endif
command 'discord',discordcmd
command 'mic',miccmd
command 'linux',cmdlinux
command 'elfinfo',cmdelfinfo
command 'libadd',cmdlibadd
commands:
 row cmdlinux
 row cmdelfinfo
 row cmdlibadd
 row discordcmd
 row miccmd
 row helpindex
 row settheme
 row cmdaccent
 row setstyle
 row setnick
 row profilecmd
 row historycmd
 row homecmd
 row fetchcmd
 row zshcmd
 row homecmd2
 row startcmd
 row quickdonut
%ifdef GEEK
 row netcheck
 row wget_cmd
 row qaudio
 row qvideo
 row qphoto
 row qdx9
 row qavtest
 row qpeinfo
 row qdoom
 row qdoomstart
 row qdoommenu
 row gamescmd
%endif
 row nativecmd
 row gitcmd
 row pkgcmd
%ifdef GEEK
 row ascmd
%endif
%ifdef GEEK
 row gcccmd
%endif
%ifdef GEEK
 row cc1cmd
%endif
 row artifacts
 row bashcmd
 row tcccmd
 row nasmcmd
 row luacmd
 row luaccmd
 row venv
 row activate
 row deactivate
 row which
 row rmdir
 row pwd
 row cd
 row mkdir
 row touch
 row remove
 row movefile
 row copyfile
 row echo
 row install
 row fetchbin
%rep 1
 row help
 row cat
 row sample
 row example2
 row edit
 row append
 row cls
 row quit
 row compile
 row go
 row run
 row readfile
 row save
 row openfile
 row listfiles
 row http

 row kernel
 row diagnose
%endrep
 dd 0
line times 256 db 0
source times 65537 db 0
ram_data
env_data
package_data
elf_data
compiler_data
io_data
kernel_data
cpu_data
bridge_data
startup_data
pointer_data
pcm_data
xhci_data
tools_data
abi_data
process_data
align 4096,db 0
relocs:
dd data_start,12
dw 0xa000+(anchor-data_start),0
align 8192,db 0
image_end:

