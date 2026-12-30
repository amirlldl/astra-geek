"""Windows side of the Geek Web COM3 adapter. No host files or credentials."""
import http.client
import ipaddress
import re
import socket
import ssl
import struct
import sys
import time
from urllib.parse import urljoin, urlsplit

LIMIT = 65536
AGENT = 'AstraGeek/1.01 (https://github.com/amirlldl/astra-geek)'


def fetch(url):
    deadline = time.monotonic() + 22
    for _ in range(5):
        if not re.fullmatch(r'[!-~]{1,2048}', url) or '\\' in url:
            return 901, b''
        u = urlsplit(url)
        if u.scheme != 'https' or u.port not in (443, None) or u.username is not None or not u.hostname:
            return 901, b''
        if not re.fullmatch(r'[A-Za-z0-9.-]+', u.hostname):
            return 901, b''
        # Connect only to an approved public IP, keeping the hostname for TLS/SNI.
        answers = socket.getaddrinfo(u.hostname, 443, socket.AF_INET, socket.SOCK_STREAM)
        addr = answers[0][4][0]
        ip = ipaddress.ip_address(addr)
        if not ip.is_global or ip.is_multicast or ip.is_reserved:
            return 901, b''
        budget = deadline - time.monotonic()
        if budget < 1:
            return 902, b''
        context = ssl.create_default_context()
        conn = http.client.HTTPSConnection(u.hostname, timeout=min(budget, 12), context=context)
        try:
            with socket.create_connection((addr,443), timeout=min(budget, 10)) as raw:
                conn.sock = context.wrap_socket(raw, server_hostname=u.hostname)
                conn.sock.settimeout(min(budget, 10))
                path = (u.path or '/') + ('?' + u.query if u.query else '')
                conn.request('GET', path, headers={'User-Agent': AGENT, 'Accept-Encoding': 'identity', 'Connection':'close'})
                with conn.getresponse() as r:
                    if r.status in (301,302,303,307,308) and r.getheader('Location'):
                        url = urljoin(url, r.getheader('Location'))
                        continue
                    if r.status != 200:
                        return r.status, b''
                    if r.length is not None and r.length > LIMIT:
                        return 413,b''
                    if r.getheader('Content-Encoding','identity') != 'identity':
                        return 903,b''
                    expected = r.length
                    data = bytearray()
                    while len(data) <= LIMIT:
                        if time.monotonic() > deadline:
                            return 902,b''
                        chunk = r.read1(min(8192,LIMIT+1-len(data)))
                        if not chunk:
                            break
                        data.extend(chunk)
                    if len(data)>LIMIT:
                        return 413,b''
                    if not data or (expected is not None and expected != len(data)):
                        return 904,b''
                    return 200,bytes(data)
        finally:
            conn.close()
    return 905,b''


def respond(url):
    try:
        status,data=fetch(url)
    except (ValueError,OSError,http.client.HTTPException):
        status,data=900,b''
    code=status
    if data:
        code=2166136261
        for b in data:
            code=((code^b)*16777619)&0xffffffff
    print('HTTPS',status,len(data),'bytes',flush=True)
    return struct.pack('<4sII',b'AW01',len(data),code)+data


def serve(name):
    if not re.fullmatch(r'AstraWeb-[a-f0-9]+',name):
        raise ValueError('Invalid pipe')
    for _ in range(150):
        try:
            pipe=open('\\\\.\\pipe\\'+name,'r+b',buffering=0)
            break
        except OSError:
            time.sleep(.1)
    else:
        raise OSError('COM3 unavailable')
    with pipe:
        while True:
            line=pipe.readline(512)
            if not line:
                return
            if line.startswith(b'https://') and line.endswith(b'\n'):
                frame=respond(line[:-1].decode('ascii','replace'))
                for i in range(0,len(frame),128):
                    pipe.write(frame[i:i+128])
                    time.sleep(.003)


if __name__=='__main__':
    try:
        serve(sys.argv[1])
    except BrokenPipeError:
        pass
