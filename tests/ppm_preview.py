import struct,zlib,sys,pathlib
p=pathlib.Path(sys.argv[1]); magic,wh,maxval,raw=p.read_bytes().split(b'\n',3); w,h=map(int,wh.split());assert magic==b'P6' and maxval==b'255' and len(raw)==w*h*3
step=max(1,w//480);outw=(w+step-1)//step;outh=(h+step-1)//step;data=b''.join(b'\0'+b''.join(raw[(y*w+x)*3:(y*w+x)*3+3] for x in range(0,w,step)) for y in range(0,h,step))
def chunk(t,v):return struct.pack('>I',len(v))+t+v+struct.pack('>I',zlib.crc32(t+v)&0xffffffff)
pathlib.Path(sys.argv[2]).write_bytes(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',outw,outh,8,2,0,0,0))+chunk(b'IDAT',zlib.compress(data))+chunk(b'IEND',b''))