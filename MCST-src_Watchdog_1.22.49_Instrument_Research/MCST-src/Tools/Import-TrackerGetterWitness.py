"""Import an exact getter witness from an independently supported historical DLL.
Never loads or executes the DLL. Run with Watchdog/bridge stopped.
"""
import argparse, struct, pathlib, shutil, datetime

def extract(data):
    def u(fmt, off): return struct.unpack_from('<'+fmt,data,off)[0]
    if data[:2]!=b'MZ': raise ValueError('Not a PE file')
    pe=u('I',60)
    if data[pe:pe+4]!=b'PE\0\0' or u('H',pe+4)!=0x8664: raise ValueError('Not x64 PE')
    ts=u('I',pe+8); opt=pe+24
    if u('H',opt)!=0x20b or u('I',opt+56)!=3534848 or ts not in (0x6A5694FB,0x6AB58F4C): raise ValueError('Not an independently supported historical fingerprint')
    base=u('Q',opt+24); sections=pe+24+u('H',pe+20)
    def offset(rva,n,execute=False):
        for i in range(u('H',pe+6)):
            s=sections+40*i; va=u('I',s+12); size=u('I',s+16); raw=u('I',s+20)
            if va<=rva and rva+n<=va+size and raw+rva-va+n<=len(data):
                if execute and not u('I',s+36)&0x20000000: raise ValueError('Getter not executable')
                return raw+rva-va
        raise ValueError('RVA outside file-backed section')
    er=u('I',opt+112+3*8); es=u('I',opt+116+3*8)
    eo=offset(er,es); matches=[]
    for vt,fn in ((0x1FD778,0x135E40),(0x1FD6F8,0x136230)):
        if u('Q',offset(vt+60*8,8))!=base+fn: continue
        for p in range(eo,eo+es-11,12):
            begin,end,_=struct.unpack_from('<III',data,p)
            if begin==fn and 32<=end-begin<=8192:
                start=offset(begin,end-begin,True); matches.append(data[start:start+end-begin])
    if len(matches)!=1: raise ValueError('No unique verified historical getter')
    code=matches[0]; h=14695981039346656037
    for b in code: h=((h^b)*1099511628211)&0xffffffffffffffff
    return ts,code,format(h,'X')

def main():
    p=argparse.ArgumentParser(description=__doc__); p.add_argument('dll',type=pathlib.Path); p.add_argument('--ini',type=pathlib.Path,default=pathlib.Path(r'C:\MCExtras\MCST-Compatibility.ini')); a=p.parse_args()
    ts,code,h=extract(a.dll.read_bytes()); path=a.ini
    raw=path.read_bytes() if path.exists() else b''
    enc='utf-16' if raw.startswith((b'\xff\xfe',b'\xfe\xff')) else 'utf-8-sig' if raw.startswith(b'\xef\xbb\xbf') else 'mbcs'
    text=raw.decode(enc) if raw else ''
    section='Witness.TrackerGetter-'+h
    if any(line.strip().casefold()==('['+section+']').casefold() for line in text.splitlines()): raise ValueError('Witness already exists; no changes made')
    if path.exists(): shutil.copy2(path,str(path)+'.'+datetime.datetime.now().strftime('%Y%m%d%H%M%S%f')+'.bak')
    path.parent.mkdir(parents=True,exist_ok=True)
    updated=text.rstrip('\r\n')+'\r\n\r\n['+section+']\r\ncode_hex='+code.hex().upper()+'\r\nfunction_bytes='+str(len(code))+'\r\nsource_pe_timestamp='+str(ts)+'\r\n'
    tmp=path.with_suffix('.witness.tmp'); tmp.write_bytes(updated.encode(enc)); tmp.replace(path)
    print('Imported historical witness:',h,'bytes:',len(code))
    print('Current candidate matches only if hash AND complete bytes match.')
if __name__=='__main__': main()
