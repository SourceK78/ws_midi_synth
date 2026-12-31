"""Compile eight 32-sample waveforms into a separate WonderWitch FX."""
import csv
from contextlib import contextmanager
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile
import time

ROOT = Path(__file__).resolve().parent

def compile_bank(path):
    with path.open(encoding="utf-8-sig", newline="") as f:
        rows = list(csv.reader(f))
    if len(rows) != 21 or rows[0] != ["name"] + list(map(str, range(32))):
        raise ValueError("Expected name,0,...,31 and 20 rows")
    return compile_rows(rows[1:])


def validated(rows):
    if len(rows) != 20:
        raise ValueError("Expected 20 slots")
    names, packed = [], []
    for i, row in enumerate(rows, 24-len(rows)):
        name = row[0].strip().upper() if row else ""
        if not re.fullmatch("[A-Z0-9]{1,8}", name) or name in names or name in ("NOISE","SINE","SQUARE","TRI","SAW"):
            raise ValueError(f"USER {i}: unique 1-8 letter/digit name required")
        values = list(map(int, row[1:]))
        if len(values) != 32 or min(values) < 0 or max(values) > 15 or min(values) == max(values):
            raise ValueError(f"USER {i}: expected 32 varying samples in 0..15")
        names.append(name)
        packed.append(bytes(a+16*b for a,b in zip(values[::2],values[1::2])))
    return list(zip(names,packed))


def compile_rows(rows):
    entries = validated(rows)
    names = [n for n,_ in entries]
    waves = ["{" + ",".join(f"0x{x:02x}" for x in data) + "}" for _,data in entries]
    return ("static unsigned char userWave[20][16]={\n" + ",\n".join(waves) +
            "\n};\n#define USER_NAMES " + ",".join('"'+n+'"' for n in names) + "\n")

def publish(fx, out):
    target = out / fx.name
    for attempt in range(4):
        try:
            return fx.replace(target)
        except PermissionError:
            if attempt == 3:
                break
            time.sleep(.2)
    # Keep the WonderWitch filename even if the previous file is in use.
    folder = Path(tempfile.mkdtemp(prefix="bank_", dir=out))
    return fx.replace(folder / fx.name)


@contextmanager
def operation(label, path):
    try:
        yield
    except OSError as exc:
        raise RuntimeError(f"{label}\n{path}\n{exc}") from exc


def build(header, out=None):
    if out is None:
        out = ROOT / "custom"
    with operation("出力フォルダの作成", out):
        out.mkdir(parents=True, exist_ok=True)
    search = r"C:\WWitch\bin;C:\WWitch\lsic86ww\bin;" + os.environ["PATH"]
    env = dict(os.environ, PATH=search)
    with operation("一時フォルダの作成", out):
        temp = tempfile.TemporaryDirectory(dir=out, ignore_cleanup_errors=True)
    with temp as tmp:
        work = Path(tmp)
        for p in (ROOT.parent/"src").iterdir():
            if p.is_file() and p.suffix in (".c",".h",".cf"):
                with operation("ソースのコピー", p):
                    shutil.copyfile(p, work/p.name)
        with operation("波形データの書き込み", work/"user_bank.h"):
            (work/"user_bank.h").write_text(header, encoding="ascii")
        for name, args in (("lcc86", ["-k-M","-o","ws_midi_synth.bin","ws_midi_synth.c"]),
                           ("mkfent", ["ws_midi_synth.cf"])):
            exe = shutil.which(name + ".exe", path=search)
            if not exe:
                raise FileNotFoundError(name + ".exe が見つかりません。SDKとPATHを確認してください。")
            with operation(f"{name} の起動", exe):
                result = subprocess.run([exe, *args], cwd=work, env=env, capture_output=True,
                                    creationflags=subprocess.CREATE_NO_WINDOW)
            if result.returncode:
                detail = (result.stdout + result.stderr).decode("mbcs","replace")
                raise RuntimeError(f"{name} ({result.returncode})\n{detail[-1200:]}")
        with operation("FXの保存", out/"ws_midi_synth.fx"):
            return publish(work/"ws_midi_synth.fx", out)


def main():
    header = compile_bank(Path(sys.argv[1]) if len(sys.argv)>1 else ROOT/"user_bank.csv")
    print(build(header))


if __name__ == "__main__":
    main()
