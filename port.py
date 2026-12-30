"""Inspect Linux binaries without executing them. Stage a flat Astra USB kit."""
import argparse
import hashlib
import io
import mmap
import re
import struct
import tarfile
import urllib.request
import zipfile
from pathlib import Path

MB = 1024**2
GNU = "/lib64/ld-linux-x86-64.so.2"
MUSL = "/lib/ld-musl-x86_64.so.1"


def check(ok, message):
    if not ok:
        raise ValueError(message)


def read_limited(stream, limit):
    data = stream.read(limit + 1)
    check(len(data) <= limit, f"Size exceeds {limit} bytes")
    return data


def source(args):
    if args.input.startswith("https://"):
        check(re.fullmatch(r"https://github\.com/[\w.-]+/[\w.-]+/releases/download/[^?#]+", args.input),
              "Expected a GitHub release URL")
        with urllib.request.urlopen(args.input, timeout=40) as response:
            check(response.url.startswith("https://"), "Requires HTTPS")
            data = read_limited(response, 128 * MB)
    else:
        with open(args.input, "rb") as stream:
            if not args.member and Path(args.input).stat().st_size > 64*MB:
                # Large GUI executables can still be diagnosed without copying them.
                with mmap.mmap(stream.fileno(), 0, access=mmap.ACCESS_READ) as mapped:
                    inspect(mapped)
            data = read_limited(stream, 128 * MB)
    digest = hashlib.sha256(data).hexdigest()
    print("Source SHA256", digest)
    if args.sha256:
        check(args.sha256.lower() == digest, "SHA256 mismatch")
    if not args.member:
        return data
    buf = io.BytesIO(data)
    if zipfile.is_zipfile(buf):
        with zipfile.ZipFile(buf) as archive, archive.open(args.member) as stream:
            return read_limited(stream, 64 * MB)
    buf.seek(0)
    with tarfile.open(fileobj=buf, mode="r|*") as archive:
        for member in archive:
            if member.name == args.member:
                check(member.isfile(), "Expected a regular file")
                with archive.extractfile(member) as stream:
                    return read_limited(stream, 64 * MB)
    raise ValueError("Archive member missing")


def inspect(data, lib=False):
    check(not data.startswith(b"MZ"), "Windows PE requires a Windows runtime. Try Linux x86_64.")
    check(data[:7] == b"\x7fELF\x02\x01\x01", "Requires little-endian ELF64")
    kind, machine, ver, entry, offset = struct.unpack_from("<HHIQQ", data, 16)
    check(machine == 62 and kind in (2, 3) and ver == 1, "Expected x86_64 executable or PIE")
    check(not lib or kind == 3, "Library must be ET_DYN")
    size, stride, count = struct.unpack_from("<HHH", data, 52)
    check((offset, size, stride) == (64, 64, 56) and 1 <= count <= 256, "Unsupported program headers")
    loads, dynamic, interp = [], [], ""
    for i in range(count):
        tag, flags, start, va, _, length, mem, _ = struct.unpack_from("<II6Q", data, 64 + i * 56)
        check(start + length <= len(data), "Truncated segment")
        if tag == 1:
            check(length <= mem, "Bad PT_LOAD")
            loads.append((start, va, length, mem, flags))
        elif tag == 3:
            raw = data[start:start+length]
            check(not interp and raw.endswith(b"\0"), "Bad PT_INTERP")
            interp = raw[:-1].decode("ascii")
        elif tag == 2:
            check(length % 16 == 0 and length <= MB, "Bad PT_DYNAMIC")
            for key, value in struct.iter_unpack("<QQ", data[start:start+length]):
                if key == 0:
                    break
                dynamic.append((key, value))
    base = 4 * MB if kind == 3 else 0
    check(loads and any(s == 0 and n >= 64 + count*56 and
                        (lib or not interp or v+base >= 4*MB) for s,v,n,m,f in loads), "Unmapped headers")
    check(lib or any(f & 1 and v <= entry < v+m for s,v,n,m,f in loads), "Invalid entry")
    needed = []
    for key, value in dynamic:
        if key != 1:
            continue
        table = dict(dynamic).get(5)
        check(table is not None, "Missing DT_STRTAB")
        pos = table + value
        for s,v,n,m,f in loads:
            if v <= pos < v+n:
                begin = s + pos-v
                end = data.find(b"\0", begin, min(begin+95, s+n))
                check(end > begin, "Invalid dependency name")
                name = data[begin:end].decode("ascii")
                check(re.fullmatch(r"[a-zA-Z0-9_+][a-zA-Z0-9_+.-]*", name), "Unsupported SONAME")
                needed.append(name)
                break
        else:
            raise ValueError("Dependency outside ELF")
    print("Interpreter", repr(interp or "none"), "Needed", *needed)
    check(len(data) <= (8 if lib else 64)*MB, f"{len(data)} bytes exceed Astra file limit")
    check(all(2*MB <= base+v and base+v+m <= 128*MB for s,v,n,m,f in loads), "Outside Astra load range")
    check(interp in ("", GNU, MUSL), "Unsupported interpreter")
    return interp, needed


def prepare(args):
    data = source(args)
    interp, needs = inspect(data)
    check(re.fullmatch(r"[A-Za-z0-9_][A-Za-z0-9_.-]{0,14}", args.name), "Use a short USB name")
    loader = GNU.split("/")[-1]
    queue = ([loader] if interp == GNU else []) + needs
    files, commands, seen, missing = {}, [], set(), []
    while queue:
        name = queue.pop(0)
        if name in seen or (interp == MUSL and name == "libc.musl-x86_64.so.1"):
            continue
        seen.add(name)
        path = args.libs/name if args.libs else None
        if name == loader and args.libs and not path.is_file():
            path = args.libs/"ld.so"
        if not path or not path.is_file():
            missing.append(name)
            continue
        with path.open("rb") as stream:
            blob = read_limited(stream, 8*MB)
        print(name, hashlib.sha256(blob).hexdigest())
        _, extra = inspect(blob, True)
        queue.extend(extra)
        short = "ld.so" if name == loader else f"dep{len(files)}.so"
        files[short] = blob
        commands.append(f"libadd {short} {name}")
    check(len(seen) <= 8, f"{len(seen)} libraries exceed 8 slots: {sorted(seen)}")
    check(not missing, "Supply --libs DIR with: " + " ".join(missing))
    check(args.name.lower() not in files, "Name conflicts with dependency")
    files[args.name] = data
    for name in files:
        check(not re.fullmatch(r"(?i)(con|prn|aux|nul|com[0-9]|lpt[0-9])(\..*)?", name) and not name.endswith("."), "Reserved USB name")
    print("Header checks passed. Runtime compatibility still needs testing.")
    print(*commands, "elfinfo "+args.name, "linux "+args.name, sep="\n")
    if args.out:
        check(args.out.is_dir(), "Output directory must exist")
        for name in files:
            dest = args.out/name
            check(not dest.exists(), f"Destination unavailable: {dest}")
        for name, blob in files.items():
            with (args.out/name).open("xb") as f:
                f.write(blob)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("input", help="Local path or GitHub release asset URL")
    parser.add_argument("--member", help="Exact member of tar or zip")
    parser.add_argument("--sha256", help="Digest of original download before unpacking")
    parser.add_argument("--name", default="app")
    parser.add_argument("--libs", type=Path)
    parser.add_argument("--out", type=Path, help="Existing USB root. Omit for report only")
    try:
        prepare(parser.parse_args())
    except (ValueError, KeyError, OSError, struct.error, tarfile.TarError, zipfile.BadZipFile) as exc:
        parser.exit(1, f"Cannot prepare: {exc}\n")
