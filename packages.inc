; Git snapshot transport and local source package database.
%include "terminal.inc"
%define META 65664
%macro opt 2
 lea rdi,[%1]
 call wordmatch
 jnc %%no
 cmp byte [rsi],32
 ja packhelp
 call skip
 jmp %2
%%no:
%endmacro
pkgcmd:
 opt kwlist,packlist
 opt kwinstall,packfetch
 opt kwremove,packremove
 opt kwrun,packrun
 opt kwinfo,packlog
 opt kwupdate,packpull
 jmp packhelp
gitcmd:
%ifdef GEEK
 opt kwbranches,git_branches
 opt kwfetch,git_fetch
 opt kwlsram,git_ls
 opt kwshowram,git_show
 opt kwsaveram,git_save
 opt kwfiles,git_list_files
 opt kwhead,git_list_head
%endif
 opt kwclone,packfetch
 opt kwlog,packlog
 opt kwstatus,packlist
 opt kwpull,packpull
 opt kwserver,packserver
packhelp:
 say packusage
 jmp prompt
packerror:
 say packbad
 jmp prompt
packserver:
%ifdef GEEK
 lea rdi,[kwoff]
 call same
 jnc .normal
 mov byte [server],0
 say gitdefault
 jmp prompt
.normal:
%endif
 cmp byte [rsi],0
 je .show
 lea rdi,[server]
 xor ecx,ecx
.check:
 mov al,[rsi+rcx]
 test al,al
 jz .copy
 cmp al,'.'
 je .ok
 cmp al,'0'
 jb packhelp
 cmp al,':'
 ja packhelp
.ok:
 inc ecx
 cmp ecx,30
 jb .check
 jmp packhelp
.copy:
 call strcopy
.show:
%ifdef GEEK
 cmp byte [server],0
 jne .mirror
 say gitdefault
 jmp prompt
.mirror:
%endif
 say server
 call nl
 jmp prompt
same:
 push rsi
 push rdi
.loop:
 lodsb
 scasb
 jne .no
 test al,al
 jnz .loop
 pop rdi
 pop rsi
 stc
 ret
.no:
 pop rdi
 pop rsi
 clc
 ret
packagehash:
 mov eax,2166136261
.next:
 cmp byte [rsi],0
 je .done
 xor al,[rsi]
 imul eax,16777619
 inc rsi
 jmp .next
.done:
 ret
packlist:
 say packcatalog
 lea rbx,[ramdisk]
.next:
 mov rax,'ASTRAP04'
 cmp [rbx+META],rax
 jne .advance
 lea rsi,[rbx+META+16]
 call puts
 say sepmsg
 mov rsi,rbx
 call puts
 lea rsi,[rbx+112]
 call packagehash
 cmp eax,[rbx+META+772]
 jne .changed
 say cleanmsg
 jmp .advance
.changed:
 say dirtymsg
.advance:
 add rbx,stride
 lea rax,[ramend]
 cmp rbx,rax
 jb .next
 jmp prompt
findpack:
 lea rdi,[donutalias]
 call same
 jnc .start
 lea rsi,[donutname]
.start:
 lea rbx,[ramdisk]
.next:
 mov rax,'ASTRAP04'
 cmp [rbx+META],rax
 jne .advance
 cmp byte [rsi],0
 je .found
 lea rdi,[rbx+META+16]
 call same
 jc .found
.advance:
 add rbx,stride
 lea rax,[ramend]
 cmp rbx,rax
 jb .next
 say notinstalled
 jmp prompt
.found:
 ret
packlog:
 call findpack
 lea rsi,[rbx+META+48]
 call puts
 say sepmsg
 lea rsi,[rbx+META+144]
 call puts
 call nl
 lea rsi,[rbx+META+240]
 call puts
 call nl
 lea rsi,[rbx+META+281]
 call puts
 call nl
 jmp prompt
packremove:
 cmp byte [rsi],0
 je packhelp
 call findpack
 call cleancheck
%ifndef GEEK
 lea rsi,[rbx+META+48]
 lea rdi,[zrepo]
 call same
 jnc .plain
 mov byte [zready],0
.plain:
%endif
 mov rdi,rbx
 xor eax,eax
 mov ecx,stride
 rep stosb
 say removedmsg
 jmp changed
cleancheck:
 lea rsi,[rbx+112]
 call packagehash
 cmp eax,[rbx+META+772]
 je .ok
 say modifiedmsg
 jmp prompt
.ok:
 ret
packrun:
 mov qword [packarg],0
 mov rdi,rsi
.split:
 cmp byte [rdi],0
 je .single
 cmp byte [rdi],32
 je .arg
 inc rdi
 jmp .split
.arg:
 mov byte [rdi],0
 inc rdi
 mov [packarg],rdi
 xor ecx,ecx
.checkarg:
 cmp byte [rdi+rcx],0
 je .single
 cmp byte [rdi+rcx],33
 jb packhelp
 inc ecx
 cmp ecx,15
 jbe .checkarg
 jmp packhelp
.single:
 cmp byte [rsi],0
 je packhelp
 call findpack
 cmp byte [cpuok],1
 jne neednative
 lea rdi,[runline]
 cmp byte [rbx+META+8],'c'
 jne .script
 lea rsi,[runprefix]
 call strcopy
 dec rdi
.script:
 lea rsi,[rbx+6]
 call strcopy
 mov rsi,[packarg]
 test rsi,rsi
 jz .readyrun
 mov byte [rdi-1],32
 call strcopy
.readyrun:
 lea rsi,[runline]
 cmp byte [rbx+META+8],'c'
 je tcccmd
 cmp byte [rbx+META+8],'l'
 je luacmd
 cmp byte [rbx+META+8],'t'
 jne .shell
 say textonly
 jmp prompt
.shell:
 jmp bashcmd
packpull:
 call findpack
 call cleancheck
 mov byte [updating],1
 mov [updateptr],rbx
 lea rsi,[rbx+META+48]
 jmp remote
packfetch:
 lea rdi,[zalias]
 call same
 jnc .other
 call load_zsh
 cmp byte [zready],1
 jne nozsh
 lea rsi,[zpack]
 mov ecx,zend-zpack
 lea rdi,[zrepo]
 mov [expected],rdi
 jmp receivepack
.other:
%ifdef GEEK
 lea rdi,[videoalias]
 call same
 jnc .skipvideo
 lea rsi,[videopack]
 mov ecx,videoend-videopack
 lea rdi,[videorepo]
 mov [expected],rdi
 jmp receivepack
.skipvideo:
 lea rdi,[audioalias]
 call same
 jnc .skipaudio
 lea rsi,[audiopack]
 mov ecx,audioend-audiopack
 lea rdi,[audiorepo]
 mov [expected],rdi
 jmp receivepack
.skipaudio:
 lea rdi,[photoalias]
 call same
 jnc .skipphoto
 lea rsi,[photopack]
 mov ecx,photoend-photopack
 lea rdi,[photorepo]
 mov [expected],rdi
 jmp receivepack
.skipphoto:
%endif
 lea rdi,[donutalias]
 call same
 jc .local
 lea rdi,[donutname]
 call same
 jc .local
 lea rdi,[githuburl]
 push rsi
 mov ecx,19
 repe cmpsb
 je .full
 pop rsi
 jmp .short
.full:
 pop rax
.short:
 mov rdi,rsi
.len:
 cmp byte [rdi],0
 je .strip
 inc rdi
 jmp .len
.strip:
 mov rax,rdi
 sub rax,rsi
 cmp rax,4
 jb packhelp
 cmp dword [rdi-4],'.git'
 jne .ready
 mov byte [rdi-4],0
.ready:
 cmp byte [server],0
 jne remote
%ifdef GEEK
 jmp git_checkout
%endif
 lea rdi,[donutrepo]
 call same
 jnc nomirror
.local:
 say cachemsg
 lea rsi,[donutpack]
 mov ecx,donutend-donutpack
 lea rdi,[donutrepo]
 mov [expected],rdi
 jmp receivepack
nomirror:
 say mirrorhelp
 jmp prompt
remote:
 cmp byte [server],0
%ifdef GEEK
 je git_checkout
%else
 je nomirror
%endif
 cmp byte [bare],0
 jne offline
 mov [expected],rsi
 mov rbx,rsi
 xor ecx,ecx
.test:
 mov al,[rsi+rcx]
 test al,al
 jz .request
 cmp al,32
 jbe packhelp
 inc ecx
 cmp ecx,95
 jb .test
 jmp packhelp
.request:
 lea rdi,[packurl]
 lea rsi,[httpstart]
 call strcopy
 dec rdi
 lea rsi,[server]
 call strcopy
 dec rdi
 lea rsi,[gitpath]
 call strcopy
 dec rdi
 mov rsi,rbx
 call strcopy
 lea rsi,[packurl]
 mov byte [packrequest],1
 jmp http
receivepack:
 cmp rcx,801
 jb packerror
 cmp rcx,66336
 ja packerror
 mov rax,'ASTRAP04'
 cmp [rsi],rax
 jne packerror
 sub rcx,800
 cmp ecx,[rsi+12]
 jne packerror
 mov r15,rsi
 cmp byte [r15+47],0
 jne packerror
 cmp byte [r15+143],0
 jne packerror
 cmp byte [r15+239],0
 jne packerror
 cmp byte [r15+280],0
 jne packerror
 cmp byte [r15+770],0
 jne packerror
 lea rsi,[r15+48]
 mov rdi,[expected]
 call same
 jnc packerror
 lea rsi,[r15+800]
 mov byte [rsi+rcx],0
 push rsi
.text:
 lodsb
 cmp al,9
 je .more
 cmp al,10
 je .more
 cmp al,13
 je .more
 cmp al,32
 jb packerror
 cmp al,126
 ja packerror
.more:
 loop .text
 pop rsi
 call packagehash
 cmp eax,[r15+772]
 jne packerror
 lea rdi,[pathbuf]
 lea rsi,[homeprefix]
 call strcopy
 dec rdi
 lea rsi,[r15+16]
 cmp byte [rsi],0
 je packerror
 cmp byte [rsi],'-'
 je packerror
.name:
 lodsb
 test al,al
 jz .suffix
 cmp al,'-'
 je .put
 cmp al,'_'
 je .put
 cmp al,'.'
 je .put
 cmp al,'0'
 jb packerror
 cmp al,'9'
 jbe .put
 or al,32
 cmp al,'a'
 jb packerror
 cmp al,'z'
 ja packerror
 mov al,[rsi-1]
.put:
 stosb
 jmp .name
.suffix:
 lea rsi,[txtext]
 cmp byte [r15+8],'t'
 je .ok
 lea rsi,[cext]
 cmp byte [r15+8],'c'
 je .ok
 lea rsi,[luaext]
 cmp byte [r15+8],'l'
 je .ok
 lea rsi,[shext]
 cmp byte [r15+8],'s'
 jne packerror
.ok:
 call strcopy
 call lookup
 jc .exists
 cmp byte [updating],0
 jne packerror
 call newslot
 jmp .install
.exists:
 cmp byte [updating],0
 je .conflict
 cmp rbx,[updateptr]
 jne packerror
.install:
 lea rsi,[r15+800]
 lea rdi,[rbx+112]
 mov ecx,[r15+12]
 rep movsb
 mov byte [rdi],0
 mov rsi,r15
 lea rdi,[rbx+META]
 mov ecx,800
 rep movsb
 say installedmsg
 mov rsi,rbx
 call puts
 call nl
 jmp changed
.conflict:
 say conflictmsg
 jmp prompt
%macro package_data 0
kwfiles db 'files',0
kwhead db 'ls-remote',0
kwoff db 'off',0
gitdefault db 'GitHub HTTPS via UEFI (no mirror)',10,0
txtext db '.txt',0
textonly db 'Text snapshot. Read it with cat /home/NAME.txt.',10,0
kwlist db 'list',0
kwinstall db 'install',0
kwremove db 'remove',0
kwrun db 'run',0
kwupdate db 'update',0
kwinfo db 'info',0
kwclone db 'clone',0
kwlog db 'log',0
kwstatus db 'status',0
kwpull db 'pull',0
kwserver db 'server',0
packusage db 'git clone https://github.com/OWNER/REPO.git   git status   git log [NAME]',10
%ifdef GEEK
 db 'git branches OWNER/REPO     git fetch [-b BRANCH] OWNER/REPO  (RAM)',10
 db 'git ls [PREFIX]   git show PATH   git save PATH  (export to /home)',10
 db 'git clone -b BRANCH OWNER/REPO (RAM)   add PATH for a DAT package',10
 db 'git files OWNER/REPO   git ls-remote OWNER/REPO   git pull NAME   git server off',10
%else
 db 'git server IP:PORT   git pull [NAME]    Single-file snapshot via Git mirror.',10
%endif
 db 'pkg list   pkg install NAME|OWNER/REPO   pkg run NAME [file]  pkg info NAME',10
 db 'pkg update NAME   pkg remove NAME   Esc stops a sleeping animation.',10,0
%ifdef GEEK
packcatalog db 'Built in: zsh audio video photo donut / pkg install NAME for source copies',10,'Installed sources:',10,0
%else
packcatalog db 'Offline: donut   |   USB: zsh (ZSH.AST)   |   Installed:',10,0
%endif
packbad db 'Invalid package, wrong repository or unavailable source (64 KiB max).',10,0
cachemsg db 'Offline snapshot from GitHub (bundled Donut.c).',10,0
mirrorhelp db 'Set git server IP:PORT in Astra. Host: astra_git.py serve',10,0
notinstalled db 'Not installed. Try pkg install donut',10,0
installedmsg db 'Installed source: ',0
removedmsg db 'Package removed.',10,0
conflictmsg db 'Path exists. Use git status or git pull NAME.',10,0
dirtymsg db '  modified',10,0
cleanmsg db '  clean',10,0
modifiedmsg db 'Local changes. Back up or rename this file first.',10,0
sepmsg db '   ',0
donutalias db 'donut',0
donutname db '3d-donut',0
donutrepo db 'akhileshthite/3d-donut',0
githuburl db 'https://github.com/',0
homeprefix db '/home/',0
httpstart db 'http://',0
gitpath db '/git/',0
cext db '.c',0
luaext db '.lua',0
shext db '.sh',0
runprefix db '-run ',0
packarg dq 0
runline times 160 db 0
escstate db 0
escarg dd 0
server times 32 db 0
packurl times 192 db 0
packrequest db 0
updating db 0
updateptr dq 0
expected dq 0
%ifdef GEEK
photoalias db 'photo',0
photorepo db 'astra/photo',0
photopack: incbin 'photo.apkg'
photoend: db 0
audioalias db 'audio',0
audiorepo db 'astra/audio',0
audiopack: incbin 'audio.apkg'
audioend: db 0
videoalias db 'video',0
videorepo db 'astra/video',0
videopack: incbin 'video.apkg'
videoend: db 0
%endif
donutpack: incbin 'donut.apkg'
donutend: db 0
%endmacro


