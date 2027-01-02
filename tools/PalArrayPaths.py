"""Array accessor to scalar getter. Conditional on the captured receiver type."""
import struct

# First three callers loop over indices 0..19. The last three request
# the first three fields of one array. Input parsing is outside this test.
calls={0x35afac:0x35aff0,0x35b124:0x35b168,0x35b1f4:0x35b238,
       0x3f6878:0,0x3f68bc:1,0x3f6900:2}
size=(0x436d50,0x436d54,0x436d58,0x436d5c,0x436d60)
prologue=tuple(range(0x436e98,0x436eb0,4))
check=tuple(range(0x436eb4,0x436ec8,4))
success=tuple(range(0x436ed4,0x436ef0,4))
getter=(0x440810,)

def collect(need):
    paths={}
    for pc,control in calls.items():
        loop=control>2
        test=(control,control+8,control+12) if loop else ()
        if loop:first=tuple(range(pc-20,pc+4,4))
        elif control==0:first=(pc-32,pc-28,*range(pc-20,pc+4,4))
        else:first=tuple(range(pc-32,pc+4,4))
        second=tuple(range(pc+8,pc+32,4))
        for seq in (first,second,prologue,size,check,success,getter,test):need.update(seq)
        paths[pc]=(first,second,test)
    return paths

def emit(paths,word,ram,rd,labels,result,results,name):
    def fragment(seq):
        code=''
        for p in seq:
            if rd(p)!=word(p) or rd(p+4)!=word(p+4):raise ValueError(hex(p))
            code+='{\n'+labels[p]+'}\n'
        return '[](Machine& s){\n'+code+'}'
    for a,dst in ((0x5da390,0x436e98),(0x5db2a0,0x440810)):
        if rd(a)!=0 or rd(a+4)!=dst:raise ValueError(hex(a))
    roots=[]
    pos=0x620000
    while (pos:=ram.find(struct.pack('<I',0x5da308),pos))!=-1:
        obj=pos-4
        pos+=4
        if obj%4 or obj+36>len(ram):continue
        begin,end,limit=struct.unpack_from('<III',ram,obj+20)
        if not (0x620000<=begin<end<=limit<=len(ram) and not (begin|end|limit)&3):continue
        if not 3<=(end-begin)//4<=1024:continue
        children=[rd(k) for k in range(begin,end,4)]
        if all(0x620000<=c<len(ram)-20 and not c%4 and rd(c+4)==0x5db238 for c in children):
            roots.append(obj)
    for pc,(first,second,test) in paths.items():
        if word(pc+28)!=0x0040f809:raise ValueError(hex(pc))
        control=calls[pc]
        cases=[obj for obj in roots if not test or rd(obj+24)-rd(obj+20)>=80]
        if not cases:raise ValueError('Missing array witnesses')
        args=','.join(fragment(s) for s in (first,second,prologue,size,check,success,getter))
        guard=fragment((test[0],)) if test else 'nullptr'
        branch=fragment(test[1:]) if test else 'nullptr'
        values=','.join(str(v)+'u' for v in cases)
        result.append(f'arrayCheck("{name}",{pc}u,{control}u,{{{values}}},{args},{guard},{branch});\n')
        results.extend(((pc,name,'array',0x436e98),(pc+28,name,'array',0x440810)))
