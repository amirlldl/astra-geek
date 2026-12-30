; Connect firmware drivers only on PCI network controllers.
findxhci:
 mov qword [xbase],0
 push rbx
 push r12
 mov ecx,2
 lea rdx,[pci_guid]
 xor r8d,r8d
 lea r9,[devcount]
 mov [savedsp],rsp
 and rsp,-16
 sub rsp,48
 lea rax,[devices]
 mov [rsp+32],rax
 mov rax,[boot]
 call [rax+312]
 mov rsp,[savedsp]
 test rax,rax
 jnz .end
 xor ebx,ebx
.loop:
 cmp rbx,[devcount]
 jae .done
 mov rax,[devices]
 mov r12,[rax+rbx*8]
 inc rbx
 mov rcx,r12
 lea rdx,[pci_guid]
 lea r8,[pci]
 mov rax,[boot]
 fw [rax+152]
 test rax,rax
 jnz .loop
 mov rcx,[pci]
 xor edx,edx
 xor r8d,r8d
 mov r9d,32
 mov [savedsp],rsp
 and rsp,-16
 sub rsp,48
 lea rax,[pciheader]
 mov [rsp+32],rax
 call [rcx+48]
 mov rsp,[savedsp]
 test rax,rax
 jnz .loop
 mov eax,[pciheader+8]
 shr eax,8
 cmp eax,0x0c0330
 jne .loop
 mov al,[pciheader+4]
 and al,6
 cmp al,6
 jne .loop
 mov eax,[pciheader+16]
 test al,1
 jnz .loop
 test al,4
 jz .short
 mov rax,[pciheader+16]
.short:
 and rax,-16
 cmp rax,UT
 jb .loop
 mov rdx,rax
 shr rdx,36
 jnz .loop
 mov [xbase],rax
.done:
 mov rcx,[devices]
 mov rax,[boot]
 fw [rax+72]
.end:
 pop r12
 pop rbx
 ret

; Standalone path: claim xHCI only after ExitBootServices.
nativecmd:
 cmp byte [bare],0
 jne prompt
 cmp byte [cpuok],1
 jne neednative
 call findxhci
 cmp qword [xbase],0
 je .unsupported
 say nwarn
 call readline
 cmp dword [line],'usb'
 jne prompt
 mov ebx,3
.retry:
 mov qword [maplen],131072
 lea rcx,[maplen]
 lea rdx,[mapbuf]
 lea r8,[mapkey]
 lea r9,[descsize]
 lea rax,[version]
 mov [savedsp],rsp
 and rsp,-16
 sub rsp,48
 mov [rsp+32],rax
 mov rax,[boot]
 call [rax+56]
 mov rsp,[savedsp]
 test rax,rax
 jnz .mapfail
 mov rcx,[handle]
 mov rdx,[mapkey]
 mov rax,[boot]
 fw [rax+232]
 test rax,rax
 jz .go
 dec ebx
 jnz .retry
 jmp reset_cpu
.mapfail:
 cmp ebx,3
 jne reset_cpu
.unsupported:
 say nohost
 jmp prompt
.go:
 cli
 mov byte [bare],1
 call enter_vm
 call clear
 say native_banner
 call xinit
 jc .nokey
 mov byte [usbactive],1
 say xfound
 lea rsi,[emptyarg]
 jmp bashcmd
.nokey:
 say xfail
 movzx eax,byte [xstage]
 call number
 call nl
 say xccmsg
 mov eax,[failcode]
 call number
 call nl
 say psfallback
 jmp prompt
; Root USB 1.x keyboards on an xHCI controller. Single outstanding command.
xsettle:
 rdtsc
 mov ecx,eax
.delay:
 pause
 rdtsc
 sub eax,ecx
 cmp eax,180000000
 jb .delay
 ret
xinit:
 mov byte [xstage],1
 mov rbx,[xbase]
 movzx eax,byte [rbx]
 add rax,rbx
 mov [xop],rax
 mov eax,[rbx+20]
 and eax,-4
 add rax,rbx
 mov [xdb],rax
 mov eax,[rbx+24]
 and eax,-32
 lea rax,[rbx+rax+32]
 mov [xir],rax
 movzx eax,byte [rbx+7]
 cmp eax,64
 jbe .bounded
 mov eax,64
.bounded:
 mov [xports],eax
 mov eax,[rbx+16]
 test al,4
 jz .small
 mov dword [ctxsize],64
.small:
 mov eax,[rbx+8]
 mov edx,eax
 shr eax,27
 shr edx,21
 and edx,31
 shl edx,5
 or eax,edx
 cmp eax,32
 ja xbad
 mov [scratchcount],eax
 test byte [rbx+16],1
 jnz .ok64
 lea rax,[xend]
 shr rax,32
 jnz xbad
.ok64:
 mov rbx,[xop]
 mov dword [rbx],0
 mov ecx,3000000
.halt:
 test byte [rbx+4],1
 jnz .reset
 pause
 loop .halt
 jmp xbad
.reset:
 mov byte [xstage],2
 mov dword [rbx],2
 mov ecx,10000000
.wait:
 pause
 test byte [rbx],2
 jnz .slow
 test dword [rbx+4],0x800
 jz .init
.slow:
 loop .wait
 jmp xbad
.init:
 test byte [rbx+8],1
 jz xbad
 mov dword [rbx+56],1
 lea rdi,[xslots]
 mov ecx,[scratchcount]
 test ecx,ecx
 jz .dc
 lea rdi,[xsptrs]
 mov [xslots],rdi
 lea rax,[xspages]
.scratch:
 stosq
 add rax,4096
 loop .scratch
.dc:
 lea rax,[xslots]
 mov [rbx+48],rax
 lea rax,[xcmdring]
 mov [cmdptr],rax
 or al,1
 mov [rbx+24],rax
 lea rax,[xevents]
 mov [eventptr],rax
 mov [xerst],rax
 mov dword [xerst+8],256
 mov rdi,[xir]
 mov dword [rdi+8],1
 mov [rdi+24],rax
 lea rax,[xerst]
 mov [rdi+16],rax
 mov dword [rbx],1
 mov byte [xstage],3
 mov ecx,5000000
.running:
 test byte [rbx+4],1
 jz .settle
 pause
 loop .running
 jmp xbad
.settle:
 call xsettle
.port:
 inc dword [xport]
 mov eax,[xport]
 cmp eax,[xports]
 ja xbad
 shl eax,4
 mov rbx,[xop]
 lea rbx,[rbx+rax+0x3f0]
 mov eax,[rbx]
 test al,1
 jz .port
 shr eax,10
 and eax,15
 cmp eax,1
 jb .port
 cmp eax,2
 ja .port
 mov [xspeed],eax
 mov dword [rbx],0x210
 mov ecx,8000000
.resetport:
 pause
 mov eax,[rbx]
 and eax,0x13
 cmp eax,3
 je .enable
 loop .resetport
 jmp .port
.enable:
 call xsettle
 mov byte [xstage],4
 xor eax,eax
 mov edx,9<<10
 call xcommand
 jc xbad
 shr edx,24
 cmp edx,1
 jne xbad
 mov [slotid],edx
 call enumerate
 jnc .ready
 mov eax,[xcc]
 mov [failcode],eax
 xor eax,eax
 mov edx,(10<<10)|(1<<24)
 call xcommand
 jc xbad
 jmp .port
.ready:
 clc
 ret
xbad:
 stc
 ret
xcommand:
 mov rdi,[cmdptr]
 mov [rdi],rax
 mov dword [rdi+8],0
 or edx,1
 mov [rdi+12],edx
 add qword [cmdptr],16
 mfence
 mov rdi,[xdb]
 mov dword [rdi],0
 mov ebp,33
 jmp xwait
xevent:
 mov rdi,[eventptr]
 mov edx,[rdi+12]
 mov eax,edx
 and al,1
 cmp al,[evcycle]
 jne xbad
 lfence
 mov eax,[rdi+8]
 mov [evsize],eax
 shr eax,24
 add rdi,16
 lea rcx,[xevents+4096]
 cmp rdi,rcx
 jb .update
 lea rdi,[xevents]
 xor byte [evcycle],1
.update:
 mov [eventptr],rdi
 or rdi,8
 mov rcx,[xir]
 mov [rcx+24],rdi
 mov ecx,edx
 shr ecx,10
 and ecx,63
 clc
 ret
xwait:
 mov r11d,6000000
.again:
 call xevent
 jc .wait
 cmp ecx,ebp
 jne .wait
 mov [xcc],eax
 cmp eax,1
 je .ok
 cmp eax,13
 jne xbad
.ok:
 clc
 ret
.wait:
 pause
 dec r11d
 jnz .again
 jmp xbad
; rax = setup packet, IN data (if present) lands in xbuf.
control:
 mov rdi,[ctrlptr]
 mov [rdi],rax
 mov dword [rdi+8],8
 shr rax,48
 test eax,eax
 jz .nodata
 mov dword [rdi+12],(2<<10)|0x30041
 add rdi,16
 lea rdx,[xbuf]
 mov [rdi],rdx
 mov [rdi+8],eax
 mov dword [rdi+12],(3<<10)|0x10001
 mov edx,(4<<10)|33
 jmp .status
.nodata:
 mov dword [rdi+12],(2<<10)|65
 mov edx,(4<<10)|0x10021
.status:
 add rdi,16
 mov qword [rdi],0
 mov dword [rdi+8],0
 mov [rdi+12],edx
 add rdi,16
 mov [ctrlptr],rdi
 mfence
 mov rdi,[xdb]
 mov dword [rdi+4],1
 mov ebp,32
 jmp xwait
enumerate:
 mov byte [xstage],5
 lea rdi,[xinput]
 xor eax,eax
 mov ecx,4096*3/8
 rep stosq
 lea rax,[xoutput]
 mov [xslots+8],rax
 lea rax,[xctrl]
 mov [ctrlptr],rax
 lea rdi,[xinput]
 mov dword [rdi+4],3
 mov ebx,[ctxsize]
 add rdi,rbx
 mov eax,[xspeed]
 shl eax,20
 or eax,1<<27
 mov [rdi],eax
 mov eax,[xport]
 shl eax,16
 mov [rdi+4],eax
 add rdi,rbx
 mov dword [rdi+4],(8<<16)|(4<<3)|6
 lea rax,[xctrl+1]
 mov [rdi+8],rax
 mov dword [rdi+16],8
 lea rax,[xinput]
 mov edx,(11<<10)|(1<<24)
 call xcommand
 jc xbad
 call xsettle
 mov byte [xstage],6
 mov rax,0x0008000001000680
 call control
 jc xbad
 mov byte [xstage],61
 movzx eax,byte [xbuf+7]
 cmp eax,8
 je .config
 cmp eax,16
 je .eval
 cmp eax,32
 je .eval
 cmp eax,64
 jne xbad
.eval:
 mov byte [xstage],62
 mov ebx,[ctxsize]
 lea rdi,[xinput]
 mov dword [rdi+4],2
 mov [rdi+rbx*2+6],ax
 mov rax,rdi
 mov edx,(13<<10)|(1<<24)
 call xcommand
 jc xbad
.config:
 mov byte [xstage],7
 mov rax,0x0009000002000680
 call control
 jc xbad
 movzx eax,word [xbuf+2]
 cmp eax,9
 jb xbad
 cmp eax,1024
 ja xbad
 mov [cfglen],eax
 shl rax,48
 or eax,0x02000680
 ; restore wLength after setting the request dword
 mov edx,[cfglen]
 shl rdx,48
 or rax,rdx
 call control
 jc xbad
 mov byte [xstage],8
 lea rsi,[xbuf]
 mov ecx,[cfglen]
 xor ebx,ebx
.desc:
 cmp ecx,2
 jb xbad
 movzx eax,byte [rsi]
 cmp eax,2
 jb xbad
 cmp eax,ecx
 ja xbad
 cmp byte [rsi+1],4
 jne .endpoint
 xor ebx,ebx
 cmp eax,9
 jb xbad
 cmp word [rsi+5],0x0103
 jne .next
 cmp byte [rsi+7],1
 jne .next
 cmp byte [rsi+3],0
 jne .next
 mov bl,[rsi+2]
 mov [ifnum],bl
 mov ebx,1
 jmp .next
.endpoint:
 test ebx,ebx
 jz .next
 cmp byte [rsi+1],5
 jne .next
 cmp eax,7
 jb xbad
 test byte [rsi+2],128
 jz .next
 cmp byte [rsi+3],3
 jne .next
 movzx edx,word [rsi+4]
 cmp edx,8
 jb xbad
 cmp edx,64
 ja xbad
 mov [maxpacket],edx
 movzx edx,byte [rsi+2]
 and edx,15
 jz xbad
 lea edx,[rdx*2+1]
 mov [dci],edx
 movzx eax,byte [rsi+6]
 test eax,eax
 jz xbad
 bsr eax,eax
 add eax,3
 mov [interval],eax
 jmp .found
.next:
 add rsi,rax
 sub ecx,eax
 jmp .desc
.found:
 mov byte [xstage],9
 movzx eax,byte [xbuf+5]
 shl eax,16
 or eax,0x900
 call control
 jc xbad
 mov byte [xstage],91
 movzx eax,byte [ifnum]
 shl rax,32
 ; Some devices stall SET_PROTOCOL but still send standard boot reports.
 or rax,0xb21
 call control
 jnc .hidok
 cmp dword [xcc],6
 jne xbad
.hidok:
 mov byte [xstage],10
 lea rdi,[xinput]
 mov ebx,[ctxsize]
 mov ecx,[dci]
 mov eax,1
 bts eax,ecx
 mov [rdi+4],eax
 mov eax,ecx
 shl eax,27
 and dword [rdi+rbx],0x07ffffff
 or [rdi+rbx],eax
 inc ecx
 imul ecx,ebx
 add rdi,rcx
 mov eax,[interval]
 shl eax,16
 mov [rdi],eax
 mov eax,[maxpacket]
 shl eax,16
 or eax,(7<<3)|6
 mov [rdi+4],eax
 lea rax,[xring+1]
 mov [rdi+8],rax
 mov dword [rdi+16],0x80008
 lea rax,[xinput]
 mov edx,(12<<10)|(1<<24)
 call xcommand
 jc xbad
 call enqueue
 clc
 ret
enqueue:
 lea rdi,[xring]
 mov eax,[xindex]
 add rdi,rax
 lea rax,[report]
 mov [rdi],rax
 mov dword [rdi+8],8
 mov edx,[ringcycle]
 or edx,(1<<10)|0x24
 mov [rdi+12],edx
 add dword [xindex],16
 cmp dword [xindex],4080
 jb .ring
 lea rax,[xring]
 mov [rdi+16],rax
 mov dword [rdi+24],0
 mov edx,[ringcycle]
 or edx,(6<<10)|2
 mov [rdi+28],edx
 mov dword [xindex],0
 xor dword [ringcycle],1
.ring:
 mfence
 mov rdi,[xdb]
 mov edx,[dci]
 mov [rdi+4],edx
 ret
xpoll:
 push rdi
 push rsi
 push rbx
 call xevent
 jc .empty
 cmp ecx,32
 jne .empty
 cmp eax,1
 jne .empty
 mov rbx,[report]
 mov rsi,[prevreport]
 mov [prevreport],rbx
 call enqueue
 mov rax,rbx
 shr rax,16
 movzx eax,al
 cmp al,4
 jb .empty
 cmp al,82
 je .up
 cmp al,56
 ja .empty
 shr rsi,16
 mov edx,6
.match:
 mov ecx,esi
 cmp cl,al
 je .empty
 shr rsi,8
 dec edx
 jnz .match
 lea rdi,[hidplain]
 test bl,0x22
 jz .get
 lea rdi,[hidshift]
.get:
 movzx eax,byte [rdi+rax]
 jmp .out
.up:
 mov eax,256
 jmp .out
.empty:
 xor eax,eax
.out:
 pop rbx
 pop rsi
 pop rdi
 ret
usbkey:
 pause
 call xpoll
 test eax,eax
 jz usbkey
 ret
%macro xhci_data 0
nwarn db 'Experimental standalone xHCI. No disk/network until reboot.',10
 db 'Use a directly attached USB boot keyboard. Type usb to continue: ',0
nohost db 'No supported xHCI controller or memory map. UEFI still active.',10,0
native_banner db 'Astra standalone / xHCI + HID / RAM only',10,0
xfound db 'USB keyboard ready. Type exit twice to reboot.',10,0
xccmsg db 'Last xHCI completion code: ',0
xfail db 'No boot keyboard. xHCI stage ',0
psfallback db 'PS/2 fallback. Reboot to return to UEFI input.',10,0
pciheader times 32 db 0
xbase dq 0
xop dq 0
xdb dq 0
xir dq 0
cmdptr dq 0
ctrlptr dq 0
eventptr dq 0
evsize dd 0
evcycle db 1
xstage db 0
xcc dd 0
failcode dd 0
ctxsize dd 32
xports dd 0
xport dd 0
xspeed dd 0
slotid dd 0
scratchcount dd 0
cfglen dd 0
ifnum db 0
maxpacket dd 0
dci dd 0
interval dd 0
xindex dd 0
ringcycle dd 1
usbactive db 0
prevreport dq 0
hidplain db 0,0,0,0,'abcdefghijklmnopqrstuvwxyz1234567890',13,27,8,9,32,'-=[]',92,'#',59,39,96,44,46,47
hidshift db 0,0,0,0,'ABCDEFGHIJKLMNOPQRSTUVWXYZ!@#$%^&*()',13,27,8,9,32,'_+{}|~:',34,126,60,62,63
align 4096,db 0
xinput times 4096 db 0
xoutput times 4096 db 0
xctrl times 4096 db 0
xslots times 4096 db 0
xcmdring times 4096 db 0
xevents times 4096 db 0
xring times 4096 db 0
xerst times 64 db 0
report times 64 db 0
xbuf times 1024 db 0
align 4096,db 0
xsptrs times 4096 db 0
xspages times 32*4096 db 0
xend:
%endmacro






