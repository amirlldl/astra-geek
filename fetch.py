"""Restore pinned inputs, never execute a package installer or extract archive paths."""
import hashlib
import io
import re
import tarfile
import urllib.request
from pathlib import Path
from astra_git import make

def digest(data):
    return hashlib.sha256(data).hexdigest()

def get(url):
    print("GET", url, flush=True)
    with urllib.request.urlopen(url, timeout=90) as r:
        return r.read()

def save(name, data, expected):
    if digest(data) != expected:
        raise ValueError(f"{name}: wrong SHA256")
    p = Path(name)
    if p.exists():
        if digest(p.read_bytes()) != expected:
            raise ValueError(f"Local file differs, move it first: {name}")
        return
    p.write_bytes(data)

def main():
    text = Path('PACKAGES.txt').read_text(encoding="utf-8")
    expected = {h:n for h,n in re.findall(r'(?m)^([a-f0-9]{64}) apps\\([^\s]+)',text)}
    if len(expected)!=34:
        raise ValueError('Incomplete manifest')
    Path('apps').mkdir(exist_ok=True)
    missing = {h:n for h,n in expected.items() if not (Path('apps')/n).exists() or digest((Path('apps')/n).read_bytes())!=h}
    extra={}
    for url in re.findall(r'https://dl-cdn\.alpinelinux\.org/[^\s]+\.apk',text):
        isextra=url.split('/')[-1].startswith(('zsh-','libcap2-'))
        if not missing and not isextra:
            continue
        data=get(url)
        with tarfile.open(fileobj=io.BytesIO(data),mode="r:gz",ignore_zeros=True) as apk:
            for member in apk:
                if not member.isfile() or member.size>42000000:
                    continue
                name=member.name.rsplit('/',1)[-1]
                if name in ('zsh','libcap.so.2.78'):
                    extra[name]=apk.extractfile(member).read()
                if not missing or member.size<10:
                    continue
                contents=apk.extractfile(member).read()
                h=digest(contents)
                if h in missing:
                    save(Path('apps')/missing.pop(h),contents,h)
    if missing:
        raise RuntimeError(f"Missing files: {list(missing.values())}")
    package=extra['zsh']+extra['libcap.so.2.78']
    save('ZSH.AST',package,'e7c27e2406fe0d6057afc1e9ea2690447bb9408a18118310e461a6362a5155ed')
    Path('zprefix.bin').write_bytes(package[:1024])
    repo='akhileshthite/3d-donut'
    rev='017edf57781815fe7fc141a5f2c63fb4d4d4677a'
    src=get(f'https://raw.githubusercontent.com/{repo}/{rev}/Donut.c')
    if digest(src)!='c4280049f9acfd28df4065b3206c35f75f176d6c02445d55b0814b99a9589cbe':
        raise ValueError("Donut.c: wrong SHA256")
    Path('donut.apkg').write_bytes(make(repo,'Donut.c',rev,'Upstream '+rev,src))
    print("Dependency checks passed.")

if __name__=="__main__":
    main()
