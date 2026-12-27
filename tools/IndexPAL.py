"""Verify the disc bootstrap, index local analysis and query a single address."""
from pathlib import Path
import argparse, hashlib, json, os, re, sqlite3, struct

ROOT = Path(__file__).resolve().parents[1]
BUILD = ROOT/'build'
def sha(path):
    with path.open('rb') as f:
        return hashlib.file_digest(f,'sha256').hexdigest()

def verify(reference=False):
    with Path(os.getenv('TT_DISC',ROOT/'Tourist Trophy TRRS.iso')).open('rb') as iso:
        def read(block,size):
            iso.seek(block*2048)
            return iso.read(size)
        pvd=read(16,2048)
        if pvd[1:6]!=b'CD001': raise ValueError('ISO9660')
        def extent(record):
            return struct.unpack_from('<I',record,2)[0],struct.unpack_from('<I',record,10)[0]
        directory=read(*extent(pvd[156:]))
        entries={}
        i=0
        while i<len(directory):
            n=directory[i]
            if not n:
                i=(i//2048+1)*2048
                continue
            rec=directory[i:i+n]
            name=rec[33:33+rec[32]].split(b';')[0]
            entries[name]=extent(rec)
            i+=n
        cnf=read(*entries[b'SYSTEM.CNF'])
        name=re.search(rb'BOOT2\s*=\s*cdrom0:[\\/]+([^;]+)',cnf,re.I)[1]
        if name!=b'SCES_533.72': raise ValueError(name)
        elf=read(*entries[name])
        digest=hashlib.sha256(elf).hexdigest()
        if digest!=sha(BUILD/name.decode()): raise ValueError('SCES distinto de la ISO')
        print(name.decode(),digest[:16])
        if reference:
            log=ROOT/'.tt-local/reference/logs/emulog.txt'
            entry=struct.unpack_from('<I',elf,24)[0]
            with log.open(encoding='latin1') as f:
                for line in f:
                    m=re.search(r'SCES_533\.72;1\) Game CRC = (0x[0-9A-Fa-f]+), EntryPoint = (0x[0-9A-Fa-f]+)',line)
                    if m and int(m[2],16)==entry and int(m[1],16)==0xca9aa903:
                        print('PCSX2',m[1],hex(entry))
                        break
                else: raise ValueError('Referencia PCSX2 distinta o ausente')

def schema(db):
    db.executescript("""
    CREATE TABLE IF NOT EXISTS image(id TEXT PRIMARY KEY, digest TEXT, generation TEXT);
    CREATE TABLE IF NOT EXISTS functions(image TEXT,addr INTEGER,name TEXT,last INTEGER,body TEXT,
      PRIMARY KEY(image,addr));
    CREATE INDEX IF NOT EXISTS names ON functions(name);
    CREATE TABLE IF NOT EXISTS refs(image TEXT,src INTEGER,dst INTEGER,kind TEXT,
      PRIMARY KEY(image,src,dst,kind));
    CREATE INDEX IF NOT EXISTS callers ON refs(image,dst);
    CREATE TABLE IF NOT EXISTS labels(image TEXT,addr INTEGER,kind TEXT,name TEXT,
      PRIMARY KEY(image,addr,kind,name));
    CREATE TABLE IF NOT EXISTS blocks(image TEXT,addr INTEGER,PRIMARY KEY(image,addr));
    CREATE VIEW IF NOT EXISTS calls AS
        SELECT image,src,dst,kind FROM refs WHERE kind LIKE '%CALL%';
    """)

def main():
    p=argparse.ArgumentParser()
    p.add_argument('--image',choices=['core','boot'],default='core')
    p.add_argument('--cached')
    p.add_argument('--verify',action='store_true')
    p.add_argument('--reference',action='store_true')
    p.add_argument('--prepare',action='store_true')
    p.add_argument('--import-json',type=Path)
    p.add_argument('--addr',type=lambda x:int(x,16))
    p.add_argument('--limit',type=int,default=1200)
    args=p.parse_args()
    if args.verify or args.reference:
        verify(args.reference)
        if not (args.prepare or args.import_json or args.addr or args.cached): return
    image=args.image
    digest=sha(BUILD/('core-local.bin' if image=='core' else 'SCES_533.72'))
    if args.prepare:
        if image!='core': return
        out=BUILD/('CORE_'+digest[:16]+'.bin')
        with (BUILD/'core-local.bin').open('rb') as src, out.with_suffix('.tmp').open('wb') as dst:
            for offset,addr,size in [(308,0x100000,0x47c5b0),(4703980,0x57c600,0xa2d7c)]:
                src.seek(offset-8)
                if struct.unpack('<II',src.read(8))!=(addr,size): raise ValueError('CORE segments')
                dst.seek(addr-0x100000)
                while size:
                    chunk=src.read(min(size,65536))
                    if not chunk: raise EOFError
                    dst.write(chunk)
                    size-=len(chunk)
        out.with_suffix('.tmp').replace(out)
        print(out.name)
        return
    with sqlite3.connect(ROOT/'FUNCTIONS.db',timeout=30) as db:
        schema(db)
        if args.cached and not db.execute('SELECT 1 FROM image WHERE id=? AND digest=? AND generation=?',
                                         (image,digest,args.cached)).fetchone():
            raise SystemExit(2)
        if args.import_json:
            with args.import_json.open(encoding='utf8') as f:
                header=json.loads(next(f))
                if header['digest'].lower()!=digest: raise ValueError('imagen obsoleta')
                version=(digest,header['generation'])
                if db.execute('SELECT digest,generation FROM image WHERE id=?',(image,)).fetchone()!=version:
                    for table in ('functions','labels','refs','blocks'):
                        db.execute(f'DELETE FROM {table} WHERE image=?',(image,))
                    db.execute('REPLACE INTO image VALUES(?,?,?)',(image,*version))
                for line in f:
                    row=json.loads(line)
                    if 'fn' in row:
                        db.execute('INSERT INTO functions VALUES(?,?,?,?,?) ON CONFLICT(image,addr) DO UPDATE SET name=excluded.name,last=excluded.last,body=coalesce(excluded.body,functions.body)',
                                   (image,row['fn'],row['name'],row['last'],row.get('body')))
                    elif 'src' in row:
                        db.execute('INSERT OR IGNORE INTO refs VALUES(?,?,?,?)',(image,row['src'],row['dst'],row['kind']))
                    else:
                        db.execute('INSERT OR IGNORE INTO labels VALUES(?,?,?,?)',(image,row['addr'],row['kind'],row['name']))
        if not db.execute('SELECT 1 FROM image WHERE id=? AND digest=?',(image,digest)).fetchone():
            raise SystemExit('Ejecuta AnalyzePAL con la imagen actual')
        if image=='core' and args.addr is None:
            from InventoryPal import pcs, units
            files=[BUILD/(unit+'.inc') for unit in [*units,'core_catalog']]
            if all(f.is_file() for f in files):
                indexed=set()
                for f in files:
                    entries=pcs(f)
                    if not entries: raise ValueError(f'Grafo vacío en {f.name}')
                    indexed.update(entries)
                db.execute("DELETE FROM blocks WHERE image='core'")
                db.executemany("INSERT INTO blocks VALUES('core',?)",((pc,) for pc in sorted(indexed)))
            else:
                print('Compilación incompleta. Se conserva el índice anterior de bloques.')
        if args.addr is not None:
            row=db.execute('SELECT addr,name,body FROM functions WHERE image=? AND addr<=? AND last>=? ORDER BY addr DESC LIMIT 1',(image,args.addr,args.addr)).fetchone()
            if not row or (args.cached and not row[2]): raise SystemExit(2)
            print(hex(row[0]),row[1],(row[2] or 'sin pseudocódigo').replace('\r','')[:args.limit])
            print('xref',*[hex(r[0]) for r in db.execute('SELECT src FROM refs WHERE image=? AND dst=? LIMIT 8',(image,row[0]))])
        else:
            for table in ('functions','refs','labels','blocks'):
                print(table,db.execute(f'SELECT count(*) FROM {table} WHERE image=?',(image,)).fetchone()[0])
if __name__=='__main__': main()
