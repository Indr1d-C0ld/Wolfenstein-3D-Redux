"""Original, short rising two-tone relay alarm for ECWolf."""
from pathlib import Path
import math,io,wave,zipfile
rate=22050
data=io.BytesIO()
with wave.open(data,'wb') as w:
    w.setparams((1,1,rate,0,'NONE',''))
    def sample(i):
        t=i/rate;u=t%.36
        if u>.295:return 128
        phase=2*math.pi*((445 if t<.36 else 606)*u+96*u*u)
        gain=min(1,u*45,(.295-u)*14)
        return round(128+gain*(59*math.sin(phase)+13*math.sin(3*phase)+9*math.sin(phase*1.013)))
    w.writeframes(bytes(map(sample,range(int(.72*rate)))))
out=Path(__file__).parent/'pk3/allerta026.pk3'
with zipfile.ZipFile(out,'w') as z:
    z.writestr(zipfile.ZipInfo('sounds/ALRM026.wav'),data.getvalue())
    radio=io.BytesIO()
    with wave.open(radio,'wb') as w:
        w.setparams((1,1,rate,0,'NONE',''))
        def chirp(i):
            t=i/rate
            return round(128+53*math.sin(2*math.pi*(1040*t-990*t*t))*math.sin(math.pi*t/.105)**2)
        w.writeframes(bytes(map(chirp,range(int(.105*rate)))))
    z.writestr(zipfile.ZipInfo('sounds/RAD026.wav'),radio.getvalue())
    z.writestr(zipfile.ZipInfo('sndinfo.txt'),'officina/alarm ALRM026\nofficina/radio RAD026\n')
