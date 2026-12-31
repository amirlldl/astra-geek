"""Download pinned lwIP and BearSSL sources and encode the curl Mozilla CA bundle."""
import hashlib, tarfile, zipfile, urllib.request
from pathlib import Path as P
from cryptography import x509
from cryptography.hazmat.primitives.asymmetric import rsa, ec
from cryptography.hazmat.primitives.serialization import Encoding, PublicFormat

def obtain(name,url,expected=None):
    f=P(name)
    if not f.exists():
        with urllib.request.urlopen(url,timeout=90) as r:
            data=r.read()
        if expected and hashlib.sha256(data).hexdigest()!=expected:
            raise ValueError(name)
        f.write_bytes(data)
    if expected and hashlib.sha256(f.read_bytes()).hexdigest()!=expected:
        raise ValueError('Wrong SHA256: '+name)
    return f

# The separate EFI boot service driver is built from unmodified iPXE.
# Keep the driver's source out of the Astra kernel translation units.
if not P('nic.efidrv').exists():
    import subprocess, shutil
    archive=obtain('ipxe-2.0.0.tar.gz',
        'https://codeload.github.com/ipxe/ipxe/tar.gz/refs/tags/v2.0.0',
        '9ed6d029be901a0ccc87cb2e5f9c774620f30f84ebdd507c6dd3e1e6229b7bd5')
    with tarfile.open(archive) as t:
        t.extractall(filter='data')
    src=P('ipxe-2.0.0/src')
    target='bin-x86_64-efi/realtek--intel.efidrv'
    subprocess.run(['make','-j4',target],cwd=src,check=True)
    shutil.copyfile(src/target,'nic.efidrv')
lw=obtain('lwip.zip','https://codeload.github.com/lwip-tcpip/lwip/zip/refs/tags/STABLE-2_2_1_RELEASE','2fdef2de21a907f7d590e91d46ff041e2bd0407f0ab1e82c37d7d39d60cbfd78')
br=obtain('bear.tar.gz','https://www.bearssl.org/bearssl-0.6.tar.gz','6705bba1714961b41a728dfc5debbe348d2966c117649392f8c8139efc83ff14')
z=obtain('zlib.tar.gz','https://zlib.net/fossils/zlib-1.3.2.tar.gz','bb329a0a2cd0274d05519d61c667c062e06990d72e125ee2dfa8de64f0119d16')
if not P('zlib-1.3.2/inflate.c').exists():
    with tarfile.open(z) as t: t.extractall(filter='data')
if not P('lwip-STABLE-2_2_1_RELEASE/src').exists():
    with zipfile.ZipFile(lw) as z: z.extractall()
if not P('bearssl-0.6/src').exists():
    with tarfile.open(br) as t: t.extractall(filter='data')
ca=obtain('ca.pem','https://curl.se/ca/cacert.pem')
def buf(d):
    if isinstance(d,int):d=d.to_bytes((d.bit_length()+7)//8,'big')
    return '(unsigned char[]){'+','.join(map(str,d))+'},'+str(len(d))
anchors=[]
for cert in x509.load_pem_x509_certificates(ca.read_bytes()):
    key=cert.public_key()
    if isinstance(key,rsa.RSAPublicKey):
        nums=key.public_numbers()
        detail='BR_KEYTYPE_RSA,{.rsa={'+buf(nums.n)+','+buf(nums.e)+'}}'
    elif isinstance(key,ec.EllipticCurvePublicKey) and key.curve.name in ('secp256r1','secp384r1','secp521r1'):
        detail='BR_KEYTYPE_EC,{.ec={BR_EC_'+key.curve.name+','+buf(key.public_bytes(Encoding.X962,PublicFormat.UncompressedPoint))+'}}'
    else:continue
    anchors.append('{{'+buf(cert.subject.public_bytes())+'},BR_X509_TA_CA,{'+detail+'}}')
if not anchors:raise ValueError('No trust anchors')
P('anchors.h').write_text('static const br_x509_trust_anchor anchors[]={\n'+',\n'.join(anchors)+'\n};\n')
print(len(anchors),'root CAs')
