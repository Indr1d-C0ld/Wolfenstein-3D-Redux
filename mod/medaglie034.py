"""Small enamel pins. Silhouettes are composed directly on a 32-pixel grid."""
from clima034 import Image,ImageDraw,pigment,math,package
from functools import lru_cache
pigment=lru_cache(None)(pigment)
symbols="""shield cross gun vial box hammer
knife box gear star crown wreath
skull skull skull clip blast barrel
gun gun barrel gem gem gem
chest vial round shield crown key
moon switch fuse wrench bolt bulb
valve drop bolt boot fan wind
spark blast fire tank watch tank
fire valve gear shield clip cross
door stairs flag heart map star lock""".split()
def pin(i):
    im=Image.new('RGBA',(32,32));d=ImageDraw.Draw(im)
    theme=[(84,163,109),(59,146,197),(190,59,39),(122,84,172),(181,114,42),(197,149,36),(38,161,188),(197,65,21),(101,121,128),(47,142,107),(61,66,70)][i//6]
    def c(rgb):return pigment(rgb)
    def shade(t):return c(tuple(v*t for v in theme))
    ink=c((21,16,16));low=c((90,58,33));brass=c((190,123,48));gold=c((249,194,88));shine=c((255,244,181))
    grey=c((87,98,108));iron=c((163,172,184));white=c((232,237,240));red=c((234,58,26))
    def box(a,b,x,y,o):d.rectangle((a,b,x,y),fill=o)
    def poly(pts,o):d.polygon(pts,fill=o)
    def dot(u,v,r,o):d.ellipse((u-r,v-r,u+r,v+r),fill=o)
    def line(pts,o,w=1):d.line(pts,fill=o,width=w)
    def ring(u,v,r,o):d.ellipse((u-r,v-r,u+r,v+r),outline=o)
    def ray(n,r,t=0):return [(round(15.5+r*math.cos(t+k*math.tau/n)),round(15.5+r*math.sin(t+k*math.tau/n))) for k in range(n)]
    if i==60:
        dot(16,12,6,grey);dot(16,12,3,ink);box(8,12,23,24,ink);box(9,13,22,23,grey);box(10,13,21,14,iron);dot(16,17,2,ink);box(15,18,17,21,ink);return im
    for r,o in [(15,ink),(14,low),(13,brass),(12,ink),(11,shade(.52))]:dot(15,15,r,o)
    d.arc((1,1,29,29),190,309,fill=gold,width=2)
    d.arc((4,4,26,26),15,135,fill=shade(1.2))
    dot(14,13,9,shade(.75))
    for u,v in [(3,15),(27,15),(15,3)]:dot(u,v,1,low);box(u,v-1,u,v-1,shine)
    o=symbols[i]
    if o=='shield':
        poly([(7,8),(15,6),(23,8),(22,18),(15,24),(8,18)],iron)
        poly([(9,10),(15,8),(21,10),(20,17),(15,22),(10,17)],shade(1.3));poly([(15,8),(21,10),(20,17),(15,22)],shade(.62));line([(9,10),(15,8),(21,10)],white)
    elif o in ('cross','box','chest'):
        box(6,10,24,21,ink);box(7,11,23,19,iron if o=='cross' else brass)
        box(8,11,22,12,white if o=='cross' else gold);box(8,16,22,18,grey if o=='cross' else low)
        if o=='cross':box(13,10,17,20,red);box(10,13,20,17,red)
        else:
            for u in (9,20):box(u,11,u+1,19,iron)
            if o=='chest':box(13,14,17,17,gold);dot(15,15,1,ink)
            else:line([(10,18),(20,12)],gold,2)
    elif o in ('gun','barrel'):
        box(7,10,24,14,ink);box(7,10,22,12,iron);box(9,10,22,10,white);box(8,13,12,20,low);box(9,14,11,18,brass)
        if o=='barrel':
            for v in (9,12,15):box(13,v,24,v+1,grey);box(13,v,23,v,white)
        if i in (2,19):box(15,14,18,20,iron);box(16,15,17,19,grey)
    elif o in ('vial','tank','fuse','bulb'):
        dot(15,14,6,iron);dot(14,13,5,white)
        if o=='bulb':dot(15,13,5,gold);box(12,19,18,22,grey);box(13,20,17,20,white)
        else:
            box(10,12,20,22,grey);box(11,12,19,20,red if o=='tank' else shade(1.55));box(13,6,17,9,iron);box(11,6,19,7,gold)
            if o=='tank':line([(18,7),(22,7),(23,17)],ink,2);box(11,14,19,16,white)
        box(12,11,13,14,white)
    elif o in ('knife','hammer','wrench'):
        line([(9,22),(20,9)],grey,5);line([(8,21),(19,8)],white,2)
        if o=='hammer':line([(13,7),(23,15)],iron,6);line([(13,5),(23,13)],white,2)
        elif o=='wrench':dot(19,11,5,iron);dot(21,9,3,shade(.68));dot(9,21,1,ink)
        else:poly([(10,15),(22,6),(16,16)],white);line([(8,14),(16,21)],gold,2)
    elif o in ('gear','valve','fan','watch'):
        v=red if o=='valve' else iron
        if o=='gear':
            for a,b in ray(8,8):box(a-1,b-1,a+1,b+1,iron)
        dot(15,15,8,v);dot(15,15,6,shade(.4))
        if o=='watch':line([(15,10),(15,15),(19,17)],white,2);box(14,5,16,7,gold)
        else:
            for p in ray(5,5):line([(15,15),p],v,3 if o=='fan' else 1)
        dot(15,15,2,gold)
    elif o in ('star','spark','blast'):
        n=5 if o=='star' else 9
        pts=ray(n,10,-1.57);inside=ray(n,4,-1.57+math.pi/n)
        poly([p for pair in zip(pts,inside) for p in pair],gold);dot(15,15,3,red if o=='blast' else shine)
    elif o=='crown':
        poly([(6,9),(12,14),(15,6),(19,14),(24,9),(21,20),(9,20)],gold);box(9,18,21,19,brass);dot(15,15,2,red)
    elif o=='wreath':
        for u,v in ray(12,7):
            if v>9:dot(u,v,2,gold)
        dot(15,14,3,shine)
    elif o=='skull':
        dot(15,13,8,iron);dot(14,12,6,white);box(11,17,19,21,iron)
        for u in (12,18):dot(u,14,2,ink)
        for u in (13,16):box(u,19,u,21,grey)
        box(15,16,15,17,ink)
        if i==13:line([(9,10),(20,17)],ink,2);dot(18,14,3,low);dot(18,14,2,ink)
        if i==14:
            poly([(7,7),(12,10),(15,5),(18,10),(23,7),(21,12),(9,12)],gold)
            dot(15,9,1,red)
    elif o in ('clip','round'):
        for u in ([10,15,20] if o=='clip' else [15]):
            dot(u,11,2,red);box(u-2,12,u+1,21,brass);box(u-1,12,u-1,20,shine);box(u-2,20,u+1,21,gold)
    elif o=='gem':
        v=[c((32,144,255)),c((182,77,241)),gold][i-21]
        poly([(6,13),(10,8),(20,8),(24,13),(15,23)],v);poly([(10,13),(15,23),(15,13)],white);box(9,11,21,12,shine)
    elif o=='key':
        dot(11,11,5,gold);dot(11,11,2,ink);line([(14,14),(22,22)],gold,3);line([(17,18),(20,15)],shine,2)
    elif o=='moon':dot(15,15,8,shine);dot(19,12,7,shade(.62))
    elif o=='switch':box(8,8,22,22,grey);box(11,10,19,20,ink);line([(15,18),(18,9)],white,3);dot(18,9,3,red)
    elif o=='bolt':poly([(15,6),(22,6),(16,13),(22,13),(11,24),(14,16),(9,16)],gold)
    elif o in ('drop','fire','heart'):
        v=red if o!='drop' else c((45,160,243))
        dot(15,16,7,v)
        if o=='heart':dot(11,12,4,v);dot(19,12,4,v);poly([(7,14),(15,23),(23,14)],v)
        else:poly([(9,14),(15,5),(21,14)],v)
        if o=='fire':poly([(11,19),(14,12),(15,17),(19,12),(18,21)],gold)
        else:box(11,13,12,16,white)
    elif o=='boot':poly([(9,7),(17,7),(17,16),(22,17),(24,21),(9,21)],brass);box(9,20,23,22,ink);box(10,8,16,10,gold)
    elif o=='wind':
        for u,v in [(17,11),(21,16),(14,21)]:line([(7,v),(u,v),(u+2,v-2),(u,v-4)],white,2)
    elif o=='door':box(9,6,21,22,gold);box(11,8,19,22,ink);poly([(11,8),(17,10),(17,23),(11,22)],brass);dot(15,15,1,shine)
    elif o=='stairs':
        for k in range(4):box(7+4*k,18-3*k,22,21,iron);box(7+4*k,18-3*k,10+4*k,19-3*k,white)
    elif o=='flag':box(9,6,10,23,white);poly([(11,7),(23,8),(19,12),(23,16),(11,15)],red)
    elif o=='map':poly([(6,11),(13,7),(18,10),(24,8),(24,20),(17,22),(12,19),(6,22)],shine);line([(13,8),(12,19)],brass,2);dot(18,15,2,red)
    else:raise ValueError(o)
    if i==47:
        dot(20,18,4,iron);dot(17,19,3,white);dot(22,20,2,white)
    if i==46:
        line([(14,11),(16,16),(18,13)],white,1)
    for k in range(i%6+1):
        u=15+3*k-(i%6*3)//2
        dot(u,25,1,low);box(u,24,u+1,25,gold);box(u,24,u,24,shine)
    return im
if __name__=='__main__':package('medaglie034',((f'MED34{i:02d}',pin(i)) for i in range(61)))
