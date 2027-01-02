"""Mide tramos de Arcade con aceleración y giro. No escribe en la tarjeta."""
import argparse, csv, hashlib, os, re, shutil, statistics, subprocess
from pathlib import Path

root = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("courses", nargs="*", type=int, help="Desplazamientos desde Tsukuba")
parser.add_argument("--source", type=Path, default=root/"build/ee70/Ultra70")
parser.add_argument("--reference", type=Path, help="Directorio de resultados con la misma ruta y entradas")
parser.add_argument("--require-30", action="store_true",help="Devuelve 2 si algún intervalo supera 33,33 ms")
parser.add_argument("--sync-gs", action="store_true", help="Control con la cola de dibujo desactivada")
parser.add_argument("--trial", type=int, default=0, help="Identificador numérico para una pasada independiente")
args = parser.parse_args()
game = "Tourist Trophy.exe"
binary = args.source/game
fingerprint = hashlib.sha256(binary.read_bytes()).hexdigest()[:16]
label=fingerprint+("-sync" if args.sync_gs else "")+(f"-{args.trial}" if args.trial else "")
out = root/"build"/"track-fps"/label
out.mkdir(parents=True, exist_ok=True)
summary = out/"tracks.csv"

def measure(course):
    if not 0 <= course <= 100:
        raise ValueError(course)
    folder = out/str(course)
    folder.mkdir(exist_ok=True)
    log = folder/"PAL-Logs"/"desktop-boot.log"
    delay = 45*course
    begin = 2517+delay
    end = begin+233
    if not log.exists() or f"CORE capture limit {end}".encode() not in log.read_bytes():
        if not (out/game).exists():
            shutil.copyfile(binary, out/game)
        if hashlib.sha256((out/game).read_bytes()).hexdigest()[:16]!=fingerprint:
            raise RuntimeError("La copia de prueba no corresponde al ejecutable")
        (out/"Graphics.ini").write_text("[Graphics]\nMode=Ultra rendimiento\n", encoding="ascii")
        env = {k:v for k,v in os.environ.items() if not k.startswith("TT_")}
        if args.sync_gs:
            env["TT_SYNC_GS"]="1"
        env.update(TT_DISC=str(root/"Tourist Trophy TRRS.iso"), TT_LANGUAGE="es",
                   TT_TEST_THROTTLE="1", TT_TEST_COURSE_STEPS=str(course), TT_TEST_BIKE_STEPS="0",
                   TT_TEST_STEER_AT="2496", TT_TEST_STEER="16000", TT_TEST_FLIPS=str(end),
                   TT_DESKTOP_BURST="120", TT_DESKTOP_FRAMES=f"{begin},{begin+117},{end}")
        counters=[out/"PAL-Logs"/name for name in ("pal-timing.log","pal-vif.log")]
        offsets=[p.stat().st_size if p.exists() else 0 for p in counters]
        subprocess.run([out/game,"--route-test"],env=env,cwd=out,check=True,
                       creationflags=subprocess.CREATE_NO_WINDOW,timeout=900)
        log.parent.mkdir(exist_ok=True)
        for path,offset in zip(counters,offsets):
            with path.open("rb") as stream:
                stream.seek(offset)
                (log.parent/path.name).write_bytes(stream.read())
        for name in [*(f"desktop-{i}.bmp" for i in (begin,begin+117,end)),"desktop-boot.log"]:
            (out/"PAL-Logs"/name).replace(log.parent/name)
    text = log.read_text(encoding="utf-8",errors="replace")
    tracks = set(re.findall(r"^CORE lookup (tt[^\s]+)\.ad$",text,re.M))
    if (len(tracks)!=1 or "native_fast 1" not in text or "Test steer 16000" not in text
        or "Test pad 2500 4096" not in text or f"CORE capture limit {end}" not in text
        or text.count("Selector tap 1390 flip ")!=course or "fault " in text):
        raise ValueError(f"Ruta sin confirmar {course}: {tracks}")
    times = {int(i):float(wait)+float(work) for i,wait,work in re.findall(
        r"RouteWork (\d+) .*?wait_ms ([\d.]+) work_ms ([\d.]+)",text)}
    ms = [times[i] for i in range(begin+1,end+1)]
    images = [(log.parent/f"desktop-{i}.bmp").read_bytes() for i in (begin,begin+117,end)]
    if len(set(images))<3 or any(len(img)!=1310774 for img in images):
        raise ValueError("Captura repetida o formato incorrecto")
    if args.reference:
        ref=args.reference/str(course)/"PAL-Logs"
        for i in (begin,begin+117,end):
            name=f"desktop-{i}.bmp"
            if (ref/name).read_bytes()!=(log.parent/name).read_bytes():
                raise ValueError(f"Imagen distinta en {course}, flip {i}")
        def checkpoints(folder):
            data=(folder/"pal-timing.log").read_text()
            return re.findall(r"flip (\d+) steps (\d+)",data)
        steps=checkpoints(log.parent)
        if not steps or steps!=checkpoints(ref):
            raise ValueError(f"Simulación distinta en {course}")
        print(f"Selector {course}: 3 capturas y {len(steps)} puntos EE idénticos")
    return dict(selector=course,track=tracks.pop(),start=begin,end=end,
                fps=round(1000/statistics.mean(ms),2),p95_ms=round(sorted(ms)[221],2),
                over_budget=sum(x>1000/30 for x in ms),frames=len(ms))

seen = {}
failed = []
tested = set()
if summary.is_file():
    with summary.open(newline="",encoding="utf-8") as f:
        seen={int(row["selector"]):row for row in csv.DictReader(f)}
for index in args.courses or range(101):
    row = measure(index)
    print(row,flush=True)
    if not args.courses and index and row["track"]==seen[0]["track"]:
        print("El selector ha vuelto al circuito inicial. Revisar variantes.")
        break
    tested.add(row["track"])
    if row["over_budget"]:
        failed.append(row["track"])
    seen[index] = row
    with summary.with_suffix(".tmp").open("w",newline="",encoding="utf-8") as f:
        writer=csv.DictWriter(f,fieldnames=row)
        writer.writeheader()
        writer.writerows(seen.values())
    summary.with_suffix(".tmp").replace(summary)
print(f"{len(tested)} circuitos distintos medidos por guion. No se verifican vueltas completas.")
if failed:
    print("Con intervalos por debajo de 30 FPS: "+", ".join(sorted(set(failed))))
    if args.require_30:
        raise SystemExit(2)
