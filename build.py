from pathlib import Path as P
import re,sys,subprocess as sp
import argparse
parser=argparse.ArgumentParser()
parser.add_argument('edition',nargs='?',default='geek',choices=['core','minimal','geek'])
parser.add_argument('--with-doom',action='store_true')
args=parser.parse_args()
geek=args.edition=='geek'
if args.with_doom and not geek: parser.error('Doom requires Geek')
if args.edition=='core':
 sp.run(['nasm','-Ox','-f','bin','core.asm','-o','CORE.EFI'],check=True)
 size=P('CORE.EFI').stat().st_size
 sp.run(['nasm','-Ox','-f','bin','miniiso.asm','-DCORE=1','-DEFISIZE='+str(size),'-o','Astra-Core-1.1.iso'],check=True)
 print('Astra Core 1.1 / EFI bytes',size)
 sys.exit(0)
if not P('zprefix.bin').exists(): sys.exit('Run python fetch.py first')
if geek:
 if not P('apps/vim-astra').is_file(): sp.run([sys.executable,'vim_build.py'],check=True)
 work=P('.net-build')
 work.mkdir(exist_ok=True)
 for script in ('prepare.py','compile.py'):
  sp.run([sys.executable,str(P('net',script).resolve())],cwd=work,check=True)
 sp.run([sys.executable,'repack.py'],check=True)
 rc=P('geek.rc').read_text()
 if not args.with_doom: rc=''.join(line for line in rc.splitlines(True) if not line.startswith('doom'))
 P('active-geek.rc').write_bytes(rc.encode('ascii'))
name=('Astra-Geek-1.12-personal' if args.with_doom else 'Astra-Geek-1.12') if geek else 'Astra-Minimal-1.0'
a=P('astra.asm').read_text()
if args.with_doom:
 for filename in ['ZSH.AST','doom.wad','doom.elf']:
  if not P(filename).is_file():sys.exit('Supply your own local file: '+filename)
if not geek:a=re.sub(r'%ifdef GEEK\n.*?%endif\n','',a,flags=re.S)
names=sorted(set(re.findall(r"^command '([^']+)'",a,flags=re.M)))
docs={}
for line in P('manual.txt').read_text().splitlines():
 if not line:continue
 k,body,usage,ex=line.split('|')
 docs[k]=[body,usage,ex]
if not args.with_doom:
 for k in ('doom','doommenu','doomstart'):
  docs[k][0]='Optional. Build Geek with your own files and --with-doom.'
 docs['games'][0]='Show game shortcuts and optional components.'
assert set(names)<=set(docs),set(names)-set(docs)
lines=['man() {','case "$1" in']
for k in names:
 body,usage,ex=docs[k]
 lines.append(k+") printf '%s\\n' '"+body+"' '  "+usage+"' '  Example  "+ex+"' ;;")
lines+=["*) printf '%s\\n' 'Astra manual. Type man NAME. Use exit for native commands.'"]
for i in range(0,len(names),8):lines[-1]+=" '"+"  ".join(names[i:i+8])+"'"
lines+=[';;','esac','}']
P('astra-man.sh').write_bytes(('\n'.join(lines)+'\n').encode())
out=['manual:']
for i,k in enumerate(names):out.append('dd topic%d,desc%d,usage%d,eg%d'%(i,i,i,i))
out.append('dd 0')
for i,k in enumerate(names):
 for label,value in zip(['topic','desc','usage','eg'],[k]+docs.get(k,[k,k,k])):
  out.append(f'{label}{i} db "{value}",0')
out.append('indexbody:')
for i in range(0,len(names),7):
 out.append('db "   '+''.join(k.ljust(11) for k in names[i:i+7]).rstrip()+'",10')
out.append('db 10,0')
P('pages.inc').write_text('\n'.join(out)+'\n')
def asm(src,out,*opts):sp.run(['nasm','-Ox','-f','bin',*opts,src,'-o',out],check=True)
asm('hello.asm','hello.elf')
if geek: asm('neofetch.asm','neofetch.elf')
if not P('ASTRA4.DAT').exists(): asm('storage.asm','ASTRA4.DAT')
asm('astra.asm','ASTRA.EFI',*((['-DGEEK=1'] if geek else [])+(['-DDOOM=1'] if args.with_doom else [])))
asm('geekiso.asm' if geek else 'miniiso.asm',name+'.iso','-DEFISIZE='+str(P('ASTRA.EFI').stat().st_size))
print(name,len(names),'commands / manuals, EFI bytes',P('ASTRA.EFI').stat().st_size)
