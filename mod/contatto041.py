"""Seven articulated grips at 320x160 in the native palette. Contact is frame 14."""
import math,zipfile
from presa040 import Hand,curve,folder

def render(kind,j):
    rig=Hand()
    reach=curve(j,(0,0),(7,1),(15,1),(23,0))
    close=curve(j,(0,.38),(6,.09),(10,.98),(16,.95),(20,.21),(23,.45))
    force=curve(j,(7,0),(12,.48),(14,1),(18,0))
    strain=math.sin(j*2.35)*force
    def put(s,x,y,roll,curl,size=1,pinch=0):
        rig.hand(160+s*(76+(x-76)*reach),223+(y-223)*reach,s,-s*roll,curl,.71,pinch,size)
    if kind==9: # slide
        put(1,20+32*force,109-4*force,32-18*force,close*.82)
    elif kind==10: # two-handed brace, bent wrists
        put(-1,43-7*force,118-12*force+strain,22+8*force,.26-.14*force,1.08)
        put(1,28+19*force,108-16*force+strain,30-19*force,close,1.03)
    elif kind==11: # lid
        for s in (-1,1):
            put(s,39-5*force,138-36*force+strain+s*1.6,27+14*force,close,1.06)
    elif kind==12: # index finger
        put(1,28,119-10*force,21,.94,.96,1)
    elif kind==13: # throw lever
        put(1,22+force*5,97+42*force,36-27*force,close,1.05)
    elif kind==14: # both grips orbit the hub in opposite positions
        angle=math.radians(-38+force*76)
        for s in (-1,1):
            put(s,54*math.cos(angle),96+s*38*math.sin(angle)+strain,32-s*(force-.5)*43,close,1.03)
    else: # lift a small supply
        put(1,14+force*14,139-25*force,38+14*force,close,1+.12*force,.38)
    return rig.raster()

def build():
    path=folder/'contatto041.pk3'
    with zipfile.ZipFile(path.with_suffix('.tmp'),'w') as z:
        for i in range(7):
            seq=[render(i+9,j).tobytes() for j in range(24)]
            z.writestr(zipfile.ZipInfo(f'grip041{chr(97+i)}.bin'),b''.join(seq),compress_type=zipfile.ZIP_DEFLATED)
            print(i+9,len(set(seq)))
    path.with_suffix('.tmp').replace(path)
if __name__=='__main__':build()
