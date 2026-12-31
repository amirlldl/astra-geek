%include "addon.inc"
load_addon:
%ifndef GEEK
 lea rsi,[zpath]
 call resolve
 jnc .done
 lea rsi,[rbx+65664+48]
 lea rdi,[zrepo]
 call same
 jnc .done
 jmp load_zsh
.done:
%endif
 ret
load_zsh:
 cmp byte [zready],1
 je .done
 cmp byte [mounted],1
 jne .done
 cmp byte [bare],0
 jne .done
 lea rsi,[zname]
 lea rdi,[med_name]
 mov ecx,7
 rep movsw
 mov byte [med_len],7
 lea rax,[zbinapp]
 mov [med_dest],rax
 mov qword [med_cap],ZSIZE+CSIZE
 call read_addon
 cmp qword [med_size],ZSIZE+CSIZE
 jne .done
 lea rsi,[zbinapp]
 lea rdi,[zprefix]
 mov ecx,1024
 repe cmpsb
 jne .done
 mov eax,2166136261
 lea rsi,[zbinapp]
 mov ecx,ZSIZE+CSIZE
.hash:
 xor al,[rsi]
 inc rsi
 imul eax,16777619
 loop .hash
 cmp eax,ZCHECK
 jne .done
 mov byte [zready],1
.done:
 ret
read_addon:
%include "addonread.inc"
nozsh:
 say zmiss
 jmp prompt
zshcmd:
 cmp byte [zready],1
 jne nozsh
 cmp byte [rsi],0
 jne .args
 lea rsi,[zargs]
.args:
 lea rbx,[zapp]
 jmp starttool
%macro quick 2
%1:
 mov rdx,rsi
 lea rdi,[quickbuf]
 lea rsi,[%%args]
 call strcopy
 dec rdi
 mov rsi,rdx
 call strcopy
 lea rsi,[quickbuf]
 jmp tcccmd
%%args: db '-run ',%2,' ',0
%endmacro
quick quickdonut,'astra-donut.c'
%ifdef GEEK
quick qaudio,'audio9.c'
quick qvideo,'video9.c'
quick qphoto,'photo9.c'
quick qdx9,'win.c dx.exe'
quick qavtest,'win.c avtest'
quick qpeinfo,'pe.c'
gamescmd:
 say gamepage
 jmp prompt
%ifdef DOOM
qdoom:
qdoomstart:
 lea rsi,[qdoomargs]
 jmp launchdoom
qdoommenu:
 lea rsi,[qmenuargs]
launchdoom:
 lea rbx,[doomapp]
 jmp starttool
%else
qdoom:
qdoomstart:
qdoommenu:
 say nogame
 jmp prompt
%endif
%endif
remember:
 mov ecx,15*256
 lea rsi,[historybuf+15*256-1]
 lea rdi,[rsi+256]
 std
 rep movsb
 cld
 lea rsi,[line]
 lea rdi,[historybuf]
 call strcopy
 cmp dword [hcount],16
 jae .ret
 inc dword [hcount]
.ret:
 ret
historycmd:
 mov ebx,[hcount]
.loop:
 test ebx,ebx
 jz prompt
 dec ebx
 mov esi,ebx
 shl esi,8
 lea rax,[historybuf]
 add rsi,rax
 say gap3
 call puts
 call nl
 jmp .loop
recall_line:
 lea rax,[line]
 cmp rdi,rax
 jbe .pick
 dec rdi
 mov al,8
 call putc
 mov al,32
 call putc
 mov al,8
 call putc
 jmp recall_line
.pick:
 mov eax,[hpos]
 test eax,eax
 jz .ret
 dec eax
 shl eax,8
 lea rsi,[historybuf]
 add rsi,rax
 call puts
 call strcopy
 dec rdi
.ret:
 ret
complete_line:
 mov byte [rdi],0
 lea rbx,[manual]
 xor r10d,r10d
.find:
 mov eax,[rbx]
 test eax,eax
 jz .done
 lea rsi,[rel $$]
 add rsi,rax
 lea rdx,[line]
.compare:
 cmp byte [rdx],0
 je .match
 lodsb
 cmp al,[rdx]
 jne .next
 inc rdx
 jmp .compare
.match:
 cmp byte [rsi],0
 je .finish
 test r10,r10
 jnz .ret
 mov r10,rsi
.next:
 add rbx,16
 jmp .find
.done:
 test r10,r10
 jz .ret
 mov rsi,r10
 call puts
 call strcopy
 dec rdi
.finish:
 mov al,32
 stosb
 call putc
.ret:
 ret
apply_theme:
 lea rbx,[swatches]
.loop:
 mov rdi,rbx
 call same
 jc .found
 add rbx,32
 lea rax,[swatches_end]
 cmp rbx,rax
 jb .loop
 clc
 ret
.found:
 lea rdi,[activecfg]
 call strcopy
 lea rsi,[rbx+16]
 lea rdi,[paper]
 mov ecx,4
.color:
 lodsd
 cmp byte [goporder],0
 jne .skip
 bswap eax
 shr eax,8
.skip:
 stosd
 loop .color
 stc
 ret
settheme:
 call apply_theme
 jnc .hint
 lea rsi,[autostr]
 lea rdi,[custom]
 call strcopy
%ifdef GEEK
 lea rdi,[bg11]
 lea rsi,[autostr]
 call strcopy
 lea rdi,[fg11]
 lea rsi,[autostr]
 call strcopy
 lea rdi,[title11]
 lea rsi,[autostr]
 call strcopy
%endif
 jmp homecmd
.hint:
 say pnames
 cmp byte [graphics],1
 jne prompt
 lea rbx,[swatches]
.preview:
 mov eax,[rbx+24]
 cmp byte [goporder],0
 jne .ready
 bswap eax
 shr eax,8
.ready:
 mov [ink],eax
 mov rsi,rbx
 say gap3
 call puts
 add rbx,32
 lea rax,[swatches_end]
 cmp rbx,rax
 jb .preview
 call nl
 jmp prompt
setstyle:
 lea rdi,[stshort]
 call same
 jc .good
 lea rdi,[stpath]
 call same
 jc .good
 lea rdi,[sttwo]
 call same
 jc .good
 say stylelist
 jmp prompt
.good:
 lea rdi,[pstyle]
 call strcopy
 jmp prompt
setnick:
 xor ecx,ecx
.loop:
 mov al,[rsi+rcx]
 test al,al
 jz .done
 cmp al,33
 jb .bad
 inc ecx
 cmp ecx,16
 jb .loop
.bad:
 say nickhelp
 jmp prompt
.done:
 test ecx,ecx
 jz .bad
 lea rdi,[nickname]
 call strcopy
 jmp prompt
profilecmd:
%ifdef GEEK
 jmp profile11
%endif
 lea rdi,[loadword]
 call same
 jnc .save
 call restore_profile
 jmp homecmd
.save:
 lea rdi,[saveword]
 call same
 jnc .usage
 lea rsi,[profilepath]
 call resolve
 jnc .create
 cmp byte [rbx+96],0
 jne .protect
 lea rsi,[rbx+112]
 lea rdi,[headercfg]
 mov ecx,7
 repe cmpsb
 jne .protect
 jmp .store
.create:
 call newslot
.store:
 lea rdi,[rbx+112]
 lea rsi,[headercfg]
 call strcopy
 dec rdi
 lea rsi,[activecfg]
 call strcopy
 mov byte [rdi-1],32
 lea rsi,[nickname]
 call strcopy
 mov byte [rdi-1],32
 lea rsi,[pstyle]
 call strcopy
 mov byte [rdi-1],32
 lea rsi,[custom]
 call strcopy
 say profilepath
 call nl
 jmp changed
.protect:
 say protectedcfg
 jmp prompt
.usage:
 say profusage
 jmp prompt
restore_profile:
%ifdef GEEK
 jmp load11
%endif
legacy_profile:
 lea rsi,[activecfg]
 call apply_theme
 lea rsi,[profilepath]
 call resolve
 jnc .done
 cmp byte [rbx+96],0
 jne .done
 lea rsi,[rbx+112]
 lea rdi,[headercfg]
 mov ecx,7
 repe cmpsb
 jne .done
 lea rdi,[staged]
 mov edx,4
.word:
 xor ecx,ecx
.part:
 lodsb
 cmp al,32
 jbe .end
 cmp al,126
 ja .done
 cmp ecx,15
 jae .done
 mov [rdi+rcx],al
 inc ecx
 jmp .part
.end:
 test ecx,ecx
 jz .done
 mov byte [rdi+rcx],0
 dec edx
 jz .check
 cmp edx,1
 jne .continue
 cmp al,32
 je .continue
 mov dword [rdi+16],'auto'
 mov byte [rdi+20],0
 jmp .check
.continue:
 cmp al,32
 jne .done
 add rdi,16
 jmp .word
.check:
 cmp al,10
 je .valid
 test al,al
 jnz .done
.valid:
 lea rsi,[staged]
 call apply_theme
 jnc .done
 lea rsi,[staged+16]
 lea rdi,[nickname]
 mov ecx,32
 rep movsb
 lea rsi,[staged+48]
 call paint
.done:
 ret
cmdaccent:
 call paint
 jc homecmd
 say colorhint
 jmp prompt
paint:
 lea rdi,[autostr]
 call same
 jnc .hex
 lea rdi,[custom]
 call strcopy
 lea rsi,[activecfg]
 jmp apply_theme
.hex:
 xor edx,edx
 xor ecx,ecx
.loop:
 movzx eax,byte [rsi+rcx]
 cmp al,'0'
 jb .bad
 cmp al,'9'
 jbe .number
 or al,32
 cmp al,'a'
 jb .bad
 cmp al,'f'
 ja .bad
 sub al,39
.number:
 sub al,'0'
 shl edx,4
 or edx,eax
 inc ecx
 cmp ecx,6
 jb .loop
 cmp byte [rsi+6],0
 jne .bad
 cmp byte [goporder],0
 jne .store
 bswap edx
 shr edx,8
.store:
 cmp edx,[paper]
 je .bad
 mov [accent_ink],edx
 lea rdi,[custom]
 call strcopy
 stc
 ret
.bad:
 clc
 ret
accent:
 mov ecx,10
 jmp color
titlecolor:
 mov ecx,11
 jmp color
normalcolor:
 mov ecx,7
 jmp color
draw_prompt:
 call accent
 say nickname
 cmp byte [pstyle+1],'h'
 je .end
%ifdef GEEK
 mov al,':'
 call putc
%else
 mov al,'@'
 call putc
 say product
 call normalcolor
 cmp byte [mounted],1
 jne .ram
 cmp byte [bare],0
 jne .ram
 say storage1
 jmp .path
.ram:
 say storage2
%endif
.path:
 call titlecolor
 say workdir
 cmp byte [envpath],0
 je .split
 mov al,'('
 call putc
 say envpath
 mov al,')'
 call putc
.split:
 cmp byte [pstyle+1],'p'
 jne .end
 call nl
.end:
 call accent
%ifdef GEEK
 say gap1
 say symbol11
 say gap1
%else
 say arrow
%endif
 jmp normalcolor
startcmd:
homecmd2:
homecmd:
%ifdef GEEK
 call clear
%else
 call dashboard
%endif
 jmp prompt
dashboard:
 call clear
%ifdef GEEK
 cmp byte [layout11],'q'
 je .ok
 cmp byte [layout11],'c'
 je .small
 cmp dword [rows],27
 jb .small
 cmp dword [cols],68
 jae .full
.small:
 call titlecolor
 say edition
 call accent
 say brief11
 cmp dword [rows],12
 jb .ok
 call normalcolor
 say line11
 call titlecolor
 say status11
 say activecfg
 say gap3
 say face11
 say gap3
 say size11
 say unit11
 jmp .ok
.full:
%endif
 call accent
 say logo
 call titlecolor
 say gap3
 say edition
 call normalcolor
 say brandline
 call accent
 cmp byte [mounted],1
 jne .ram
 cmp byte [bare],0
 jne .ram
 say dathint
 jmp .menu
.ram:
 say ramhint
.menu:
 call normalcolor
%ifdef GEEK
 say bar11
%endif
 say board
 call titlecolor
 say tips
 cmp byte [cpuok],1
 je .ok
 say needmsg
.ok:
 ret
fetchcmd:
%ifdef GEEK
 jmp neo_cmd
%endif
 call accent
 say logo
 say gap3
 say edition
 say brandline
 call normalcolor
 say gap3
 say activecfg
 say gap3
 say nickname
 say gap3
 say pstyle
 say gap3
 say custom
 call nl
 jmp diagnose
helpindex:
 cmp byte [rsi],0
 je topics
 lea rbx,[manual]
.scan:
 mov eax,[rbx]
 test eax,eax
 jz .none
 lea rdi,[rel $$]
 add rdi,rax
 call same
 jc .hit
 add rbx,16
 jmp .scan
.none:
 say noentry
 jmp prompt
.hit:
 call nl
 call accent
 say gap3
 mov eax,[rbx]
 call printoff
 call nl
 call normalcolor
 say gap3
 mov eax,[rbx+4]
 call printoff
 call nl
 call titlecolor
 say usageLabel
 mov eax,[rbx+8]
 call printoff
 call nl
 say sample10
 mov eax,[rbx+12]
 call printoff
 call nl
 call nl
 jmp prompt
printoff:
 lea rsi,[rel $$]
 add rsi,rax
 jmp puts
topics:
 call accent
 say indextitle
 call normalcolor
 say indexbody
 jmp prompt

