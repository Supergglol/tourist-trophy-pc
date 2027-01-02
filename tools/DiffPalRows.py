from pathlib import Path
import csv,sys
report=Path(sys.argv[1])
size=640*512*2*4
with (report/'diff.csv').open('x',newline='') as f:
 w=csv.writer(f)
 w.writerow('capture pixels xmin ymin xmax ymax pages'.split())
 for r in csv.DictReader((report/'report.csv').open()):
  name=r['capture']
  with (Path('build')/(name+'.bin')).open('rb') as src:
   src.seek(-size-4194304,2)
   ref=src.read()
  cur=(report/(name+'.bmp.raw')).read_bytes()
  def values(data):return memoryview(data)[:size].cast('I')
  inds=[i for i,(a,b) in enumerate(zip(values(ref),values(cur))) if a!=b]
  xs=[i%640 for i in inds]
  ys=[i//640 for i in inds]
  pages=[i for i in range(512) if cur[size+8192*i:size+8192*(i+1)]!=ref[size+8192*i:size+8192*(i+1)]]
  w.writerow([name,len(inds),min(xs,default=''),min(ys,default=''),max(xs,default=''),max(ys,default=''),' '.join(map(str,pages))])
