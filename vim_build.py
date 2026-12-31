"""Build the Geek editor on Alpine 3.22 x86_64 (build-base ncurses-dev python3)."""
import hashlib
from pathlib import Path
import subprocess
import tarfile
import tempfile
from urllib.request import urlopen

VERSION = "9.1.1566"
URL = f"https://codeload.github.com/vim/vim/tar.gz/refs/tags/v{VERSION}"
SHA = "422e07bf96a548bca278a53c445d0e037f93281c7a3d8a084fd5142bb8adcaa3"
# No SIGEV_THREAD timer support in Geek.
CONFIG = "ac_cv_func_gettimeofday=no CFLAGS=-Os ./configure --with-features=normal --disable-gui --without-x --disable-nls --disable-channel --disable-terminal --disable-gpm --disable-netbeans --with-tlib=ncursesw --with-compiledby=Astra".split()

def main():
    if not Path("/lib/ld-musl-x86_64.so.1").exists():
        raise SystemExit("Build apps/vim-astra on Alpine x86_64 with vim_build.py first (see README).")
    with tempfile.TemporaryDirectory() as work:
        archive = Path(work, "vim.tar.gz")
        with urlopen(URL, timeout=90) as response:
            archive.write_bytes(response.read())
        if hashlib.sha256(archive.read_bytes()).hexdigest() != SHA:
            raise ValueError("Vim source checksum mismatch")
        with tarfile.open(archive) as tar:
            tar.extractall(work, filter="data")
        src = Path(work, f"vim-{VERSION}", "src")
        for cmd in (["env", *CONFIG], ["make", "-j4", "vim"], ["strip", "vim"]):
            subprocess.run(cmd, check=True, cwd=src)
        Path("apps").mkdir(exist_ok=True)
        Path("apps/vim-astra").write_bytes((src / "vim").read_bytes())

if __name__ == "__main__":
    main()
