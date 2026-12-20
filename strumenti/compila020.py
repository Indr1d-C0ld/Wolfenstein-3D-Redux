"""Re-link only the local rendering units. Do not edit the 010 source tree."""
from pathlib import Path
import sys,subprocess,shlex,concurrent.futures
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'mod'))
from armi020 import work,table,palette,np
build=root/'.re/build010'
commands=subprocess.check_output(['ninja','-t','commands','ecwolf'],cwd=build,text=True).splitlines()
link=shlex.split(next(c for c in commands if ' -o ecwolf ' in c).split(' && ')[1])
(work/'catalog016.inc').write_text(''.join('{"%s",{%s}},\n'%(key,','.join(map(str,row))) for key,row in table.items()))
# Subtle slate joints for originally solid floors and ceilings.
def ramp(amount):
    rgb=palette.astype(float)
    goal=rgb*(1+amount/155)+amount*.3
    return ','.join(map(str,((goal[:,None,:]-rgb[None,:,:])**2).sum(axis=2).argmin(axis=1)))
def compile_unit(unit):
    src=root/f'.re/ecwolf010/src/{unit}.cpp'
    code=src.read_text()
    include='#include "'+str(root/'mod/renderer/restauro016.inc')+'"\n'
    if unit=='r_sprites':
        mark='void ScaleSprite(AActor *actor'
        code=code.replace(mark,include+mark,1)
        mark='const double dyScale = (height/256.0)*FIXED2FLOAT(actor->scaleY);'
        assert mark in code
        code=code.replace(mark,'''const AActor *eye=players[ConsolePlayer].camera;
    double turns=std::atan2(double(actor->y)-eye->y,double(eye->x)-actor->x)/6.283185307179586-double(actor->angle)/4294967296.;
    int view=int(std::floor(64*turns+.5))&63;
    int span=frame->duration, elapsed=span-actor->ticcount;
    // Native A/C footfalls include a second state holding the same sprite.
    if(span>0 && frame->next && frame->next->duration>0 &&
       frame->next->isprite==frame->isprite && frame->next->frame==frame->frame && frame->next!=frame)
        span+=frame->next->duration;
    else if(span>0 && !frame->thinker.pointer && frame->next && frame->next->thinker.pointer &&
       spr.rotations==8 && frame->next->frame!=frame->frame){
        int prior=span==5?20:10;
        elapsed+=prior;span+=prior;
    }
    tex=Raster016::sample(tex,view,elapsed,span);
    '''+mark,1)
        mark='void R_DrawPlayerSprite(AActor *actor'
        assert code.count(mark)==1
        left,right=code.split(mark)
        hook='const BYTE *colormap;'
        assert hook in right
        code=left+'#include "'+str(root/'mod/renderer/armi020.inc')+'"\n'+mark+right.replace(hook,'tex=Arms020::sample(tex,frame,offsetX,offsetY);\n\t'+hook,1)
    elif unit=='wl_play':
        code='#include "gamemap.h"\n#include "thingdef/thingdef.h"\n#include "wl_state.h"\n'+code.replace('CheckSpawnPlayer();','CheckSpawnPlayer();\n#include "'+str(root/'strumenti/pilota020.inc')+'"')
    elif unit=='wl_draw':
        mark='if(source)\n\t{\n\t\ttexheight = source->GetHeight();'
        assert code.count(mark)==2
        code=code.replace(mark,'source=Raster016::sample(source);\n\t'+mark)
        idx=code.index('TUniquePtr<int[]> wallheight;')
        code=code[:idx]+include+code[idx:]
    else:
        start=code.index('if(isMasked)')
        stop=code.index('}',code.index('*tex_offset = row[tex[texoffs]];'))+1
        mark=code[start:stop]
        assert mark in code
        code=code.replace(mark,'''byte sample=tex[texoffs];
                        if(useOptimized && tex[0]==tex[2040] && tex[0]==tex[4095] && tex[0]==tex[200] && tex[0]==tex[1531]){
                            static const byte lo[]={'''+ramp(-20)+'''},hi[]={'''+ramp(12)+'''};
                            unsigned u=texoffs>>6,v=texoffs&63;
                            if(floor)u=(u+32*(cury&1))&63;
                            unsigned nearX=u<32?u:64-u,nearY=v<32?v:64-v;
                            unsigned noise=(47*u+v*13+(u^v)*7+curx*31+cury*67)%127;
                            if(u==0||v==0)sample=lo[sample];
                            else if(u==1||v==1)sample=hi[sample];
                            else if(floor&&noise<4)sample=lo[sample];
                            else if(floor&&noise>121)sample=hi[sample];
                            else if(!floor&&nearX>=3&&nearX<=5&&nearY>=3&&nearY<=5)sample=nearY==3?hi[sample]:lo[sample];
                            else if(!floor&&v==32)sample=lo[sample];
                        }
                        if(!isMasked || tex[texoffs]) *tex_offset=row[sample];''')
    copy=work/src.name;copy.write_text(code)
    c=shlex.split(next(c for c in commands if c.endswith(' -c '+str(src))))
    obj=c[c.index('-o')+1]
    new=str(work/(unit+'.o'))
    subprocess.run(c[:c.index('-MD')]+['-std=gnu++11','-I'+str(src.parent),'-I'+str(work),'-c',str(copy),'-o',new],cwd=build,check=True)
    link[link.index(obj)]=new
with concurrent.futures.ThreadPoolExecutor(3) as pool:list(pool.map(compile_unit,['wl_draw','wl_floorceiling','r_sprites']))
link[link.index('-o')+1]='armi020'
subprocess.run(link,cwd=build,check=True)

if '--qa' in sys.argv:
    compile_unit('wl_play')
    link[link.index('-o')+1]='prova020'
    subprocess.run(link,cwd=build,check=True)
