from pathlib import Path
from tempfile import TemporaryDirectory
import subprocess
import sys

def run(*args, ok=True):
    p = subprocess.run(["out/mipud.exe", *args], capture_output=True, text=True)
    assert p.returncode == (0 if ok else 1), p.stderr
    return p.stdout if ok else p.stderr

with TemporaryDirectory() as tmp:
    root = Path(tmp)
    src = Path("station.mip")
    obj = root / "station.obj"
    lua = root / "station.luau"
    expanded = root / "expanded.mip"
    rows = []
    for line in src.read_text().splitlines():
        if not line or line.startswith("#"):
            continue
        cols = line.split()
        count, *delta = map(int, cols[8:] or ["1","0","0","0"])
        for i in range(count):
            pos = [str(int(x)+i*d) if d else x for x,d in zip(cols[2:5],delta)]
            rows.append(" ".join(cols[:2]+pos+cols[5:8]))
    expanded.write_text("\n".join(rows)+"\n")
    summary = run("check", src)
    assert summary == "ok 7 recipes 61 boxes\n"
    run("obj", src, obj)
    run("obj", expanded, root/"ref.obj")
    assert obj.read_bytes() == (root/"ref.obj").read_bytes()
    assert obj.read_text().count("\nf ") == 366
    run("obj", src, obj, ok=False)
    assert obj.read_bytes() == (root/"ref.obj").read_bytes()
    run("luau", src, lua)
    assert "for i=0,30 do" in lua.read_text()
    for bad in ["", "box x 0 0 0 1 -1 1", "box x 1 1 1 1 1 1 100001 0 0 0", "box x 1 2"]:
        expanded.write_text(bad)
        run("check", expanded, ok=False)
    print("PASS: geometry, loops, validation, overwrite protection")
    if "--tokens" in sys.argv:
        import tiktoken
        enc = tiktoken.get_encoding("o200k_base")
        for label, text in [("expanded", "\n".join(rows)+"\n"), ("recipe",src.read_text()), ("check",summary)]:
            print(label,len(enc.encode(text)))


# Version strings are shared by the CLI, installer and release tag.
version = Path("VERSION").read_text().strip()
assert run("--version").strip() == "MIPUD " + version
assert run().startswith("MIPUD " + version + "\n")

with TemporaryDirectory() as tmp:
    root = Path(tmp)
    for key in ["bridge","tower","stairs"]:
        src = root / (key+".mip")
        run("new",src,key)
        run("new",src,key,ok=False)
        assert run("preview",src)==run("demo",key)
        assert "#" in run("preview",src)
        assert run("info",src) in run("preview",src)
        assert " x" in run("list",src)
        flat = src.with_suffix(".flat")
        small = src.with_suffix(".compact")
        run("expand",src,flat)
        run("compact",flat,small)
        assert small.stat().st_size < flat.stat().st_size
        for f in [src,flat,small]:
            run("obj",f,str(f)+".obj")
        assert len({Path(str(f)+".obj").read_bytes() for f in [src,flat,small]})==1
    run("demo","unknown",ok=False)
    assert "preview" in run("help")
    print("PASS: workshop commands and OBJ round trips")

with TemporaryDirectory() as tmp:
    base = Path(tmp) / "tower"
    base.write_text("legacy file")
    assert "tower.mip" in run("new",base)
    assert base.read_text()=="legacy file"
    assert run("preview",base)==run("demo","tower")
    assert "Already exists" in run("new",base,ok=False)
    assert run("preview",base.with_suffix(".mip"))==run("demo","tower")
