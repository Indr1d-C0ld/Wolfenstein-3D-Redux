"""Build local gameplay, renderer and save units for 023. Do not edit the 010 source tree."""
from pathlib import Path
import sys,subprocess,shlex,concurrent.futures
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'mod'))
from ambiente023 import table,palette,np
work=root/'.re/023'
work.mkdir(exist_ok=True,parents=True)
render=root/'mod/renderer'
def colors(rgb):
    return ','.join(map(str,((rgb[:,None,:]-palette.astype(float)[None,:,:])**2).sum(axis=2).argmin(axis=1)))
warm=[colors(np.clip(palette.astype(float)+np.array([17.,12.,6.])*i,0,255)) for i in range(1,8)]
(work/'colors021.inc').write_text('static const unsigned char warm[7][256]={{'+'},{'.join(warm)+'}};\nstatic const int brass[]={'+colors(np.array([[74,39,12],[209,130,38],[255,226,122],[255,172,49]]))+'}, ink[]={'+colors(np.array([[15,15,20],[255,209,111],[240,97,46],[225,225,225]]))+'};')
arm=(render/'armi020.inc').read_text()
arm=arm[:arm.index('    if(tic<last')] + '''    auto &s=Battle::state();
    if(s.enabled){
        start=-1;
        if(s.kick && k && !s.reload){
            oy-=s.kick*FRACUNIT/15;
            ox+=(s.seq%2?1:-1)*s.kick*FRACUNIT/50;
        }
    }else{
''' +arm[arm.index('    if(tic<last'):].replace('    int phase=0;', '    }\n    int phase=0;')
arm=arm.replace("if(start>=0 && tic-start<72){", """if(s.enabled && s.reload && k==s.gun){
        pose='R';phase=18*(s.duration()-s.reload)/s.duration();
    }else if(start>=0 && tic-start<72){""")
(work/'armi021.inc').write_text(arm)
from ambiente023 import field
y,x=np.indices((256,256))
cloud=field(230,8,8)+field(231,32,32)*.62+field(232,64,64)*.34
def slabs(width,depth,ceiling):
    # Stagger the stone courses. A chipped joint catches light only at exposed edges.
    u=(x+width//2*((y//depth)%2))%width
    v=y%depth
    tone=np.where(cloud<(-1.65 if ceiling else -1.12),-1,np.where(cloud>(1.95 if ceiling else 1.28),1,0))
    tone[(u==0)|(v==0)]=-1 if ceiling else -2
    tone[((u==1)|(v==1))&(cloud>0)]=1
    tone[((u==2)|(v==2))&(cloud<-1.15)]=-1
    return tone
(work/'slabs.inc').write_text(','.join(map(str,np.stack([slabs(64,32,False),slabs(128,64,True)]).flatten())))
shader=(render/'restauro016.inc').read_text().replace('phase=(gamestate.TimeCount/7)%e.count;', 'phase=(gamestate.TimeCount/(e.page==155 || e.page==114 ? 4 : 7))%e.count;')
(work/'render023.inc').write_text(shader)
qa=False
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
    include='#include "'+str(work/'render023.inc')+'"\n'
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
        code=left+'#include "'+str(work/'armi021.inc')+'"\n'+mark+right.replace(hook,'tex=Arms020::sample(tex,frame,offsetX,offsetY);\n\t'+hook,1)
        code=code.replace('tex=Raster016::sample(tex,view,elapsed,span);',(render/'ricarica022.inc').read_text())
        code=code.replace('void ScaleSprite(AActor *actor','#include "'+str(render/'squadra022.h')+'"\nvoid ScaleSprite(AActor *actor')
    elif unit=='wl_act2':
        original='#include "squadra010.inc"'
        code=code.replace(original,original+'\n#include "'+str(render/'squadra022.inc')+'"')
        mark='if (!pathing && missile && Squad010::role(self))'
        assert mark in code
        code=code.replace(mark,'if(!pathing && missile && Team22::role(self)) return Team22::think(self,missile);\n    '+mark)
        code=code.replace('if(Squad010::role(self) && !Squad010::fire(self))','if(Team22::role(self) && !Team22::fire(self))return true;\n    if(Squad010::role(self) && !Squad010::fire(self))')
    elif unit=='wl_play':
        pilot=('#include "'+str(root/'strumenti/pilota023.inc')+'"\n') if qa else ''
        code='#include "gamemap.h"\n#include "thingdef/thingdef.h"\n#include "wl_state.h"\n'+code.replace('CheckSpawnPlayer();','CheckSpawnPlayer();\n'+pilot+'#include "'+str(render/'tick021.inc')+'"')
    elif unit=='wl_agent':
        code=code.replace('void player_t::Reborn()\n{','void player_t::Reborn()\n{\n    if(this==players)Battle::state().load(nullptr);')
        code=code.replace('mo->CheckVisibility(check, ANGLE_90/9)','mo->CheckVisibility(check, Battle::state().aiming?(ANGLE_90/90)*Battle::state().window:ANGLE_90/9)')
        start=code.index('ACTION_FUNCTION(A_GunAttack)')
        tail=code[start:].replace('if(!player->ReadyWeapon->DepleteAmmo())','if(Battle::state().blocked() || !player->ReadyWeapon->DepleteAmmo())',1)
        tail=tail.replace('if(sound.Len()', 'auto &s21=Battle::state(); if(s21.enabled && s21.gun && !(flags & GAF_NOAMMO))s21.shot();\n    if(sound.Len()',1)
        tail=tail.replace('AActor *closest = player->FindTarget();','s21.aiming=s21.enabled && s21.gun; AActor *closest = player->FindTarget(); s21.aiming=false;',1)
        code=code[:start]+tail
    elif unit=='wl_loadsave':
        code=code.replace('FRandom::StaticReadRNGState(png);','FRandom::StaticReadRNGState(png);\n    char *extra=M_GetPNGText(png,"Officina021"); Battle::state().load(extra); delete[] extra;')
        code=code.replace('SaveScreenshot(fileh);','SaveScreenshot(fileh);\n    if(Battle::state().enabled){char buf[128]; Battle::state().save(buf,sizeof buf); M_AppendPNGText(fileh,"Officina021",buf);}')
    elif unit=='wl_draw':
        code=code.replace('void R_RenderView()\n{','#include "'+str(render/'effetti021.inc')+'"\nvoid R_RenderView()\n{').replace('DrawPlayerWeapon ();    // draw player','Battle::flash(); DrawPlayerWeapon (); Battle::overlay();    // draw player')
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
                            unsigned i=((curx*64+u)&255)+256*((cury*64+v)&255);
                            static const signed char heightmap[]={
#include "slabs.inc"
                            };
                            int shade=heightmap[i];
                            if(!floor)shade=heightmap[65536+i];
                            if(shade<0)sample=lo[sample];
                            if(shade>0)sample=hi[sample];
                            if(shade<-1)sample=lo[sample];
                        }
                        if(!isMasked || tex[texoffs]) *tex_offset=row[sample];''')
    code='#include "'+str(render/'combattimento021.h')+'"\n'+code
    copy=work/src.name;copy.write_text(code)
    c=shlex.split(next(c for c in commands if c.endswith(' -c '+str(src))))
    obj=c[c.index('-o')+1]
    new=str(work/(unit+'.o'))
    subprocess.run(c[:c.index('-MD')]+['-std=gnu++11','-I'+str(src.parent),'-I'+str(work),'-c',str(copy),'-o',new],cwd=build,check=True)
    link[link.index(obj)]=new
with concurrent.futures.ThreadPoolExecutor(3) as pool:list(pool.map(compile_unit,['wl_draw','wl_floorceiling','r_sprites','wl_play','wl_agent','wl_loadsave','wl_act2']))
link[link.index('-o')+1]='ambiente023'
subprocess.run(link,cwd=build,check=True)

if '--qa' in sys.argv:
    qa=True
    link[link.index(str(work/'wl_play.o'))]=next(shlex.split(c)[shlex.split(c).index('-o')+1] for c in commands if c.endswith('/src/wl_play.cpp'))
    compile_unit('wl_play')
    link[link.index('-o')+1]='prova023'
    subprocess.run(link,cwd=build,check=True)
