; Recursive descent -> private stack bytecode. Only compiler output is executed.
%macro match 2
 lea rdi,[%1]
 call wordmatch
 jc %2
%endmacro
%macro need 1
 mov dl,%1
 call expect
%endmacro
%macro emit 1
 mov al,%1
 call emitbyte
%endmacro
go:
 cmp byte [rsi],0
 je go_buffer
 call require_file
 jmp execute
go_buffer:
 mov byte [autorun],1
 jmp build
compile:
 cmp byte [rsi],0
 je .buffer
 call textfile
 lea rsi,[rbx+112]
 call loadtext
.buffer:
 mov byte [autorun],0
build:
 mov dword [sizecode],0
 lea rsi,[source]
 lea rbx,[codebuf]
 call skip
 match kwint,.main
 jmp syntax
.main:
 call skip
 match kwmain,.args
 jmp syntax
.args:
 need '('
 need ')'
 call block
 call skip
 cmp byte [rsi],0
 jne syntax
 emit 0
 lea rax,[codebuf]
 sub rbx,rax
 mov [sizecode],ebx
 say compiled
 mov eax,ebx
 call number
 say bytesmsg
 cmp byte [autorun],0
 jne run
 jmp prompt
syntax:
 say errmsg
 lea rdx,[source]
 mov eax,1
.count:
 cmp rdx,rsi
 jae .done
 cmp byte [rdx],10
 jne .next
 inc eax
.next:
 inc rdx
 jmp .count
.done:
 call number
 call nl
 jmp prompt
expect:
 call skip
 cmp [rsi],dl
 jne syntax
 inc rsi
 ret
guardstack:
 mov rax,[stacktop]
 sub rax,rsp
 cmp rax,8192
 ja syntax
 ret
emitbyte:
 lea rcx,[codebuf+32760]
 cmp rbx,rcx
 jae full
 mov [rbx],al
 inc rbx
 ret
block:
 call guardstack
 need '{'
.next:
 call skip
 cmp byte [rsi],'}'
 je .done
 match kwint,assign
 match kwprint,output
 match kwputs,literal
 match kwif,conditional
 match kwwhile,loopstmt
 match kwreturn,returnstmt
 jmp assign
.done:
 inc rsi
 ret
statement_end:
 need ';'
 jmp block.next
assign:
 call skip
 lodsb
 sub al,'a'
 cmp al,25
 ja syntax
 push rax
 need '='
 call expr
 emit 3
 pop rax
 call emitbyte
 jmp statement_end
returnstmt:
 call expr
 emit 4
 jmp statement_end
output:
 need '('
 call expr
 need ')'
 emit 5
 jmp statement_end
literal:
 need '('
 need '"'
 emit 6
.next:
 lodsb
 cmp al,34
 je .end
 cmp al,32
 jb syntax
 cmp al,92
 jne .put
 lodsb
 cmp al,'n'
 jne syntax
 mov al,10
.put:
 call emitbyte
 jmp .next
.end:
 emit 0
 need ')'
 jmp statement_end
conditional:
 xor eax,eax
 jmp branch
loopstmt:
 mov rax,rbx
branch:
 push rax
 need '('
 call expr
 need ')'
 emit 7
 push rbx
 add rbx,4
 call block
 pop rdx
 pop rax
 test rax,rax
 jz .patch
 push rax
 emit 8
 pop rax
 sub rax,rbx
 mov [rbx],eax
 add rbx,4
.patch:
 mov rax,rbx
 sub rax,rdx
 mov [rdx],eax
 jmp block.next
expr:
 call sum
 call skip
 mov dx,[rsi]
 mov al,14
 cmp dx,'=='
 je .double
 inc al
 cmp dx,'!='
 je .double
 inc al
 cmp dx,'<='
 je .double
 inc al
 cmp dx,'>='
 je .double
 inc al
 cmp dl,'<'
 je .single
 inc al
 cmp dl,'>'
 jne .end
 jmp .single
.double:
 inc rsi
.single:
 inc rsi
 push rax
 call sum
 pop rax
 call emitbyte
.end:
 ret
sum:
 call term
.more:
 call skip
 cmp al,'+'
 je .op
 cmp al,'-'
 jne .end
.op:
 inc rsi
 push rax
 call term
 pop rax
 cmp al,'+'
 jne .minus
 emit 9
 jmp .more
.minus:
 emit 10
 jmp .more
.end:
 ret
term:
 call atom
.more:
 call skip
 cmp al,'*'
 je .op
 cmp al,'/'
 je .op
 cmp al,'%'
 jne .end
.op:
 inc rsi
 push rax
 call atom
 pop rax
 cmp al,'*'
 je .mul
 cmp al,'/'
 je .div
 emit 13
 jmp .more
.mul:
 emit 11
 jmp .more
.div:
 emit 12
 jmp .more
.end:
 ret
atom:
 call guardstack
 call skip
 match kwgetchar,.key
 lodsb
 cmp al,'('
 je .group
 cmp al,'-'
 je .neg
 cmp al,'a'
 jb .imm
 sub al,'a'
 cmp al,25
 ja syntax
 push rax
 emit 2
 pop rax
 jmp emitbyte
.key:
 need '('
 need ')'
 emit 21
 ret
.group:
 call expr
 need ')'
 ret
.neg:
 call atom
 emit 20
 ret
.imm:
 sub al,'0'
 cmp al,9
 ja syntax
 movzx edx,al
.digits:
 movzx eax,byte [rsi]
 sub eax,'0'
 cmp eax,9
 ja .store
 imul edx,10
 add edx,eax
 inc rsi
 jmp .digits
.store:
 emit 1
 mov [rbx],edx
 add rbx,4
 ret

run:
 cmp dword [sizecode],0
 je nocode
 lea rdi,[vars]
 xor eax,eax
 mov ecx,26
 rep stosd
 lea rsi,[codebuf]
 lea rdi,[vstack]
 mov r12d,1000000
 mov r13d,8192
.dispatch:
 dec r12d
 jz vmerr
 lodsb
 test al,al
 jz .zero
 cmp al,1
 je .imm
 cmp al,2
 je .load
 cmp al,3
 je .store
 cmp al,4
 je .return
 cmp al,5
 je .print
 cmp al,6
 je .str
 cmp al,7
 je .jz
 cmp al,8
 je .jmp
 cmp al,21
 je .key
 cmp al,20
 je .neg
 sub rdi,4
 mov ecx,[rdi]
 mov edx,[rdi-4]
 cmp al,9
 je .add
 cmp al,10
 je .sub
 cmp al,11
 je .mul
 cmp al,13
 jbe .div
 cmp al,14
 je .eq
 cmp al,15
 je .ne
 cmp al,16
 je .le
 cmp al,17
 je .ge
 cmp al,18
 je .lt
 cmp edx,ecx
 setg dl
 jmp .bool
.eq:
 cmp edx,ecx
 sete dl
 jmp .bool
.ne:
 cmp edx,ecx
 setne dl
 jmp .bool
.le:
 cmp edx,ecx
 setle dl
 jmp .bool
.ge:
 cmp edx,ecx
 setge dl
 jmp .bool
.lt:
 cmp edx,ecx
 setl dl
.bool:
 movzx edx,dl
 jmp .save
.add:
 add edx,ecx
 jmp .save
.sub:
 sub edx,ecx
 jmp .save
.mul:
 imul edx,ecx
 jmp .save
.div:
 test ecx,ecx
 jz vmerr
 mov bl,al
 movsxd rax,edx
 movsxd rcx,ecx
 cqo
 idiv rcx
 cmp bl,12
 cmove edx,eax
.save:
 mov [rdi-4],edx
 jmp .dispatch
.key:
 call key
 cmp eax,27
 je prompt
 stosd
 jmp .dispatch
.neg:
 neg dword [rdi-4]
 jmp .dispatch
.jz:
 sub rdi,4
 cmp dword [rdi],0
 je .jmp
 add rsi,4
 jmp .dispatch
.jmp:
 movsxd rax,dword [rsi]
 add rsi,rax
 jmp .dispatch
.imm:
 lodsd
 stosd
 jmp .dispatch
.load:
 movzx ecx,byte [rsi]
 inc rsi
 lea rdx,[vars]
 mov eax,[rdx+rcx*4]
 stosd
 jmp .dispatch
.store:
 movzx ecx,byte [rsi]
 inc rsi
 lea rdx,[vars]
 sub rdi,4
 mov eax,[rdi]
 mov [rdx+rcx*4],eax
 jmp .dispatch
.print:
 sub r13d,12
 js vmerr
 sub rdi,4
 mov eax,[rdi]
 call number
 call nl
 jmp .dispatch
.str:
 dec r13d
 js vmerr
 lodsb
 test al,al
 jz .newline
 call putc
 jmp .str
.newline:
 call nl
 jmp .dispatch
.zero:
 xor ebx,ebx
 jmp .status
.return:
 mov ebx,[rdi-4]
.status:
 say statusmsg
 mov eax,ebx
 call number
 call nl
 jmp prompt
vmerr:
 say trapmsg
 jmp prompt
nocode:
 say needcc
 jmp prompt
%macro compiler_data 0
kwgetchar db 'getchar',0
kwint db 'int',0
kwmain db 'main',0
kwprint db 'print',0
kwputs db 'puts',0
kwif db 'if',0
kwwhile db 'while',0
kwreturn db 'return',0
errmsg db 'Syntax or nesting error on line ',0
compiled db 'main.c -> ',0
bytesmsg db ' bytes',10,0
statusmsg db 'exit ',0
trapmsg db 'Stopped: division by zero or execution/output limit.',10,0
needcc db 'Compile first (cc).',10,0
autorun db 0
sizecode dd 0
vars times 26 dd 0
vstack times 1024 dd 0
codebuf times 32768 db 0
%endmacro




