%include "addon.inc"
%ifdef GEEK
zbinapp: incbin 'ZSH.AST',0,ZSIZE
zbinapp_end:
capbin: incbin 'ZSH.AST',ZSIZE,CSIZE
capbin_end:
zready db 1
product db 'GEEK',0
edition db 'Geek / Astra 1.12',0
%else
zbinapp: times ZSIZE db 0
zbinapp_end:
capbin: times CSIZE db 0
capbin_end:
zready db 0
product db 'astra',0
edition db 'Astra Minimal 1.0',0
%endif
zprefix: incbin 'zprefix.bin'
zalias db 'zsh',0
zrepo db 'astra/zsh',0
zpath db '/home/zsh.sh',0
zname dw 'z','s','h','.','a','s','t'
zpack: incbin 'zsh.apkg'
zend: db 0
zargs db '+Z -i',0
zmiss db 'Copy ZSH.AST to the Ventoy root, boot in DAT mode and run pkg install zsh.',10,0
historybuf times 16*256 db 0
hcount dd 0
hpos dd 0
%ifdef GEEK
qdoomargs db '-iwad doom.wad -nosound -warp 1 1 -skill 2',0
qmenuargs db '-iwad doom.wad -nosound',0
nogame db 'Local build only. See README, --with-doom.',10,0
%ifdef DOOM
gamepage db 10,'  ARCADE   /   doom      E1M1    |   doommenu   Main menu',10
 db '               donut     ASCII   |   dx9        Graphics test',10,10,0
%else
gamepage db '   Demo: donut / dx9. Doom requires personal data and --with-doom.',10,0
%endif
%endif
activecfg:
%ifdef GEEK
db 'aurora',0
times 16-($-activecfg) db 0
db 'pilot',0
%else
db 'slate',0
times 16-($-activecfg) db 0
db 'user',0
%endif
times 32-($-activecfg) db 0
db 'path',0
times 48-($-activecfg) db 0
nickname equ activecfg+16
pstyle equ activecfg+32
custom db 'auto',0,0,0,0,0,0,0,0,0,0,0,0
%ifdef GEEK
%macro setting11 2
%1 db %2,0
times 16-($-%1) db 0
%endmacro
setting11 face11,'nova'
setting11 size11,'16'
setting11 leading11,'2'
setting11 layout11,'full'
setting11 symbol11,'>'
setting11 bg11,'auto'
setting11 fg11,'auto'
setting11 title11,'auto'
%endif
autostr db 'auto',0
colorhint db 'accent RRGGBB    Example: accent FF8866    Reset: accent auto',10,0
profilepath db '/home/astra.cfg',0
headercfg db 'Astra1 ',0
saveword db 'save',0
loadword db 'load',0
profusage db 'profile save   |   profile load   |   /home/astra.cfg',10,0
protectedcfg db 'Existing file is not an Astra profile. Keeping it unchanged.',10,0
stpath db 'path',0
stshort db 'short',0
sttwo db 'split',0
stylelist db 'style path   |   style short   |   style split',10,0
nickhelp db 'nick NAME   (1 to 15 letters, digits or punctuation)',10,0
styles db 'aurora',0
pnames db 10,'   THEME STUDIO   /   Pick a palette, then use accent RRGGBB to fine-tune.',10
 db '   Try: theme orchid    nick pilot    style split    profile save',10,10,0
%macro shade 5
%%name db %1,0
times 16-($-%%name) db 0
dd %2,%3,%4,%5
%endmacro
swatches:
shade 'aurora',0x0b1621,0xc0d4de,0x68f2c3,0x76bdff
shade 'orchid',0x19142b,0xeee4ff,0xff9bc9,0xc0a1ff
shade 'ember',0x221718,0xffead9,0xffad6a,0xff807b
shade 'paper',0xf3eddd,0x282e34,0x006a55,0x893431
shade 'ocean',0x041c32,0xcbe9ff,0x64e4ff,0xffd580
shade 'slate',0x101419,0xd1d7de,0xa9d2fa,0xffffff
shade 'matrix',0x010804,0x95d692,0x4eff76,0xdcffcb
shade 'dusk',0x201e32,0xebe7f2,0xf5c863,0x90bafa
shade 'graphite',0x121418,0xe6e8ed,0xe3fa73,0x92b7ff
shade 'lagoon',0x031c22,0xc0ebe5,0x4af0c1,0xffcb86
shade 'berry',0x201225,0xfadfea,0xff84aa,0xc7a3ff
shade 'sand',0xeee9da,0x25251e,0x9b4216,0x23505b
swatches_end:
paper dd 0
normal_ink dd 0xeeeeee
accent_ink dd 0x88ff88
title_ink dd 0x88ddff
%ifdef GEEK
logo db 10,'    _____  _____  _____  _  __',10
 db '   / ____|| ____|| ____|| |/ /',10
 db '  | |  __ |  _|  |  _|  |   / ',10
 db '  | |__| || |___ | |___ |   \ ',10
 db '   \_____||_____||_____||_|\_\',10,10,0
%else
logo db 10,'     ___   ___  _____  ___    ___ ',10
 db '    / _ | / __//_  _/ / _ \  / _ |',10
 db '   / __ |_\ \   / /  / , _/ / __ |',10
 db '  /_/ |_/___/  /_/  /_/|_| /_/ |_|',10,10,0
%endif
brandline db '   /   x86-64   /   UEFI',10,0
dathint db '   DAT   Changes saved to ASTRA4.DAT',10,0
ramhint db '   RAM   Temporary session. Files disappear on reboot.',10,0
%ifdef GEEK
board db 10,'   LEARN      man pkg       man edit      help',10
 db '   CREATE     tcc           nasm          lua           gcc',10
 db '   SHELL      zsh           bash          config        profile',10
 db '   WEB        wget          netcheck      git           man git',10
 db '   MEDIA      photo         audio         video         avtest',10
%ifdef DOOM
 db '   PLAY       doom          doommenu      donut         dx9',10,0
%else
 db '   PLAY       games         donut         dx9',10,0
%endif
%else
board db 10,'   START      man edit      man pkg       help',10
 db '   DEVELOP    bash          tcc           lua           nasm',10
 db '   STYLE      theme         nick          style         profile',10
 db '   ADD-ON     man zsh       pkg list',10,0
%endif
tips db 10,'   LINUX      elfinfo       linux         libadd',10,'   SHARE      discord       mic',10,10,'   Tab   Complete      Up / Down   History      home   Dashboard',10,10,0
storage1 db ' [DAT] ',0
storage2 db ' [RAM] ',0
arrow db ' > ',0
gap3 db '   ',0
usageLabel db '   Usage    ',0
sample10 db '   Example  ',0
noentry db 'No manual entry. Use man for the command index.',10,0
indextitle db 10,'  COMMANDS     Type man NAME for the guide and an example.',10,10,0
%include "pages.inc"
quickbuf times 320 db 0
staged times 256 db 0


