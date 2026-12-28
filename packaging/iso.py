"""Write a Type 1 AppImage. ISO9660 reserves the first 32 KiB for the ELF launcher."""
import ctypes as c
import os, subprocess, json
from pathlib import Path
lib=c.CDLL('libarchive.so.13')
P=c.c_void_p
def fn(name, res, *args):
    f=getattr(lib,'archive_'+name)
    f.argtypes=args
    f.restype=res
    return f
def write(name,*args):
    if fn('write_'+name,c.c_int,P,*(t for t,v in args))(a,*(v for t,v in args))<0:
        raise RuntimeError(fn('error_string',c.c_char_p,P)(a))
a=fn('write_new',P)()
tmp=Path(os.environ['TMPDIR'])
root=tmp/'AppDir'
iso=tmp/'image.iso'
write('set_format_iso9660')
write('open_filename',(c.c_char_p,bytes(iso)))
files=[]
for p in sorted(root.rglob('*')):
    path=str(p.relative_to(root))
    ent=fn('entry_new',P)()
    data=p.read_bytes() if p.is_file() else b''
    for key,t,val in [('pathname',c.c_char_p,path.encode()),('mode',c.c_uint,p.stat().st_mode),('size',c.c_longlong,len(data))]:
        fn('entry_set_'+key,None,P,t)(ent,val)
    write('header',(P,ent))
    if data:
        if fn('write_data',c.c_ssize_t,P,c.c_char_p,c.c_size_t)(a,data,len(data))!=len(data):
            raise RuntimeError(path)
    files.append((path,data,p.stat().st_mode&0o755,p.is_dir()))
    fn('entry_free',None,P)(ent)
write('close')
write('free')
image=bytearray(iso.read_bytes())
assert image[32769:32774]==b'CD001'
with (tmp/'entries.h').open('w') as f:
    for name,data,mode,isdir in files:
        offset=image.index(data,32768) if data else 0
        print('{%s,%d,%d,%d,%d},'%(json.dumps(name),offset,len(data),mode,isdir),file=f)
subprocess.run(['gcc','-Os','-s','-I',str(tmp),'packaging/runtime.c','-o',str(tmp/'runtime')],check=True)
elf=(tmp/'runtime').read_bytes()
assert len(elf)<=32768
image[:len(elf)]=elf
image[8:11]=b'AI\x01'
out=Path('release/Maono-Link-Linux-1.0.0-x86_64.AppImage')
out.write_bytes(image)
out.chmod(0o755)
