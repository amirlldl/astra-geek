; Win32 Direct3D9 smoke test. Link against the SDK import library.
bits 32
global _start
extern _Direct3DCreate9@4
extern _ExitProcess@4
section .text
_start:
 push 32
 call _Direct3DCreate9@4
 test eax,eax
 jz fail
 mov ecx,[eax]
 push device
 push params
 push 32
 push 0
 push 1
 push 0
 push eax
 call [ecx+16*4]
 test eax,eax
 js fail
 mov esi,[device]
 mov edi,[esi]
 push 0
 push 0x3f800000
 push 0xff0a1935
 push 1
 push 0
 push 0
 push esi
 call [edi+43*4]
 push esi
 call [edi+41*4]
 push 0x44
 push esi
 call [edi+89*4]
 push 20
 push vertices
 push 3
 push 4
 push esi
 call [edi+83*4]
 push esi
 call [edi+42*4]
 push 0
 push 0
 push 0
 push 0
 push esi
 call [edi+17*4]
 push 0
 call _ExitProcess@4
fail:
 push 1
 call _ExitProcess@4
section .data
device dd 0
params dd 800,450,22,1,0,0,1,0,1,0,0,0,0,0
%macro pt 3
 dd __float32__(%1),__float32__(%2),0,0x3f800000,%3
%endmacro
vertices:
 pt 400.0,45.0,0xff87ffdb
 pt 204.0,375.0,0xff375be9
 pt 344.0,321.0,0xff2e9efa
 pt 400.0,45.0,0xff87ffdb
 pt 596.0,375.0,0xff8856ff
 pt 456.0,321.0,0xfffd75a2
 pt 400.0,242.0,0xffffedaa
 pt 340.0,389.0,0xfffc8e3f
 pt 460.0,389.0,0xffff5265
