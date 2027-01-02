"""Build an isolated instrumented replay from an existing Release Ninja tree."""
from pathlib import Path
import shutil, subprocess as sp,sys
src=Path("src")
out=Path(sys.argv[1])
out.mkdir(parents=True,exist_ok=False)
(out/"src/runtime").mkdir(parents=True)
(out/"tools").mkdir()
for p in [*src.glob("*.hpp"),*src.glob("*.inc"),*Path("src/runtime").glob("*.hpp"),
          *map(Path,["tools/frame_replay.cpp","src/triangle.cpp","src/gs_compute.cpp","src/runtime/ipu.cpp","src/runtime/gs_download.cpp","src/frame_capture.cpp"])]:
    shutil.copyfile(p,out/p)
shutil.copyfile("tools/PalPhase41.hpp",out/"src/phase.hpp")
def instrument(path,items):
    p=out/path
    s=p.read_text()
    for needle,phase in items:
        assert s.count(needle)==1,needle
        s=s.replace(needle,needle+" phases::Scope zone"+phase.split("?")[0]+"("+
                    ("ch?phases::vif1:phases::vif0" if phase=="ch" else "phases::"+phase)+");")
    p.write_text('#include "phase.hpp"\n'+s)
instrument("src/graphics_bus.hpp",[("void gif(Bytes b){","gif")])
instrument("src/triangle.cpp",[
("GraphicsBus::vertex(uint64_t xy,bool kick){","vertex"),
("GraphicsBus::triangle(Vertex a,Vertex b,Vertex c){","triangle"),
("GraphicsBus::upload(Bytes data){","upload"),
("GraphicsBus::vif(unsigned ch,Bytes b){","ch"),
("if(op==0x14 || op==0x15){","vu1"),
("if(!local && palHD::enabled && (textured || gs[0]==0xcc)){","selector"),
("RenderTimer render(0x10000+target);","bands"),
("RenderTimer render(unsigned(primReg)|(format<<10));","draw"),
("}else if(!gpu){","strips")])
p=out/"tools/frame_replay.cpp"
s=p.read_text().replace("auto before=g->triangles;","phases::Scope packetZone(phases::packet);auto before=g->triangles;")
s=s.replace("auto video=g->flips", "bool direct,field;{phases::Scope postZone(phases::post);auto video=g->flips").replace("const bool direct=video","direct=video")
s=s.replace("const bool field=", "field=").replace("const auto hdMs=", "} const auto hdMs=")
s=s.replace("auto gpu=gsCompute::counters;","phases::report();auto gpu=gsCompute::counters;")
p.write_text(s)
files=["tools/frame_replay.cpp","src/triangle.cpp","src/gs_compute.cpp","src/runtime/ipu.cpp","src/runtime/gs_download.cpp","src/frame_capture.cpp"]
for f in files:
    sp.run(["clang++","-std=c++20","-O3","-DNDEBUG","-D_DLL","-D_MT","-Xclang","--dependent-lib=msvcrt","-ffp-contract=off","-march=native","-Isrc","-c",f,"-o",Path(f).name+".obj"],cwd=out,check=True)
sp.run(["clang++","-fuse-ld=lld","-nostdlib",*[Path(f).name+".obj" for f in files],"-lkernel32","-luser32","-lgdi32","-o","profile.exe"],cwd=out,check=True)
