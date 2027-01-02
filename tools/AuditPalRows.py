"""Compare presentation, raw GS state and historical packet evidence separately."""
import csv, os, re, subprocess, sys
from pathlib import Path

exe, reference, output = map(Path, sys.argv[1:])
output.mkdir(exist_ok=False)
env={k:v for k,v in os.environ.items() if not k.startswith('TT_')}
env.update(TT_REPLAY_HD='1', TT_REPLAY_RAW='1', TT_TRACE_ROWS='1')
with (output/'report.csv').open('x',newline='') as f:
 w=csv.writer(f)
 w.writerow('capture state original same_raw same_field same_hd rows page byte last_packet ms'.split())
 for r in csv.DictReader((reference/'summary.csv').open()):
  source=Path('build')/r['capture']
  name=source.stem
  target=output/(name+'.bmp')
  ref=reference/(name+'-0.bmp')
  def play(extra=None):
   p=subprocess.run([exe,source,target],env=env|(extra or {}),capture_output=True,text=True,timeout=60)
   assert p.returncode in (0,2),p.stderr
   return p.stderr+p.stdout
  log=play()
  def same(ext):
   return Path(str(target)+ext).read_bytes()==Path(str(ref)+ext).read_bytes()
  flags=[same(ext) for ext in ('.raw','','.1080.bmp')]
  diff=re.search(r'page (\d+) byte (\d+)',log)
  watch=''
  if diff:
   page,byte=map(int,diff.groups())
   watch=play(dict(TT_WATCH_BYTE=str(page*8192+byte)))
   assert same('.raw')==flags[0]
  packets=re.findall(r'watch byte \d+ packet (\d+) ',watch)
  (output/(name+'.log')).write_text(log+watch)
  state=''.join(re.search(r'rgb_equal (\d) vram_equal (\d)',log).groups())
  w.writerow([name,state,r['before_rgb_vram'],*flags,
    next(iter(re.findall(r'matched (\d+)',log)),0),*(diff.groups() if diff else ('','')),
    packets[-1] if packets else '',sum(float(x) for x in re.findall(r'(?:replay|hd_post)_ms (\S+)',log))])
