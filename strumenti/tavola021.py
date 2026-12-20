"""Publish real frames from the ECWolf test. No colour remapping."""
from pathlib import Path
from PIL import Image
import numpy as np
root=Path(__file__).resolve().parents[1]
folder=root/'.re/021'
def score(im):
    x=np.asarray(im.convert('RGB')).astype(int)
    a=x[30:430,50:910]
    hot=np.count_nonzero(((a[:,:,0]>230)&(a[:,:,1]>100)&(a[:,:,2]<120))[:,280:580])
    return a.mean()+hot/100
def shot(k):
    paths=sorted(folder.glob(f'test{k}-??.bmp'))[9:]
    return Image.open(max(paths,key=lambda p:score(Image.open(p))))
shot(3).save(root/'analisi/021-raffica.png')
