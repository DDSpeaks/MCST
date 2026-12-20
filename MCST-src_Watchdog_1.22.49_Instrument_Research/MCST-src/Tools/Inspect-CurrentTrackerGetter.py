"""Offline inspection only: never loads a DLL, invokes a getter or writes compatibility profiles."""
import argparse, pathlib, struct, hashlib, re

def inspect(data, loaded_base=None):
    def u(fmt, off): return struct.unpack_from('<'+fmt,data,off)[0]
    if data[:2]!=b'MZ': raise ValueError('Not a PE file')
    pe=u('I',60); opt=pe+24
    if data[pe:pe+4]!=b'PE\0\0' or u('H',pe+4)!=0x8664 or u('H',opt)!=0x20b: raise ValueError('Not x64 PE')
    if (u('I',pe+8),u('I',opt+56))!=(0x6B0349D7,3354624): raise ValueError('Unexpected fingerprint')
    base=u('Q',opt+24) if loaded_base is None else loaded_base; sections=opt+u('H',pe+20)
    def offset(rva,n,execute=False):
        for i in range(u('H',pe+6)):
            s=sections+40*i; va=u('I',s+12); size=u('I',s+16) if loaded_base is None else u('I',s+8); raw=u('I',s+20) if loaded_base is None else va
            if va<=rva and rva+n<=va+size and raw+rva-va+n<=len(data):
                if execute and not u('I',s+36)&0x20000000: raise ValueError('Non-executable section')
                return raw+rva-va
        raise ValueError('Unmapped RVA')
    fn=0x13EE40; vt=0x20F8A8
    if u('Q',offset(vt+60*8,8))!=base+fn: raise ValueError('Slot mismatch')
    er=u('I',opt+112+24); es=u('I',opt+116+24); eo=offset(er,es)
    entries=[struct.unpack_from('<III',data,p) for p in range(eo,eo+es-11,12)]
    matches=[e for e in entries if e[0]==fn]
    if len(matches)!=1 or matches[0][1]-fn!=356: raise ValueError('Function boundary mismatch')
    code=data[offset(fn,356,True):offset(fn,356,True)+356]
    h=14695981039346656037
    for b in code: h=((h^b)*1099511628211)&0xffffffffffffffff
    if h!=0xD753124CCD76D1CD: raise ValueError('Function hash mismatch')
    return code

def main():
    p=argparse.ArgumentParser(description=__doc__); p.add_argument('dll',type=pathlib.Path); p.add_argument('--report',type=pathlib.Path); p.add_argument('--loaded-base',type=lambda x:int(x,0)); a=p.parse_args()
    code=inspect(a.dll.read_bytes(),a.loaded_base)
    if a.report:
        raw=a.report.read_bytes(); report=raw.decode('utf-16' if raw.startswith((b'\xff\xfe',b'\xfe\xff')) else 'utf-8-sig')
        matches=re.findall(r'getter_code_hex=([0-9A-Fa-f]+)',report)
        if not matches or any(bytes.fromhex(m)!=code for m in matches): raise ValueError('Report bytes missing or mismatch')
    print('Fingerprint, slot, function boundary and hash match. SHA256:',hashlib.sha256(code).hexdigest())
    print('getter_code_hex='+code.hex().upper())
    print('Identity only; ABI and side effects NOT validated. No profile authorized.')
if __name__=='__main__': main()
