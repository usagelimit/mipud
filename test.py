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
        assert run("ascii",src)==run("demo",key)
        assert "#" in run("ascii",src)
        assert run("info",src) in run("ascii",src)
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
    assert run("ascii",base)==run("demo","tower")
    assert "Already exists" in run("new",base,ok=False)
    assert run("ascii",base.with_suffix(".mip"))==run("demo","tower")

import struct
import json
with TemporaryDirectory() as tmp:
    root=Path(tmp)
    model=root/"watchtower.mip"
    run("new",model)
    assert model.read_text()==Path("watchtower.mip").read_text()
    count=int(run("check",model).split()[-2])
    assert count>100000
    one,two=root/"one.glb",root/"two.glb"
    run("glb",model,one)
    run("glb",model,two)
    data=one.read_bytes()
    assert data==two.read_bytes()
    magic,ver,length,chunk,kind=struct.unpack_from("<4sIII4s",data)
    assert (magic,ver,length,kind)==(b"glTF",2,len(data),b"JSON")
    doc=json.loads(data[20:20+chunk])
    assert {"Gate","Gallery","Banners","Pennant","Ivy"} <= {n["name"] for n in doc["nodes"]}
    assert sum(i["count"] for i in doc["accessors"][2::3])==count*3
    for verts,idx in zip(doc["accessors"][::3],doc["accessors"][2::3]):
        offset=28+chunk+doc["bufferViews"][1]["byteOffset"]+idx["byteOffset"]
        fmt="<HHH" if idx["componentType"]==5123 else "<III"
        end=offset+idx["count"]//3*struct.calcsize(fmt)
        inds=list(struct.iter_unpack(fmt,data[offset:end]))
        assert all(len(set(t))==3 and max(t)<verts["count"] for t in inds)
        assert len({tuple(sorted(t)) for t in inds})==len(inds)
    run("luau",model,root/"bad.lua",ok=False)
    assert not (root/"bad.lua").exists()
    run("build",model,root/"game")
    run("build",model,root/"game",ok=False)
    assert (root/"game/Emberwatch.exe").read_bytes()==Path("out/player.exe").read_bytes()
    model.write_text("watchtower 3 12 ffbbaa\nquest 9 45\n")
    run("build",model,root/"variant")
    assert (root/"variant/world.dat").read_text().split()[:4]==["12","3","9","45"]
    for invalid in ["watchtower 0 1 111111","quest 1 20","watchtower 4 2 no","cone 1 1 1 1 1 1 1 5 ffffff"]:
        model.write_text(invalid)
        run("check",model,ok=False)
    model.write_text("cone 0 0 0 0 1 0 1 12 aabbcc\ncylinder 0 0 0 1 0 1 .5 8 112233\n")
    assert "56 triangles" in run("info",model)
    print("PASS: GLB topology, deterministic generation, game packaging, validation")
    model.write_text("lathe 0 0 0 32 bbaadd 1 0 .5 1 .75 2\n")
    assert "192 triangles" in run("check",model)
    run("glb",model,root/"lathe.glb")
    assert "lathe" in run("agent")
