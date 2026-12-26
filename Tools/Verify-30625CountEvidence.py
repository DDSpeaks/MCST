#!/usr/bin/env python3
"""Verify V203 static count evidence against user-supplied ATOnPTracker.dll."""
import argparse
import re
import struct
from pathlib import Path
from importlib.machinery import SourceFileLoader

def verify(path):
    tools = Path(__file__).resolve().parent
    image = SourceFileLoader('inspect_compatibility', str(tools/'Inspect-CompatibilityImages.py')).load_module().Image(path)
    if (image.timestamp,image.size) != (0x6B2D7A2C,3371008):
        raise ValueError('Not the exact observed PE fingerprint')
    source = (tools.parent/'MCST.TrackerBridgeHost/MCTrackerBridge.cpp').read_text(encoding='utf-8-sig')
    body = source[source.index('bool Research30625CountCode('):source.index('struct Research30625Counts')]
    entries = re.findall(r'\{0x([0-9A-F]+), "([0-9A-F]+)"\}',body)
    if len(entries) != 5:
        raise ValueError('Expected five exact code witnesses')
    for address, code in entries:
        data = bytes.fromhex(code)
        if image.read(int(address,16),len(data),True) != data:
            raise ValueError(f'Code witness mismatch at {address}')
    coordinate=source[source.index('bool Research30625CoordinateCode('):source.index('struct Research30625Coordinates')]
    extra=re.findall(r'\{0x([0-9A-F]+), "([0-9A-F]+)" \}',coordinate)
    if len(extra)!=6: raise ValueError('Expected six coordinate code witnesses')
    for address,code in extra:
        data=bytes.fromhex(code)
        if image.read(int(address,16),len(data),True)!=data: raise ValueError('Coordinate witness mismatch '+address)
    print('Six coordinate lookup code witnesses passed.')
    provider=source[source.index('bool Research30625ProviderCode('):source.index('struct Research30625Ranges')]
    code=bytes.fromhex(re.search(r'const char\* hex = "([0-9A-F]+)"',provider).group(1))
    if image.read(0x165430,len(code),True)!=code: raise ValueError('Provider witness mismatch')
    print('Provider code witness passed.')
    for slot,rva in ((51,0x13cec0),(58,0x13cfc0)):
        if struct.unpack('<Q',image.read(0x2126c8+slot*8,8))[0]-image.base != rva:
            raise ValueError(f'Slot {slot} mismatch')
    for rva,code in ((0x1406ad,'B9200D0000'),(0x140973,'BA200D0000'),(0x13a26a,'488D0D57840D0049890E')):
        data=bytes.fromhex(code)
        if image.read(rva,len(data),True)!=data:
            raise ValueError(f'Allocation/constructor evidence mismatch at {rva:X}')
    print('All five code witnesses, slots 51/58, allocation/constructor/deallocation evidence passed. No DLL loaded or executed.')

if __name__ == '__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('tracker')
    verify(parser.parse_args().tracker)
