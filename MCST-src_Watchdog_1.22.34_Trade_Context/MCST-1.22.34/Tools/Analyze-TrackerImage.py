"""Offline evidence: verify getter and list direct calls and unwind boundaries. Never executes target code."""
import argparse, pathlib, struct, runpy, hashlib, json
inspect=runpy.run_path(str(pathlib.Path(__file__).with_name('Inspect-CurrentTrackerGetter.py')))['inspect']
def analyze(data, base):
    code=inspect(data,base)
    pe=struct.unpack_from('<I',data,60)[0]; opt=pe+24
    rva,size=struct.unpack_from('<II',data,opt+136)
    entries=[struct.unpack_from('<III',data,p) for p in range(rva,rva+size-11,12)]
    # Known instruction boundaries from disassembly of the exact verified getter.
    calls=[]
    for address in (0x13ee77,0x13eeb9,0x13eece,0x13eeec,0x13eef4,0x13eef9,0x13ef32,0x13ef65,0x13ef84,0x13ef92):
        if data[address]!=0xe8: continue
        target=address+5+struct.unpack_from('<i',data,address+1)[0]
        boundary=next((e for e in entries if e[0]==target),None)
        calls.append({'call_rva':hex(address),'target_rva':hex(target),'unwind_entry':boundary})
    return {'getter_sha256':hashlib.sha256(code).hexdigest(),'direct_calls':calls,'production_authorized':False,'limitations':'Partial direct-call inventory only; ABI, indirect calls and side effects not verified.'}
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__); p.add_argument('image',type=pathlib.Path); p.add_argument('--loaded-base',required=True,type=lambda x:int(x,0)); a=p.parse_args(); print(json.dumps(analyze(a.image.read_bytes(),a.loaded_base),indent=2))
