#!/usr/bin/env python3
"""Read-only PE/RTTI inventory. Candidates never authorize a native call or write a profile."""
import argparse
import hashlib
import json
import pathlib
import struct
import re

class Image:
    def __init__(self, path):
        self.data = pathlib.Path(path).read_bytes()
        self.path = pathlib.Path(path)
        d = self.data
        pe, = struct.unpack_from('<I', d, 60)
        if d[:2] != b'MZ' or d[pe:pe+4] != b'PE\0\0':
            raise ValueError('Not a PE image')
        machine, count, self.timestamp = struct.unpack_from('<HHI', d, pe+4)
        opt = pe+24
        optsize, = struct.unpack_from('<H', d, pe+20)
        if machine != 0x8664 or struct.unpack_from('<H', d, opt)[0] != 0x20b or optsize < 144 or count > 96:
            raise ValueError('Expected x64 PE32+')
        self.base, = struct.unpack_from('<Q', d, opt+24)
        self.size, = struct.unpack_from('<I', d, opt+56)
        self.sections = []
        for i in range(count):
            s = opt+optsize+i*40
            vs, va, rs, raw = struct.unpack_from('<IIII', d, s+8)
            flags, = struct.unpack_from('<I', d, s+36)
            if raw+rs > len(d):
                raise ValueError('Truncated section')
            self.sections.append((va, rs, raw, flags))
        rva, size = struct.unpack_from('<II', d, opt+136)
        if size % 12:
            raise ValueError('Invalid exception directory')
        self.functions = {}
        for begin, end, unwind in struct.iter_unpack('<III', self.read(rva, size)):
            if begin in self.functions:
                raise ValueError('Duplicate runtime function')
            self.functions[begin] = (end, unwind)
    def read(self, rva, n, executable=False):
        for va, size, raw, flags in self.sections:
            if va <= rva and rva+n <= va+size and (not executable or flags & 0x20000000):
                return self.data[raw+rva-va:raw+rva-va+n]
        raise ValueError('Unmapped RVA')
    def find(self, pattern, alignment=1):
        for va, size, raw, flags in self.sections:
            if flags & 0x20000000:
                continue
            pos = raw
            while True:
                pos = self.data.find(pattern, pos, raw+size)
                if pos < 0:
                    break
                rva = va+pos-raw
                if rva % alignment == 0:
                    yield rva
                pos += 1
    def rtti(self, name):
        out = []
        for nr in self.find(name.encode()+b'\0'):
            td = nr-16
            for field in self.find(struct.pack('<I', td), 4):
                col = field-12
                try:
                    sig, offset, _, typ, hierarchy, selfref = struct.unpack('<6I', self.read(col, 24))
                    if sig != 1 or typ != td or selfref != col or hierarchy >= self.size:
                        continue
                    self.read(hierarchy, 16)
                except ValueError:
                    continue
                for ref in self.find(struct.pack('<Q', self.base+col), 8):
                    vt = ref+8
                    try:
                        fn = struct.unpack('<Q', self.read(vt, 8))[0]-self.base
                        self.read(fn, 1, True)
                    except ValueError:
                        continue
                    rec = {'vtable_rva':hex(vt), 'subobject_offset':offset}
                    if rec not in out:
                        out.append(rec)
        return out
    def slot(self, vtable, slot):
        fn = struct.unpack('<Q', self.read(vtable+slot*8, 8))[0]-self.base
        if fn not in self.functions:
            raise ValueError('No exact unwind entry')
        end, _ = self.functions[fn]
        if not 32 <= end-fn <= 8192:
            raise ValueError('Function size outside inspection budget')
        code = self.read(fn, end-fn, True)
        return fn, code
    def summary(self):
        return {'module':self.path.name,'pe_timestamp':hex(self.timestamp),'image_size':self.size,
                'file_size':len(self.data),'sha256':hashlib.sha256(self.data).hexdigest()}

def analyze(tracker, charting):
    t, c = Image(tracker), Image(charting)
    names = ['CATPTTabView','CAccountsPage','COpenPositionsPage','CLogsPage','CPositionsHistoryPage']
    result = t.summary()
    result['rtti'] = {name:t.rtti('.?AV'+name+'@ATOnPTracker@@') for name in names}
    result['rtti']['CFlexGridImpl'] = t.rtti('.?AVCFlexGridImpl@implementation@UILayer@@')
    old = bytes.fromhex(re.search(r'return L"([0-9A-F]{700,})"', (pathlib.Path(__file__).resolve().parents[1]/'MCST.TrackerBridgeHost/GuidedTrackerValidation.inl').read_text()).group(1))
    candidates = []
    for grid in result['rtti']['CFlexGridImpl']:
        vt = int(grid['vtable_rva'],16)
        try:
            fn, body = t.slot(vt, 60)
            candidates.append({'grid_vtable_rva':hex(vt),'slot':60,'function_rva':hex(fn),'bytes':len(body),
              'exact_old_body':body==old,'equal_byte_positions':sum(a==b for a,b in zip(old,body)),
              'old_body_bytes':len(old),'sha256':hashlib.sha256(body).hexdigest()})
        except ValueError as exc:
            candidates.append({'grid_vtable_rva':hex(vt),'slot':60,'diagnostic':str(exc)})
    result['slot60_candidates'] = candidates
    charts = c.summary()
    chart_names = sorted(set(m.decode('ascii') for m in re.findall(rb'\.\?AV[^\x00]{0,160}CStrategyObject[^\x00]{0,160}@@\x00',c.data)))
    charts['strategy_rtti'] = {name.rstrip('\0'):c.rtti(name.rstrip('\0')) for name in chart_names[:32]}
    return {'tracker':result,'charting':charts,'native_calls':0,'profile_writes':0,'production_authorized':False,
        'limitations':'RTTI and candidate code boundaries only; no ABI, object layout, AutoTrading boolean mapping, or side-effect proof.'}
if __name__ == '__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('tracker');p.add_argument('charting');a=p.parse_args()
    print(json.dumps(analyze(a.tracker,a.charting),indent=2))
