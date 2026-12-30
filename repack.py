from pathlib import Path
import hashlib
from astra_git import make
for i,name in enumerate(('photo','audio','video')):
    src=('#define MODE %d\n'%i+Path('media.c').read_text(encoding='ascii')).encode('ascii')
    Path(name+'9.c').write_bytes(src)
    data=make('astra/'+name,name+'.c',hashlib.sha1(src).hexdigest(),
              'Astra 0.9 offline media - run with pkg run '+name,src)
    Path(name+'.apkg').write_bytes(data)
