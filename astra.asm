; Astra / x86-64. Build with NASM -f bin astra.asm -o ASTRA.EFI
bits 64
default rel
org 0
%ifdef GEEK
%define ARENASIZE 0x54000000
%else
%define ARENASIZE 0x50000000
%endif
%include "entry.inc"
 lea rsi,[demo]
 call loadtext
 call initfs


 jmp startup
welcome:
%ifdef GEEK
 call clear
%else
 call dashboard
%endif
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
%include "console.inc"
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
; ResetSystem is a Runtime Service. The native shell must first restore
; the original firmware address space, even after ExitBootServices.
poweroff_cmd:
 mov ecx,2
 jmp system_reset
reboot_cmd:
 xor ecx,ecx
system_reset:
 cmp byte [rsi],0
 jne .usage
 cmp byte [bare],0
 je .invoke
 push rcx
 call leave_vm
 pop rcx
.invoke:
 cmp ecx,2
 jne .uefi
 ; Some VirtualBox EFI versions halt on ResetShutdown. Only use
 ; PIIX4 S5 with both VBox VGA and a verified virtual PM I/O BAR.
 mov eax,1
 cpuid
 test ecx,0x80000000
 jz .shutdown
 mov ecx,0x80000000
 xor r8d,r8d
 xor r9d,r9d
.scan:
 mov dx,0xcf8
 mov eax,ecx
 out dx,eax
 mov dx,0xcfc
 in eax,dx
 cmp eax,0xbeef80ee
 jne .pm
 mov r8d,1
.pm:
 cmp eax,0x71138086
 jne .next
 mov r9d,ecx
.next:
 add ecx,0x100
 cmp ecx,0x80010000
 jb .scan
 test r8d,r8d
 jz .shutdown
 test r9d,r9d
 jz .shutdown
 mov dx,0xcf8
 lea eax,[r9+0x40]
 out dx,eax
 mov dx,0xcfc
 in eax,dx
 cmp eax,0x1000
 jb .shutdown
 cmp eax,0xffc1
 ja .shutdown
 mov edx,eax
 and eax,63
 cmp eax,1
 jne .shutdown
 add edx,3
 in ax,dx
 and ax,0xc3ff
 or ax,0x3400
 out dx,ax
.shutdown:
 mov ecx,2
.uefi:
 xor edx,edx
 xor r8d,r8d
 xor r9d,r9d
 mov rax,[runtime_table]
 fw [rax+104]
 cmp byte [bare],0
 je .failed
 call enter_vm
.failed:
 say power_failed
 jmp prompt
.usage:
 say power_usage
 jmp prompt
%ifdef GEEK
%include "vim.inc"
%include "studio.inc"
%include "tree.inc"
%include "wget.inc"
%endif
align 4096,db 0
data_start:
anchor dq 0x20000000
%include "desktop.inc"
%ifdef GEEK
vim_data
studio_data
tree_data
wget_data
%endif
voice_data
linux_data
%include "platform.inc"
power_failed db 'UEFI ResetSystem returned unexpectedly.',10,0
power_usage db 'Use poweroff or reboot without arguments.',10,0
%ifdef GEEK
titlemsg db '  G E E K   /   ASTRA 1.12',10,0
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
command 'poweroff',poweroff_cmd
command 'reboot',reboot_cmd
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
command 'neofetch',neo_cmd
command 'vim',vim_cmd
command 'config',config_cmd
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
 row neo_cmd
 row vim_cmd
 row config_cmd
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
 row poweroff_cmd
 row reboot_cmd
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

