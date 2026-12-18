"""CPU reference and equirectangular PNG preview for planetary_fronts.hlsli."""
import argparse
import math
import struct
import zlib
from pathlib import Path

def smooth(a, b, x):
    t = max(0.0, min(1.0, (x-a)/(b-a)))
    return t*t*(3.0-2.0*t)

def front(latitude, longitude, rossby):
    """Latitude and longitude in radians. The shader uses sin(latitude)."""
    y = math.sin(latitude)
    waves = math.floor(max(2.0, min(6.0, rossby*0.5))+0.5)
    meander = math.sin(waves*longitude + 1.7*math.sin(2*longitude))
    distance = abs(abs(y) - (0.38 + 0.16*meander))
    return (1-smooth(0.025, 0.14, distance)) * (1-smooth(0.78, 0.98, abs(y)))

def write_png(path, width, height, rossby, phase):
    def chunk(tag, data):
        return struct.pack('!I',len(data))+tag+data+struct.pack('!I',zlib.crc32(tag+data)&0xffffffff)
    rows=bytearray()
    for y in range(height):
        rows.append(0)
        lat=math.pi*(0.5-(y+0.5)/height)
        for x in range(width):
            lon=2*math.pi*((x+0.5)/width-0.5)+phase
            f=front(lat,lon,rossby)
            rows.extend((int(15+190*f),int(35+205*f),int(65+185*f)))
    data=b'\x89PNG\r\n\x1a\n'
    data+=chunk(b'IHDR',struct.pack('!2I5B',width,height,8,2,0,0,0))
    data+=chunk(b'IDAT',zlib.compress(bytes(rows),9))+chunk(b'IEND',b'')
    Path(path).write_bytes(data)

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--rossby',type=float,default=5.0)
    parser.add_argument('--phase',type=float,default=0.0,help='longitude offset in radians')
    parser.add_argument('--output',default='fronts.png')
    args=parser.parse_args()
    if not math.isfinite(args.rossby) or not math.isfinite(args.phase):
        parser.error('parameters must be finite')
    write_png(args.output,720,360,args.rossby,args.phase)
    print(args.output)

if __name__ == '__main__':
    main()
