; Command arguments copied into the private address space.
%macro tool 2
%1:
 lea rbx,[%2]
 jmp starttool
%endmacro
%ifdef GEEK
tool ascmd,asapp
tool gcccmd,gccapp
tool cc1cmd,cc1app
%endif
tool bashcmd,bashapp
tool tcccmd,tccapp
tool luacmd,luaapp
tool luaccmd,luacapp
tool nasmcmd,nasmapp
starttool:
 cmp byte [cpuok],1
 jne neednative
 cmp byte [invm],0
 jne .active
 mov qword [guestfsbase],0
 call enter_vm
.active:
 mov byte [escstate],0
 mov [toolrec],rbx
 mov [argline],rsi
 mov rdi,USER
 xor eax,eax
 mov ecx,UMEM/8
 rep stosq
 mov rax,HEAP
 mov [nextmem],rax
 lea rdi,[fds]
 xor eax,eax
 mov ecx,32*2
 rep stosq
 mov qword [inputleft],0
 mov qword [inputpos],0
 lea rsi,[muslbin]
 lea rax,[extrec]
 cmp [toolrec],rax
 jne .normal_ld
 mov qword [nextmem],EXT_MMAP
 mov qword [extbreak],APP_END
 cmp byte [extkind],2
 jne .normal_ld
 mov rsi,[gnuld]
.normal_ld:
 mov rdi,LD
 call load_segments
 mov [entryip],rax
 mov rbx,[toolrec]
 movsxd rsi,dword [rbx]
 lea rax,[rel $$]
 add rsi,rax
 mov rdi,APP
 call load_segments
 mov [appentry],rax
%ifdef GEEK
 lea rcx,[neo_app]
 cmp [toolrec],rcx
 jne .other_tool
 mov [entryip],rax
.other_tool:
%endif
 lea rcx,[extrec]
 cmp [toolrec],rcx
 jne .builtin
 cmp byte [extkind],0
 jne .builtin
 mov [entryip],rax
.builtin:
%ifdef DOOM
 lea rcx,[doomapp]
 cmp [toolrec],rcx
 jne .dynamic
 mov [entryip],rax
.dynamic:
%endif
 call setupfiles
 mov rbx,[toolrec]
 mov rdi,UT-65536
 mov r12,rdi
 add rdi,8192
 add r12,8
 lea rsi,[rbx+8]
 mov [r12],rdi
 add r12,8
 call strcopy
 mov rsi,[argline]
 cmp byte [rsi],0
 jne .args
 lea rax,[bashapp]
 cmp rbx,rax
 jne .args
 lea rsi,[bashdefaults]
.args:
 call skip
 test al,al
 jz .end
 mov [r12],rdi
 add r12,8
 xor edx,edx
.copy:
 lodsb
 test al,al
 jz .last
 test dl,dl
 jnz .quoted
 cmp al,32
 je .sep
 cmp al,39
 je .quote
 cmp al,34
 je .quote
 jmp .put
.quoted:
 cmp al,dl
 jne .put
 xor edx,edx
 jmp .copy
.quote:
 mov dl,al
 jmp .copy
.put:
 stosb
 jmp .copy
.sep:
 xor eax,eax
 stosb
 jmp .args
.last:
 stosb
.end:
 mov rax,UT-65536
 mov rcx,r12
 sub rcx,rax
 shr ecx,3
 dec ecx
 mov [rax],rcx
 add r12,8
 lea rsi,[environment]
.env:
 mov [r12],rdi
 add r12,8
 call strcopy
 cmp byte [rsi],0
 jne .env
 add r12,8
 mov rdi,r12
 mov eax,3
 stosq
 mov rax,APP+64
 lea rdx,[extrec]
 cmp [toolrec],rdx
 cmove rax,[extphdr]
 mov r13,rax
 stosq
 mov eax,4
 stosq
 mov eax,56
 stosq
 mov eax,5
 stosq
 movzx eax,word [r13-8]
 stosq
 mov eax,6
 stosq
 mov eax,4096
 stosq
 mov eax,7
 stosq
 mov rax,LD
 lea rcx,[extrec]
 cmp [toolrec],rcx
 jne .aux_normal
 cmp byte [extkind],0
 jne .aux_normal
 xor eax,eax
.aux_normal:
%ifdef GEEK
 lea rcx,[neo_app]
 cmp [toolrec],rcx
 jne .notneo
 xor eax,eax
.notneo:
%endif
%ifdef DOOM
 lea rcx,[doomapp]
 cmp [toolrec],rcx
 jne .loader
 xor eax,eax
.loader:
%endif
 stosq
 mov eax,9
 stosq
 mov rax,[appentry]
 stosq
 mov eax,31
 stosq
 mov rax,UT-65536+8192
 stosq
 mov eax,17
 stosq
 mov eax,100
 stosq
 mov eax,25
 stosq
 mov rax,UT-16384
 stosq
 mov rdi,rax
 rdtsc
 stosq
 rdtsc
 stosq
 mov ax,27
 mov ds,ax
 mov es,ax
 push 27
 mov rax,UT-65536
 push rax
 push 2
 push 35
 push qword [entryip]
 xor edx,edx
 xor ebp,ebp
 iretq
neednative:
 say needmsg
 jmp prompt
load_segments:
 mov rdx,rsi
 mov r8,rdi
 cmp word [rsi+16],2
 jne .pie
 xor r8d,r8d
.pie:
 movzx ebp,word [rdx+56]
 mov r9,[rdx+32]
 add r9,rdx
.loop:
 cmp dword [r9],1
 jne .next
 mov rsi,[r9+8]
 add rsi,rdx
 mov rdi,[r9+16]
 add rdi,r8
 mov rcx,[r9+32]
 rep movsb
.next:
 add r9,56
 dec ebp
 jnz .loop
 mov rax,[rdx+24]
 add rax,r8
 ret
appexit:
 cmp byte [childactive],0
 jne resumeparent
%ifdef GEEK
 cmp byte [vim_active],1
 je vim_exit
 lea rax,[neo_app]
 cmp [toolrec],rax
 je appdone
%endif
 mov ebx,edi
 say statusmsg
 movzx eax,bl
 call number
 call nl
appdone:
 cmp byte [bare],1
 jne .normal
 xor eax,eax
 xor edx,edx
 mov ecx,0xc0000100
 wrmsr
 jmp prompt
.normal:
 call leave_vm
 jmp prompt
%macro asset 3
%1: dd %2,%2_end-%2
 db %3,0
 times 104-($-%1) db 0
%endmacro
%macro includeapp 2
%1: incbin %2
%1_end:
%endmacro
%macro tools_data 0
entryip dq 0
appentry dq 0
toolrec dq 0
argline dq 0
needmsg db 'Native tools unavailable. Type diag for the reason.',10,0
bashdefaults db '--noprofile --noediting --rcfile astra.rc -i',0
environment db 'HOME=/home',0,'PATH=/bin:/usr/bin',0,'TERM=dumb',0,'PS1=zsh > ',0,'HISTFILE=',0,'LANG=C',0,'PWD=/home',0,'C_INCLUDE_PATH=/usr/include',0,'LD_LIBRARY_PATH=/lib:/usr/lib',0,0
assets:
asset bashapp,bashbin,'bash'
asset tccapp,tccbin,'tcc'
asset luaapp,luabin,'lua'
asset luacapp,luacbin,'luac'
asset nasmapp,nasmbin,'nasm'
%ifdef GEEK
asset vimapp,vimbin,'vim'
asset neo_app,neobin,'neofetch'
asset gccapp,gccbin,'gcc'
asset cc1app,cc1bin,'cc1'
asset asapp,asbin,'as'
%ifdef DOOM
asset doomapp,doombin,'doom'
%endif
%endif
asset zapp,zbinapp,'zsh'
exec_end:
asset capfile,capbin,'libcap.so.2'
%ifdef GEEK
%ifdef DOOM
asset iwadfile,iwadbin,'doom.wad'
%endif
asset bfdapp,bfdbin,'libbfd-2.44.so'
asset sframeapp,sframebin,'libsframe.so.1'
asset zstdapp,zstdbin,'libzstd.so.1'
asset libisl,islbin,'libisl.so.23'
asset libmpc,mpcbin,'libmpc.so.3'
asset libmpfr,mpfrbin,'libmpfr.so.6'
asset libgmp,gmpbin,'libgmp.so.10'
asset libz,zbin,'libz.so.1'
%endif
asset zrcfile,zrcbin,'.zshrc'
asset helpfile,hmanual,'astra-man.sh'
asset shellrc,rcbin,'astra.rc'
asset libc1,muslbin,'libc.musl-x86_64.so.1'
asset libc2,muslbin,'libc.so'
asset libc3,muslbin,'ld-musl-x86_64.so.1'
asset readline_lib,rlbin,'libreadline.so.8'
asset ncurses_lib,ncbin,'libncursesw.so.6'
asset tcc_lib,tcclibbin,'libtcc.so'
asset lua_lib,lualibbin,'liblua-5.4.so.0'
asset tcc1_lib,tcc1bin,'libtcc1.a'
asset donutexample,donutsrc,'astra-donut.c'
%ifdef GEEK
asset mfile0,mbin0,'av.avi'
asset mfile1,mbin1,'test.png'
asset mfile2,mbin2,'test.bmp'
asset mfile3,mbin3,'tone.mp3'
asset mfile4,mbin4,'stb_image.h'
asset mfile5,mbin5,'minimp3.h'
asset mfile6,mbin6,'stdlib.h'
asset mfile7,mbin7,'limits.h'
asset mfile8,mbin8,'test.wav'
asset mfile9,mbin9,'test.jpg'
asset mfile10,mbin10,'test.avi'
asset mfile11,mbin11,'photo9.c'
asset mfile12,mbin12,'audio9.c'
asset mfile13,mbin13,'video9.c'
asset winfile,winbin,'win.c'
asset dxfile,dxbin,'dx.exe'
asset pefile,pebin,'pe.c'
%endif
asset cexample,cex,'test.c'
asset aexample,aex,'test.asm'
asset lexample,lex,'test.lua'
asset bexample,bex,'test.sh'
asset runmain_asset,runmainbin,'runmain.o'
asset incdir,emptydir,'include'
asset stdpre,predef,'stdc-predef.h'
asset stdio_asset,stdiobin,'stdio.h'
asset inc_math,file_math,'math.h'
asset inc_stdint,file_stdint,'stdint.h'
asset inc_string,file_string,'string.h'
asset inc_unistd,file_unistd,'unistd.h'
headers_table
assetend:
%ifdef GEEK
%ifdef DOOM
includeapp iwadbin,'doom.wad'
%endif
%ifdef DOOM
includeapp doombin,'doom.elf'
%endif
includeapp asbin,'apps/as'
includeapp bfdbin,'apps/libbfd-2.44.so'
includeapp sframebin,'apps/libsframe.so.1.0.0'
includeapp zstdbin,'apps/libzstd.so.1.6.0'
includeapp vimbin,'apps/vim-astra'
includeapp neobin,'neofetch.elf'
includeapp gccbin,'apps/gcc'
includeapp cc1bin,'apps/cc1'
includeapp islbin,'apps/libisl.so.23.3.0'
includeapp mpcbin,'apps/libmpc.so.3.3.1'
includeapp mpfrbin,'apps/libmpfr.so.6.2.1'
includeapp gmpbin,'apps/libgmp.so.10.5.0'
includeapp zbin,'apps/libz.so.1.4'
%endif
%ifdef GEEK
includeapp rcbin,'active-geek.rc'
%else
includeapp rcbin,'minimal.rc'
%endif
includeapp zrcbin,'zsh.rc'
includeapp hmanual,'astra-man.sh'
includeapp bashbin,'apps/bash'
includeapp muslbin,'apps/ld-musl-x86_64.so.1'
includeapp tccbin,'apps/tcc'
includeapp nasmbin,'apps/nasm'
includeapp luabin,'apps/lua5.4'
includeapp luacbin,'apps/luac5.4'
includeapp rlbin,'apps/libreadline.so.8.2'
includeapp ncbin,'apps/libncursesw.so.6.5'
includeapp tcclibbin,'apps/libtcc.so'
includeapp lualibbin,'apps/liblua-5.4.so.0.0.0'
includeapp tcc1bin,'apps/libtcc1.a'
donutsrc: incbin 'donut.apkg',800
donutsrc_end:
%ifdef GEEK
includeapp mbin0,'av.avi'
includeapp mbin1,'test.png'
includeapp mbin2,'test.bmp'
includeapp mbin3,'tone.mp3'
includeapp mbin4,'stb_image.h'
includeapp mbin5,'minimp3.h'
includeapp mbin6,'stdlib.h'
includeapp mbin7,'limits.h'
includeapp mbin8,'test.wav'
includeapp mbin9,'test.jpg'
includeapp mbin10,'test.avi'
includeapp mbin11,'photo9.c'
includeapp mbin12,'audio9.c'
includeapp mbin13,'video9.c'
includeapp winbin,'win.c'
includeapp dxbin,'dx.exe'
includeapp pebin,'pe.c'
%endif
includeapp cex,'test.c'
includeapp aex,'test.asm'
includeapp lex,'test.lua'
includeapp bex,'test.sh'
includeapp runmainbin,'apps/runmain.o'
emptydir:
emptydir_end:
predef: db '/* Astra freestanding headers */',10
predef_end:
includeapp stdiobin,'stdio.h'
includeapp file_math,'math.h'
includeapp file_stdint,'stdint.h'
includeapp file_string,'string.h'
includeapp file_unistd,'unistd.h'
headers_content
%endmacro
