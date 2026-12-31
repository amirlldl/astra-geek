; Terminal settings. The staging area is never executed as shell input.
%define CFGSIZE 192
config_cmd:
 cmp byte [rsi],0
 je .show
 call stage11
 call parse11
 jnc cfg_bad
 call apply11
 jnc cfg_bad
 jmp homecmd
.show:
 lea rdi,[preview11]
 call encode11
 call titlecolor
 say help11
 call normalcolor
 say preview11
 jmp prompt
cfg_bad:
 say bad11
 jmp prompt
profile11:
 lea rdi,[loadword]
 call same
 jc .load
 lea rdi,[reset11]
 call same
 jc .reset
 lea rdi,[saveword]
 call same
 jnc config_cmd.show
 lea rsi,[profilepath]
 call resolve
 jnc .new
 cmp byte [rbx+96],0
 jne .protect
 cmp dword [rbx+112],'#Gee'
 je .check
 cmp dword [rbx+112],'Astr'
 jne .protect
 cmp word [rbx+116],'a1'
 jne .protect
 cmp byte [rbx+118],32
 jne .protect
 jmp .store
.check:
 cmp dword [rbx+116],0x0a31316b
 jne .protect
 jmp .store
.new:
 call newslot
.store:
 lea rdi,[rbx+112]
 call encode11
 say profilepath
 call nl
 jmp changed
.protect:
 say protectedcfg
 jmp prompt
.reset:
 lea rsi,[defaults11]
 lea rdi,[staged]
 mov ecx,CFGSIZE
 rep movsb
 call apply11
 jmp homecmd
.load:
 call load11
 jc homecmd
 jmp cfg_bad
encode11:
 lea rsi,[header11]
 call strcopy
 dec rdi
 lea r8,[keys11]
 lea r9,[activecfg]
 mov ecx,12
.loop:
 mov rsi,r8
 call strcopy
 dec rdi
 mov rsi,r9
 call strcopy
 mov byte [rdi-1],10
 add r8,16
 add r9,16
 loop .loop
 mov byte [rdi],0
 ret
stage11:
 push rsi
 lea rsi,[activecfg]
 lea rdi,[staged]
 mov ecx,CFGSIZE
 rep movsb
 pop rsi
 ret
load11:
 lea rsi,[activecfg]
 call apply_theme
 call geometry11
 lea rsi,[profilepath]
 call resolve
 jnc .bad
 cmp byte [rbx+96],0
 jne .bad
 lea rsi,[rbx+112]
 lea rdi,[header11]
 mov ecx,8
 repe cmpsb
 jne .legacy
 call stage11
 call parse11
 jnc .bad
 jmp apply11
.legacy:
 call legacy_profile
 stc
 ret
.bad:
 clc
 ret
parse11:
 call skip
 test al,al
 jz .ok
 cmp al,'#'
 je .comment
 lea r8,[keys11]
 lea r9,[staged]
 mov edx,12
.try:
 push rsi
 mov rdi,r8
.match:
 cmp byte [rdi],0
 je .found
 cmpsb
 je .match
 pop rsi
 add r8,16
 add r9,16
 dec edx
 jnz .try
 jmp .bad
.found:
 pop rax
 xor ecx,ecx
.copy:
 mov al,[rsi]
 cmp al,32
 jbe .end
 cmp al,126
 ja .bad
 cmp ecx,15
 jae .bad
 mov [r9+rcx],al
 inc rsi
 inc ecx
 jmp .copy
.end:
 test ecx,ecx
 jz .bad
 mov byte [r9+rcx],0
 jmp parse11
.comment:
 lodsb
 test al,al
 jz .ok
 cmp al,10
 jne .comment
 jmp parse11
.ok:
 stc
 ret
.bad:
 clc
 ret
%macro allowed11 2
 lea rsi,[staged+%1*16]
 lea rdi,[%2]
%%loop:
 call same
 jc %%ok
%%scan:
 inc rdi
 cmp byte [rdi-1],0
 jne %%scan
 cmp byte [rdi],0
 jne %%loop
 jmp .bad
%%ok:
%endmacro
apply11:
 allowed11 2,styles11
 call checkfont11
 jnc .bad
 allowed11 5,sizes11
 allowed11 6,gaps11
 allowed11 7,layouts11
 lea rbx,[swatches]
.theme:
 lea rsi,[staged]
 mov rdi,rbx
 call same
 jc .palette
 add rbx,32
 lea rax,[swatches_end]
 cmp rbx,rax
 jb .theme
 jmp .bad
.palette:
 lea rsi,[rbx+16]
 lea rdi,[colors11]
 mov ecx,4
 rep movsd
 lea rsi,[staged+48]
 lea rdi,[colors11+8]
 call rgb11
 jnc .bad
 lea rsi,[staged+144]
 lea rdi,[colors11]
 call rgb11
 jnc .bad
 lea rsi,[staged+160]
 lea rdi,[colors11+4]
 call rgb11
 jnc .bad
 lea rsi,[staged+176]
 lea rdi,[colors11+12]
 call rgb11
 jnc .bad
 mov eax,[colors11]
 cmp eax,[colors11+4]
 je .bad
 cmp eax,[colors11+8]
 je .bad
 cmp eax,[colors11+12]
 je .bad
 lea rsi,[colors11]
 lea rdi,[paper]
 mov ecx,4
.color:
 lodsd
 cmp byte [goporder],0
 jne .put
 bswap eax
 shr eax,8
.put:
 stosd
 loop .color
 lea rsi,[staged]
 lea rdi,[activecfg]
 mov ecx,CFGSIZE
 rep movsb
 call geometry11
 mov byte [psf_height],0
 mov rsi,[psf_pending]
 test rsi,rsi
 jz .loaded
 movzx eax,byte [rsi+3]
 mov [psf_height],al
 imul ecx,eax,95
 shl eax,5
 lea rsi,[rsi+4+rax]
 lea rdi,[psf_table]
 rep movsb
.loaded:
 stc
 ret
.bad:
 clc
 ret
rgb11:
 push rdi
 lea rdi,[autostr]
 call same
 pop rdi
 jc .done
 xor edx,edx
 mov ecx,6
.loop:
 lodsb
 cmp al,'0'
 jb .bad
 cmp al,'9'
 jbe .num
 or al,32
 cmp al,'a'
 jb .bad
 cmp al,'f'
 ja .bad
 sub al,39
.num:
 sub al,48
 shl edx,4
 or dl,al
 loop .loop
 cmp byte [rsi],0
 jne .bad
 mov [rdi],edx
 stc
.done:
 ret
.bad:
 clc
 ret
; Load the ASCII range of an 8-pixel-wide PSF1 console font from /home.
checkfont11:
 mov qword [psf_pending],0
 lea rsi,[staged+64]
 lea rdi,[faces11]
.try:
 call same
 jc .valid
.scan:
 inc rdi
 cmp byte [rdi-1],0
 jne .scan
 cmp byte [rdi],0
 jne .try
 lea rdi,[pathbuf]
 mov dword [rdi],'/hom'
 mov word [rdi+4],'e/'
 add rdi,6
 call strcopy
 cmp dword [rdi-5],'.psf'
 jne .bad
 call lookup
 jnc .bad
 cmp byte [rbx+96],2
 jne .bad
 lea rsi,[rbx+112]
 cmp word [rsi],0x0436
 jne .bad
 movzx eax,byte [rsi+3]
 cmp eax,8
 je .ok
 cmp eax,16
 jne .bad
.ok:
 shl eax,8
 add eax,4
 cmp [rbx+100],eax
 jb .bad
 mov [psf_pending],rsi
.valid:
 stc
 ret
.bad:
 clc
 ret
geometry11:
 cmp byte [graphics],0
 je .ret
 mov eax,1
 cmp byte [size11],'8'
 je .calc
 mov eax,2
 cmp byte [size11],'1'
 je .calc
 mov eax,3
 cmp byte [size11],'2'
 je .calc
 mov eax,4
 cmp byte [size11],'3'
 je .calc
 mov eax,6
.calc:
 mov [scale_y],eax
 movzx edx,byte [leading11]
 lea edx,[rax*8+rdx-48]
 mov [cell_h],edx
 inc eax
 shr eax,1
 mov [scale_x],eax
 shl eax,3
 mov [cell_w],eax
 xor edx,edx
 mov eax,[pixel_w]
 div dword [cell_w]
 mov [cols],eax
 xor edx,edx
 mov eax,[pixel_h]
 div dword [cell_h]
 mov [rows],eax
 imul eax,[cell_h]
 imul eax,[pitch]
 mov [scrollbytes],eax
.ret:
 ret

; Render one glyph at the current cell. Preserve the shell's loop registers.
render_glyph:
 push r8
 push r9
 push r10
 push r11
 push r12
 cmp byte [psf_height],0
 je .internal
 lea rsi,[psf_table]
 movzx edx,byte [psf_height]
 imul edx,eax
 add rsi,rdx
 jmp .place
.internal:
 lea rsi,[font]
 lea rsi,[rsi+rax*8]
 cmp byte [face11],'n'
 jne .place
 add eax,32
 cmp eax,'0'
 jb .place
 cmp eax,'9'
 jbe .digit
 cmp eax,'A'
 jb .place
 cmp eax,'Z'
 jbe .upper
 cmp eax,'a'
 jb .place
 cmp eax,'z'
 ja .place
 sub eax,'a'-36
 jmp .nova
.upper:
 sub eax,'A'-10
 jmp .nova
.digit:
 sub eax,'0'
.nova:
 lea rsi,[nova11]
 lea rsi,[rsi+rax*8]
.place:
 mov eax,[cypos]
 imul eax,[cell_h]
 imul eax,[pitch]
 mov edi,[cxpos]
 imul edi,[cell_w]
 lea rdi,[rax+rdi*4]
 add rdi,[fb]
 mov r8d,[pitch]
 mov r9d,8
 cmp byte [psf_height],16
 jne .row
 mov r9d,[scale_y]
 shl r9d,3
.row:
 cmp byte [psf_height],16
 jne .standard
 mov eax,[scale_y]
 shl eax,3
 sub eax,r9d
 add eax,eax
 xor edx,edx
 div dword [scale_y]
 mov al,[rsi+rax]
 mov r10d,1
 jmp .repeat
.standard:
 lodsb
 cmp byte [psf_height],0
 jne .plain
 cmp byte [face11],'b'
 jne .plain
 mov dl,al
 shr dl,1
 or al,dl
.plain:
 mov r10d,[scale_y]
.repeat:
 mov r12,rdi
 mov bl,al
 mov r11d,8
.col:
 mov edx,[paper]
 shl bl,1
 cmovc edx,[ink]
 mov ecx,[scale_x]
.pixel:
 mov [rdi],edx
 add rdi,4
 dec ecx
 jnz .pixel
 dec r11d
 jnz .col
 lea rdi,[r12+r8]
 dec r10d
 jnz .repeat
 dec r9d
 jnz .row
 pop r12
 pop r11
 pop r10
 pop r9
 pop r8
 ret
%macro studio_data 0
psf_pending dq 0
psf_height db 0
psf_table times 95*16 db 0
scale_x dd 1
scale_y dd 2
gap1 db ' ',0
header11 db '#Geek11',10,0
reset11 db 'reset',0
colors11 times 4 dd 0
preview11 times 512 db 0
brief11 db '  /  home   help   config',10,0
line11 db '-------------------------------------------------',10,0
status11 db '  ',0
unit11 db ' px',10,10,0
bar11 db 10,'   ------------------------------------------------------------',10,0
bad11 db 'Invalid setting. Type config for choices or profile reset.',10,0
help11 db '  GEEK   /   TERMINAL',10,'  config KEY=VALUE   profile save   profile load   profile reset',10
 db '  font    nova pixel bold FILE.psf   size    8 16 24 32 48',10
 db '  gap     0 1 2 3 4              layout  full compact quiet',10
 db '  style   short split path       nick / prompt    1-15 chars',10
 db '  theme   type theme for names   colors  RRGGBB or auto',10,10,0
styles11 db 'path',0,'short',0,'split',0,0
faces11 db 'nova',0,'pixel',0,'bold',0,0
sizes11 db '8',0,'16',0,'24',0,'32',0,'48',0,0
gaps11 db '0',0,'1',0,'2',0,'3',0,'4',0,0
layouts11 db 'full',0,'compact',0,'quiet',0,0
keys11:
setting11 key11_0,'theme='
setting11 key11_1,'nick='
setting11 key11_2,'style='
setting11 key11_3,'accent='
setting11 key11_4,'font='
setting11 key11_5,'size='
setting11 key11_6,'gap='
setting11 key11_7,'layout='
setting11 key11_8,'prompt='
setting11 key11_9,'background='
setting11 key11_10,'foreground='
setting11 key11_11,'title='
defaults11:
setting11 default11_0,'aurora'
setting11 default11_1,'pilot'
setting11 default11_2,'path'
setting11 default11_3,'auto'
setting11 default11_4,'nova'
setting11 default11_5,'16'
setting11 default11_6,'2'
setting11 default11_7,'full'
setting11 default11_8,'>'
setting11 default11_9,'auto'
setting11 default11_10,'auto'
setting11 default11_11,'auto'
nova11:
 db 0x3c,0x66,0x6e,0x76,0x66,0x66,0x3c,0x00
 db 0x18,0x38,0x18,0x18,0x18,0x18,0x7e,0x00
 db 0x3c,0x66,0x06,0x0c,0x30,0x60,0x7e,0x00
 db 0x7c,0x06,0x06,0x1c,0x06,0x66,0x3c,0x00
 db 0x0c,0x1c,0x3c,0x6c,0x7e,0x0c,0x0c,0x00
 db 0x7e,0x60,0x7c,0x06,0x06,0x66,0x3c,0x00
 db 0x1c,0x30,0x60,0x7c,0x66,0x66,0x3c,0x00
 db 0x7e,0x06,0x0c,0x18,0x30,0x30,0x30,0x00
 db 0x3c,0x66,0x66,0x3c,0x66,0x66,0x3c,0x00
 db 0x3c,0x66,0x66,0x3e,0x06,0x0c,0x38,0x00
 db 0x18,0x3c,0x66,0x66,0x7e,0x66,0x66,0x00
 db 0x7c,0x66,0x66,0x7c,0x66,0x66,0x7c,0x00
 db 0x3c,0x66,0x60,0x60,0x60,0x66,0x3c,0x00
 db 0x78,0x6c,0x66,0x66,0x66,0x6c,0x78,0x00
 db 0x7e,0x60,0x60,0x7c,0x60,0x60,0x7e,0x00
 db 0x7e,0x60,0x60,0x7c,0x60,0x60,0x60,0x00
 db 0x3c,0x66,0x60,0x6e,0x66,0x66,0x3e,0x00
 db 0x66,0x66,0x66,0x7e,0x66,0x66,0x66,0x00
 db 0x7e,0x18,0x18,0x18,0x18,0x18,0x7e,0x00
 db 0x1e,0x06,0x06,0x06,0x06,0x66,0x3c,0x00
 db 0x66,0x6c,0x78,0x70,0x78,0x6c,0x66,0x00
 db 0x60,0x60,0x60,0x60,0x60,0x60,0x7e,0x00
 db 0x63,0x77,0x7f,0x6b,0x63,0x63,0x63,0x00
 db 0x66,0x76,0x76,0x7e,0x6e,0x6e,0x66,0x00
 db 0x3c,0x66,0x66,0x66,0x66,0x66,0x3c,0x00
 db 0x7c,0x66,0x66,0x7c,0x60,0x60,0x60,0x00
 db 0x3c,0x66,0x66,0x66,0x6e,0x6c,0x36,0x00
 db 0x7c,0x66,0x66,0x7c,0x78,0x6c,0x66,0x00
 db 0x3e,0x60,0x60,0x3c,0x06,0x06,0x7c,0x00
 db 0x7e,0x18,0x18,0x18,0x18,0x18,0x18,0x00
 db 0x66,0x66,0x66,0x66,0x66,0x66,0x3c,0x00
 db 0x66,0x66,0x66,0x66,0x66,0x3c,0x18,0x00
 db 0x63,0x63,0x63,0x6b,0x7f,0x77,0x63,0x00
 db 0x66,0x66,0x3c,0x18,0x3c,0x66,0x66,0x00
 db 0x66,0x66,0x66,0x3c,0x18,0x18,0x18,0x00
 db 0x7e,0x06,0x0c,0x18,0x30,0x60,0x7e,0x00
 db 0x00,0x00,0x3c,0x06,0x3e,0x66,0x3e,0x00
 db 0x60,0x60,0x7c,0x66,0x66,0x66,0x7c,0x00
 db 0x00,0x00,0x3e,0x60,0x60,0x60,0x3e,0x00
 db 0x06,0x06,0x3e,0x66,0x66,0x66,0x3e,0x00
 db 0x00,0x00,0x3c,0x66,0x7e,0x60,0x3e,0x00
 db 0x0e,0x18,0x18,0x7c,0x18,0x18,0x18,0x00
 db 0x00,0x00,0x3e,0x66,0x66,0x3e,0x06,0x3c
 db 0x60,0x60,0x7c,0x66,0x66,0x66,0x66,0x00
 db 0x18,0x00,0x38,0x18,0x18,0x18,0x3c,0x00
 db 0x06,0x00,0x0e,0x06,0x06,0x06,0x06,0x3c
 db 0x60,0x60,0x66,0x6c,0x78,0x6c,0x66,0x00
 db 0x38,0x18,0x18,0x18,0x18,0x18,0x0e,0x00
 db 0x00,0x00,0x76,0x7f,0x6b,0x6b,0x63,0x00
 db 0x00,0x00,0x7c,0x66,0x66,0x66,0x66,0x00
 db 0x00,0x00,0x3c,0x66,0x66,0x66,0x3c,0x00
 db 0x00,0x00,0x7c,0x66,0x66,0x7c,0x60,0x60
 db 0x00,0x00,0x3e,0x66,0x66,0x3e,0x06,0x06
 db 0x00,0x00,0x6e,0x70,0x60,0x60,0x60,0x00
 db 0x00,0x00,0x3e,0x60,0x3c,0x06,0x7c,0x00
 db 0x18,0x18,0x7e,0x18,0x18,0x18,0x0e,0x00
 db 0x00,0x00,0x66,0x66,0x66,0x66,0x3e,0x00
 db 0x00,0x00,0x66,0x66,0x66,0x3c,0x18,0x00
 db 0x00,0x00,0x63,0x6b,0x6b,0x7f,0x36,0x00
 db 0x00,0x00,0x66,0x3c,0x18,0x3c,0x66,0x00
 db 0x00,0x00,0x66,0x66,0x66,0x3e,0x06,0x3c
 db 0x00,0x00,0x7e,0x0c,0x18,0x30,0x7e,0x00
%endmacro
