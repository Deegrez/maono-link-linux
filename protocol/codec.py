"""Offline vectors only. No device I/O. Python 3.9+."""
from struct import pack,unpack_from
from pathlib import Path
import json
def frame(op,*words):
    body=pack('<BHBB',196,7+2*len(words),0,op)+pack('<'+'H'*len(words),*words)
    if len(body)>61:raise ValueError("oversize")
    return (b'K'+body+pack('<H',-sum(body)&65535)).ljust(64,b'\0')
def decode(p):
    if len(p)!=64 or p[:2]!=b'K\xc4' or p[4]!=0:raise ValueError("header")
    n=unpack_from('<H',p,2)[0]
    if not 7<=n<=63 or n%2==0:raise ValueError("length")
    if (sum(p[1:n-1])+unpack_from('<H',p,n-1)[0])&65535:raise ValueError("checksum")
    return p[5],unpack_from('<'+'H'*((n-7)//2),p,6)
def reply(p,op,addr,count=1):
    code,w=decode(p)
    if code==op==4 and count==1 and len(w)==2 and w[0]==addr:return w[1:]
    if code==op==6 and 1<=count<=26 and len(w)==2+count and w[:2]==(addr,count):return w[2:]
    raise ValueError("unexpected reply")
def eq(mode,gains,flags=False):
    # gains are signed tenths of a dB in order Basic 3 then Advanced 7.
    if mode not in (4,20) or len(gains)!=10 or any(type(g)!=int or abs(g)>120 for g in gains):raise ValueError("EQ")
    words=[0x2025,mode]
    for j,g in enumerate(gains):
        words.extend((0x203e +5*j+(0 if flags else 3),int(mode==(4 if j<3 else 20)) if flags else 2000+g))
    return frame(3,*words)
def test():
    vectors=json.loads(Path(__file__).with_name('vectors.json').read_text())
    for name,row in vectors.items():
        p=bytes.fromhex(row['hex'])
        assert frame(row['op'],*row['words'])==p
        assert decode(p)==(row['op'],tuple(row['words']))
        for q in (p[:-1],p[:6]+bytes([p[6]^1])+p[7:],p[:2]+b'\xff\xff'+p[4:]):
            try:decode(q)
            except ValueError:continue
            raise AssertionError(name)
    for k,a,v in [('fw_reply',11,(1,2,9)),('dsp_reply',16,(7,2,0))]:
        assert reply(bytes.fromhex(vectors[k]['hex']),6,a,3)==v
    for m in (4,20):
        for f in (False,True):
            assert eq(m,[-10,0,0,-40,-20,-10,0,20,10,-10],f).hex(' ')==vectors[f'eq_{m}_{int(f)}']['hex']
    print('OK',len(vectors),'vectors')
if __name__=='__main__':test()
