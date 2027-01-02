"""Estimate integer motion and A/B/A flicker on fixed PAL regions, 32-bit BMP."""
import csv, struct, sys
from pathlib import Path

def read(path):
    data=Path(path).read_bytes()
    offset=struct.unpack_from('<I',data,10)[0]
    w,h,planes,bits,encoding=struct.unpack_from('<iiHHI',data,18)
    if data[:2]!=b'BM' or (w,abs(h),planes,bits,encoding)!=(1920,1080,1,32,0):
        raise ValueError(path)
    pixels=data[offset:offset+w*abs(h)*4]
    if len(pixels)!=w*abs(h)*4: raise ValueError(path)
    # Weighted luma at sample sites only.
    return pixels,h>0

def sample(frame,points,dx=0,dy=0):
    p,flip=frame
    out=[]
    for x,y in points:
        row=1079-y-dy if flip else y+dy
        i=(row*1920+x+dx)*4
        out.append((29*p[i]+150*p[i+1]+77*p[i+2])>>8)
    return out

def mae(a,b):
    return sum(abs(x-y) for x,y in zip(a,b))/len(a)

def measure(paths,writer):
    history={}
    for path in paths:
        f=read(path)
        for label,x0,y0,w,h in [('active',240,0,1440,1080),('top',275,35,430,155),
                                ('center',720,360,480,490),('bottom',1280,790,350,240)]:
            points=[(x,y) for y in range(y0+5,y0+h-5,max(3,h//35))
                          for x in range(x0+5,x0+w-5,max(3,w//55))]
            current=sample(f,points)
            if label in history:
                prev,older=history[label]
                zero=mae(prev,current)
                best,_,dx,dy=min((mae(prev,sample(f,points,x,y)),abs(x)+abs(y),x,y)
                              for y in range(-4,5) for x in range(-3,4))
                aba=mae(older,current) if older is not None else None
                writer.writerow([Path(path).stem,label,dx,dy,round(zero,3),round(best,3),
                                 round(aba,3) if aba is not None else ''])
            history[label]=(current,history.get(label,(None,))[0])

if __name__=='__main__':
    writer=csv.writer(sys.stdout,lineterminator='\n')
    writer.writerow(['frame','region','dx','dy','mae','aligned_mae','two_frames_mae'])
    measure(sys.argv[1:],writer)
