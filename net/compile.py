"""Build the x64 EFI downloader inside .net-build with Zig 0.13."""
import hashlib
import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

src = Path(__file__).resolve().parent
lw = Path("lwip-STABLE-2_2_1_RELEASE/src")
br = Path("bearssl-0.6")
zig = os.environ.get("ZIG", "zig")
flags = [
    "-target", "x86_64-uefi-msvc", "-ffreestanding", "-fno-builtin",
    "-fno-stack-protector", "-mno-stack-arg-probe", "-mno-red-zone",
    "-Oz", "-ffunction-sections", "-fdata-sections", "-I"+str(src),
    "-I"+str(lw/"include"), "-I"+str(br/"inc"), "-I"+str(br/"src"), "-I.", "-Izlib-1.3.2", "-DZ_SOLO",
    "-DBR_USE_WIN32_RAND=0", "-DBR_USE_WIN32_TIME=0", "-DBR_USE_UNIX_TIME=0",
    "-DBR_USE_URANDOM=0", "-DBR_RDRAND=0", "-DBR_AES_X86NI=0", "-DBR_SSE2=0",
    "-DBR_POWER8=0", "-DBR_LE_UNALIGNED=1", "-DBR_64=1", "-DNDEBUG",
    "-U_MSC_VER", "-Wno-unused-command-line-argument",
]
obj = Path("objects")
obj.mkdir(exist_ok=True)
sources = [*sorted((br/"src").rglob("*.c")), *sorted((lw/"core").glob("*.c")),
           *sorted((lw/"core/ipv4").glob("*.c")), lw/"netif/ethernet.c"]
sources.extend(Path("zlib-1.3.2")/file for file in
               ["inflate.c","inffast.c","inftrees.c","adler32.c","crc32.c","zutil.c"])
dependencies = [*src.rglob("*.h"), Path(__file__)]
modified = max(f.stat().st_mtime_ns for f in dependencies)


def make(path):
    key = hashlib.sha256(str(path).encode()).hexdigest()[:10]
    name = obj / (key + path.stem + ".obj")
    if (path.parent == src or not name.exists() or
            name.stat().st_mtime_ns < max(modified, path.stat().st_mtime_ns)):
        subprocess.run([zig, "cc", *flags, "-c", path, "-o", name], check=True)
    return name


with ThreadPoolExecutor(5) as pool:
    objects = list(pool.map(make, sources))
main = make(src/"web.c")
subprocess.run([zig, "lld-link", "/entry:efi_main", "/subsystem:efi_application",
                "/nodefaultlib", "/opt:ref", "/out:web.efi", main, *objects], check=True)
