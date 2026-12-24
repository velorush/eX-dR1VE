"""Verify the sole Windows icon group and extract its exact ICO bytes.
Run with Python 3 and pefile installed. Run from the repository root.
"""
import struct
import sys
from pathlib import Path
import pefile

pe = pefile.PE(sys.argv[1] if len(sys.argv)>1 else 'eX-dR1VE-1.7.exe')
assert pe.FILE_HEADER.Machine == 0x8664
assert pe.OPTIONAL_HEADER.Subsystem == 2
assert pe.VS_FIXEDFILEINFO[0].FileVersionMS == 0x10007
assert pe.verify_checksum()
def resources(kind):
    result = {}
    root = next(r for r in pe.DIRECTORY_ENTRY_RESOURCE.entries if r.id == kind)
    for entry in root.directory.entries:
        languages = entry.directory.entries
        assert len(languages) == 1
        data = languages[0].data.struct
        result[entry.id] = pe.get_data(data.OffsetToData, data.Size)
    return result

groups = resources(14)
assert list(groups) == [1]
group = groups[1]
images = resources(3)
reserved, kind, n = struct.unpack_from('<HHH', group)
assert (reserved,kind,n)==(0,1,10)
table, pixels = group[:6], b''
sizes, ids = [], set()
for i in range(n):
    pos = 6+14*i
    w,h,_,_,planes,bits,length,number = struct.unpack_from('<BBBBHHIH',group,pos)
    image = images[number]
    ids.add(number)
    sizes.append(w or 256)
    assert w == h and planes == 1 and bits == 32 and length == len(image)
    assert struct.unpack_from('<IiiHH',image) == (40, w or 256, 2*(h or 256), 1, 32)
    table += group[pos:pos+12] + struct.pack('<I',6+16*n+len(pixels))
    pixels += image
assert set(images) == ids
assert sizes == [16,20,24,32,40,48,64,96,128,256]
ico = table + pixels
assert ico == (Path(__file__).parent/'src'/'ex-monogram.ico').read_bytes()
print('Verified one icon group, embedded eX at', sizes)
if len(sys.argv)>2:
    with open(sys.argv[2],'xb') as f:
        f.write(ico)

