; CSI parser for Vim's builtin xterm. Clamp all cursor moves to the GOP grid.
vim_out:
 cmp byte [escstate],0
 jne .state
 cmp al,27
 je .esc
 cmp al,13
 je .cr
 cmp al,10
 je .lf
 cmp al,8
 je putc
 cmp al,32
 jb .ret
 cmp al,126
 ja .ret
 push rbx
 mov ebx,[cxpos]
 inc ebx
 cmp ebx,[cols]
 jb .print
 mov ebx,[cypos]
 inc ebx
 cmp ebx,[rows]
 jb .print
 sub al,32
 movzx eax,al
 push rsi
 push rdi
 call render_glyph
 pop rdi
 pop rsi
 pop rbx
 ret
.print:
 pop rbx
 jmp putc
.cr:
 mov dword [cxpos],0
 ret
.lf:
 mov eax,[cypos]
 inc eax
 cmp eax,[rows]
 jae .scroll
 mov [cypos],eax
 ret
.scroll:
 mov al,10
 jmp putc
.esc:
 mov byte [escstate],1
.ret:
 ret
.state:
 cmp byte [escstate],2
 je .arg
 cmp byte [escstate],3
 je .osc
 cmp byte [escstate],4
 je .stop
 mov byte [escstate],0
 cmp al,'['
 je .start
 cmp al,']'
 je .title
 cmp al,'('
 je .next
 cmp al,')'
 je .next
 cmp al,'M'
 je .up1
 ret
.next:
 mov byte [escstate],4
 ret
.title:
 mov byte [escstate],3
 ret
.osc:
 cmp al,27
 je .next
 cmp al,7
 jne .ret
.stop:
 mov byte [escstate],0
 ret
.start:
 mov byte [escstate],2
 mov qword [vim_params],0
 mov dword [vim_index],0
 ret
.arg:
 cmp al,48
 jb .ret
 cmp al,57
 ja .sep
 mov ecx,[vim_index]
 lea rdx,[vim_params]
 sub al,48
 movzx eax,al
 imul r8d,[rdx+rcx*4],10
 add eax,r8d
 and eax,4095
 mov [rdx+rcx*4],eax
 ret
.sep:
 cmp al,';'
 jne .final
 mov dword [vim_index],1
 ret
.final:
 cmp al,64
 jb .ret
 mov byte [escstate],0
 mov edx,[vim_params]
 mov ecx,edx
 test edx,edx
 jnz .op
 inc edx
.op:
 cmp al,'H'
 je .pos
 cmp al,'f'
 je .pos
 cmp al,'G'
 je .column
 cmp al,'d'
 je .line
 cmp al,'A'
 je .up
 cmp al,'B'
 je .down
 cmp al,'C'
 je .right
 cmp al,'D'
 je .left
 cmp al,'J'
 je .erase
 cmp al,'K'
 je .eol
 cmp al,'m'
 jne .ret
 test ecx,ecx
 jz normalcolor
 cmp ecx,27
 je normalcolor
 cmp ecx,39
 je normalcolor
 jmp accent
.up1:
 mov edx,1
.up:
 mov eax,[cypos]
 sub eax,edx
 jnc .sety
 xor eax,eax
 jmp .sety
.down:
 mov eax,[cypos]
 add eax,edx
 jmp .sety
.line:
 lea eax,[rdx-1]
.sety:
 mov ecx,[rows]
 dec ecx
 cmp eax,ecx
 cmova eax,ecx
 mov [cypos],eax
 ret
.pos:
 lea eax,[rdx-1]
 call .sety
 mov edx,[vim_params+4]
 test edx,edx
 jnz .column
 inc edx
.column:
 lea eax,[rdx-1]
 jmp .setx
.left:
 mov eax,[cxpos]
 sub eax,edx
 jnc .setx
 xor eax,eax
 jmp .setx
.right:
 mov eax,[cxpos]
 add eax,edx
.setx:
 mov ecx,[cols]
 dec ecx
 cmp eax,ecx
 cmova eax,ecx
 mov [cxpos],eax
 ret
.erase:
 cmp ecx,2
 je clear
 cmp ecx,3
 je .ret
 mov r9d,[rows]
 sub r9d,[cypos]
 jmp .erase_rows
.eol:
 mov r9d,1
.erase_rows:
 push rdi
 mov eax,[cypos]
 imul eax,[cell_h]
 imul eax,[pitch]
 add rax,[fb]
 mov rdi,rax
 mov edx,[cxpos]
 imul edx,[cell_w]
.row:
 mov r8d,[cell_h]
.scan:
 push rdi
 lea rdi,[rdi+rdx*4]
 mov ecx,[pixel_w]
 sub ecx,edx
 mov eax,[paper]
 rep stosd
 pop rdi
 mov eax,[pitch]
 add rdi,rax
 dec r8d
 jnz .scan
 xor edx,edx
 dec r9d
 jnz .row
 pop rdi
 ret
%macro vim_term_data 0
vim_params dq 0
vim_index dd 0
%endmacro
