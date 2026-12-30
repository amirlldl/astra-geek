"""Launch Geek in a local VirtualBox profile with automatic HTTPS and a private home disk."""
from pathlib import Path
import os
import secrets
import struct
import subprocess
import sys
import tempfile
from web_bridge import serve

ROOT = Path(__file__).resolve().parent
PROFILE = ROOT / "VirtualBox"
VBOX = Path(os.environ.get("ProgramFiles", "C:/Program Files")) / "Oracle/VirtualBox/VBoxManage.exe"
NAME = "Astra-Geek-102"
DISK = ROOT / "Home.vdi"
ISO = ROOT / "Astra-Geek-1.02.iso"


def run(*args):
    subprocess.run([VBOX, *args], check=True)


def make_disk():
    """Private disk layout consumed by disk.inc only. Never access a physical disk."""
    if DISK.exists():
        return
    blank = (ROOT / "ASTRA4.DAT").read_bytes()
    if len(blank) != 4194304 or blank[:8] != b"ASTRA04!":
        raise ValueError("Expected ASTRA4.DAT from build.py")
    # Minimal partition metadata and a single contiguous container at cluster 3.
    header = bytearray(1048576 + 2 * 131072)
    struct.pack_into("<B3xII", header, 450, 7, 2048, 63488)
    header[510:512] = b"\x55\xaa"
    volume = memoryview(header)[1048576:]
    volume[3:11] = b"EXFAT   "
    struct.pack_into("<III", volume, 88, 256, 247, 2)
    volume[108:111] = bytes([9, 8, 1])
    volume[510:512] = b"\x55\xaa"
    entry = volume[131072:]
    name = "ASTRA4.DAT"
    entry[:2] = bytes([133, 2])
    entry[32:36] = bytes([192, 3, 0, len(name)])
    struct.pack_into("<Q4xIQ", entry, 40, len(blank), 3, len(blank))
    entry[64] = 193
    entry[66:66+len(name)*2] = name.encode("utf-16le")
    with tempfile.TemporaryDirectory(dir=ROOT) as folder:
        raw = Path(folder) / "home.raw"
        with raw.open("xb") as f:
            f.write(header)
            f.write(blank)
            f.truncate(32*1024*1024)
        run("convertfromraw", raw, DISK, "--format", "VDI")


def launch():
    if not ISO.is_file():
        raise FileNotFoundError("Run python fetch.py and python build.py geek first.")
    if not VBOX.is_file():
        raise FileNotFoundError("VirtualBox not found in Program Files.")
    os.environ["VBOX_USER_HOME"] = str(PROFILE)
    PROFILE.mkdir(exist_ok=True)
    state = PROFILE / NAME / (NAME + ".vbox")
    make_disk()
    if not state.exists():
        run("createvm", "--name", NAME, "--basefolder", PROFILE, "--register")
        run("storagectl", NAME, "--name", "IDE", "--add", "ide")
    bridge = "--bridge" in sys.argv
    pipe = "AstraWeb-" + secrets.token_hex(16)
    run("modifyvm", NAME, "--paravirtprovider", "minimal", "--graphicscontroller", "vboxvga",
        "--memory", "3072", "--firmware", "efi64", "--boot1", "dvd", "--boot2", "none",
        "--boot3", "none", "--boot4", "none", "--nic1", "none" if bridge else "nat", "--nictype1", "82540EM", "--audio-enabled", "on",
        "--audio-controller", "ac97", "--audio-out", "on", "--audio-in", "off",
        "--usb-xhci", "on", "--keyboard", "usb", "--mouse", "ps2", "--uart3", "0x3E8", "4",
        "--uartmode3", "server", "\\\\.\\pipe\\" + pipe)
    if not bridge:
        run("modifyvm", NAME, "--uart3", "off")
    for device, kind, path in [(0, "dvddrive", ISO), (1, "hdd", DISK)]:
        run("storageattach", NAME, "--storagectl", "IDE", "--port", "0",
            "--device", str(device), "--type", kind, "--medium", path)
    run("startvm", NAME, "--type", "headless" if "--test" in sys.argv else "gui")
    if not bridge:
        return
    print("Keep this window open for HTTPS. In Geek type man wget.", flush=True)
    try:
        serve(pipe)
    except BrokenPipeError:
        pass


if __name__ == "__main__":
    launch()
