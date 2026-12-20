"""Build local gameplay, renderer and save units for 024. Do not edit the 010 source tree."""
from pathlib import Path
import sys,subprocess,shlex,concurrent.futures
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'mod'))
from ambiente023 import palette,np
from stanze024 import table
run41='--041' in sys.argv
run40=run41 or '--040' in sys.argv
run39=run40 or '--039' in sys.argv
run38=run39 or '--038' in sys.argv
run37=run38 or '--037' in sys.argv
run36=run37 or '--036' in sys.argv
run35=run36 or '--035' in sys.argv
run34=run35 or '--034' in sys.argv
run33=run34 or '--033' in sys.argv
run32=run33 or '--032' in sys.argv
run31=run32 or '--031' in sys.argv
run30=run31 or '--030' in sys.argv
run29=run30 or '--029' in sys.argv
run28=run29 or '--028' in sys.argv
run27=run28 or '--027' in sys.argv
watch=run27 or '--026' in sys.argv
procedural=watch or '--025' in sys.argv
work=root/('.re/041' if run41 else '.re/040' if run40 else '.re/039' if run39 else '.re/038' if run38 else '.re/037' if run37 else '.re/036' if run36 else '.re/035' if run35 else '.re/034' if run34 else '.re/033' if run33 else '.re/032' if run32 else '.re/031' if run31 else '.re/030' if run30 else '.re/029' if run29 else '.re/028' if run28 else '.re/027' if run27 else '.re/026' if watch else '.re/025' if procedural else '.re/024')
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
shader=shader.replace('int duration=0)', 'int duration=0,const char *alias=nullptr)').replace('name(orig->Name.GetChars())','name(alias?alias:orig->Name.GetChars())').replace('e.page==155','(e.page>=160 && e.page<180) || e.page==155')
shader=shader.replace('if(yaw>=0','if(!alias && yaw>=0')
if run31:
    shader=shader.replace('auto it=catalog.find(name);','''if(name=="IND303" && (!(Run27::run().machines&1) || Watch26::state().until>gamestate.TimeCount))name="RED31";
    auto it=catalog.find(name);''')
    shader=shader.replace('const int key=e.page', '''if(e.page==174 && !(Run27::run().machines&1))phase=(gamestate.TimeCount/8)%32;
    if(e.page==177)phase=(gamestate.TimeCount/5*(Watch26::state().until>gamestate.TimeCount?2:1))%16;
    const int key=e.page''')
(work/'render023.inc').write_text(shader)
qa=False
build=root/'.re/build010'
commands=subprocess.check_output(['ninja','-t','commands','ecwolf'],cwd=build,text=True).splitlines()
link=shlex.split(next(c for c in commands if ' -o ecwolf ' in c).split(' && ')[1])
if run30:
    table=dict(table)
    for i in range(4):table[f'IND30{i}']=(0,170+i,1,16 if i else 1)
if run31:
    table.update(VENT31=(1,174,1,32),ARC31=(1,175,1,32),LEAK31=(1,176,1,16),
                 RED31=(0,177,1,16),COLD31=(1,178,1,1),DRY31=(1,179,1,1))
if run32:
    for i,name in enumerate('PWR32 OFF32 HIT32 BURNT32 SW32 ARM32 DEAD32 VAL32 OPEN32 COOL32 GRID32 HOT32 JET32 ZAP32'.split()):
        table[name]=(int(i>=10),180+i,1,16 if i in (2,5,8,11,12,13) else 1)
if run33:
    from innesto033 import setup
    setup(render,work,table,shader)
if run34:
    from innesto034 import setup34
    setup34(render,work,table)
if run35:
    from innesto035 import setup35
    setup35(work,table)
if run36:
    from innesto036 import setup36
    setup36(render,work,table)
if run37:
    from innesto037 import setup37
    setup37(render,work)
if run38:
    from innesto038 import setup38
    setup38(render,work)
if run39:
    from innesto039 import setup39
    setup39(render,work,table)
if run40:
    from innesto040 import setup40
    setup40(render,work)
if run41:
    from innesto041 import setup41
    setup41(render,work)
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
        code=code.replace('tex=Raster016::sample(tex,view,elapsed,span);',(render/'ricarica022.inc').read_text().replace('tex=Raster016::sample(tex,view,elapsed,span);','''
        const char *cls=actor->GetClass()->GetName().GetChars(), *alias=nullptr;
        if(!strcmp(cls,"Kiln24"))alias=actor->temp1?"HOT24":"COLD24";
        if(!strcmp(cls,"Pump24"))alias=actor->temp1?"FULL24":"DRY24";
        if(!strcmp(cls,"Supply24"))alias=actor->temp1?"BARE24":"AMMO24";
        if(!strcmp(cls,"Steam24"))alias="STEAM24";
        if(!strcmp(cls,"Bench24"))alias="BENCH24";
        if(!strcmp(cls,"Ivy24"))alias="IVY24";
        tex=Raster016::sample(tex,view,elapsed,span,alias);'''))
        code=code.replace('void ScaleSprite(AActor *actor','#include "'+str(render/'squadra022.h')+'"\nvoid ScaleSprite(AActor *actor')
    elif unit=='wl_act2':
        original='#include "squadra010.inc"'
        code=code.replace(original,original+'\n#include "'+str(render/'squadra022.inc')+'"')
        mark='if (!pathing && missile && Squad010::role(self))'
        assert mark in code
        code=code.replace(mark,'if(!pathing && missile && Team22::role(self)) return Team22::think(self,missile);\n    '+mark)
        code=code.replace('if(Squad010::role(self) && !Squad010::fire(self))','if(Team22::role(self) && !Team22::fire(self))return true;\n    if(Squad010::role(self) && !Squad010::fire(self))')
    elif unit=='wl_play':
        if qa:
            mark='AActor::FinishSpawningActors();'
            code=code.replace(mark,mark+'if(playstate==ex_completed){printf("STANZE_OK score=%d\\n",players[0].score);exit(0);}')
        if qa and procedural:
            code=code.replace('PollControls(!i);',(root/'strumenti/input025.inc').read_text())
            code=code.replace('int buttons = IN_MouseButtons();','int buttons = getenv("MEL_QA_INPUT") ? gamestate.TimeCount==15 ? 1 : gamestate.TimeCount==16 ? 2 : 0 : IN_MouseButtons();')
            code=code.replace('SDL_GetRelativeMouseState(&control', 'if(getenv("MEL_QA_INPUT")){control[0].controlpanx=gamestate.TimeCount==17?32:0;control[0].controlpany=24;}else SDL_GetRelativeMouseState(&control')
        pilot=('#include "'+str(root/('strumenti/pilota026.inc' if watch else 'strumenti/pilota025.inc' if procedural else 'strumenti/pilota024.inc'))+'"\n') if qa else ''
        if qa and procedural:pilot='if(!getenv("MEL_QA_INPUT")){\n'+pilot+'}\n'
        code='#include "gamemap.h"\n#include "thingdef/thingdef.h"\n#include "wl_state.h"\n'+code.replace('CheckSpawnPlayer();','CheckSpawnPlayer();\n'+pilot+'#include "'+str(render/'tick021.inc')+'"')
    elif unit=='wl_agent':
        mark='bool doNothing = true;'
        assert code.count(mark)==1
        code=code.replace(mark,(render/'uso024.inc').read_text()+mark)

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
        light=(render/'forge_light.inc').read_text().replace('if(changed) bake();','''
            if(!strcmp(map->GetHeader().name.GetChars(),"VGA024AA")){
                for(AActor::Iterator it=AActor::GetIterator();it.Next();){
                    AActor *a=it;
                    if(strcmp(a->GetClass()->GetName().GetChars(),"Kiln24"))continue;
                    auto &v=flags[a->tiley*64+a->tilex];
                    if(v!=a->temp1){v=a->temp1;changed=true;}
                }
            }
            if(changed) bake();''')
        code=code.replace('#include "forge_light.inc"',light)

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
    if procedural:code=code.replace('!strcmp(map->GetHeader().name.GetChars(),"VGA024AA")','!strncmp(map->GetHeader().name.GetChars(),"Q",1)')
    code='#include "'+str(render/'combattimento021.h')+'"\n'+code
    if watch:
        from innesto026 import patch
        code=patch(unit,code,render)
        if qa and unit=='wl_act2':
            director=(render/'allerta026.inc').read_text()
            gate=(root/'strumenti/varchi026.inc').read_text()
            code=code.replace('#include "'+str(render/'allerta026.inc')+'"',director.replace('s.lastTick=now;','s.lastTick=now;\n'+gate))
    if run27:
        from innesto027 import patch027
        code=patch027(unit,code,render,qa)
    if run28:
        from innesto028 import patch028
        code=patch028(unit,code,render,qa)
    if run29:
        from innesto029 import patch029
        code=patch029(unit,code,render,qa)
    if run30:
        from innesto030 import patch030
        code=patch030(unit,code,render,qa)
    if run31:
        from innesto031 import patch031
        code=patch031(unit,code,render,qa)
    if run32:
        from innesto032 import patch032
        code=patch032(unit,code,render,qa)
    if run33:
        from innesto033 import patch033
        code=patch033(unit,code,render,work,qa)
    if run34:
        from innesto034 import patch034
        code=patch034(unit,code,render,work,qa)
    if run35:
        from innesto035 import patch035
        code=patch035(unit,code,render,work,qa)
    if run36:
        from innesto036 import patch036
        code=patch036(unit,code,render,work,qa)
    if run37:
        from innesto037 import patch037
        code=patch037(unit,code,render,work,qa)
    if run38:
        from innesto038 import patch038
        code=patch038(unit,code,render,work,qa)
    if run39:
        from innesto039 import patch039
        code=patch039(unit,code,render,work,qa)
    if run40:
        from innesto040 import patch040
        code=patch040(unit,code,render,work,qa)
    if run41:
        from innesto041 import patch041
        code=patch041(unit,code,render,work,qa)
    copy=work/src.name;copy.write_text(code)
    c=shlex.split(next(c for c in commands if c.endswith(' -c '+str(src))))
    obj=c[c.index('-o')+1]
    new=str(work/(unit+'.o'))
    subprocess.run(c[:c.index('-MD')]+['-std=gnu++11','-I'+str(src.parent),'-I'+str(work),'-c',str(copy),'-o',new],cwd=build,check=True)
    link[link.index(obj)]=new
with concurrent.futures.ThreadPoolExecutor(3) as pool:list(pool.map(compile_unit,['wl_draw','wl_floorceiling','r_sprites','wl_play','wl_agent','wl_loadsave','wl_act2']))
link[link.index('-o')+1]='contatto041' if run41 else 'presa040' if run40 else 'gesti039' if run39 else 'tracce038' if run38 else 'ombre037' if run37 else 'varchi036' if run36 else 'rottami035' if run35 else 'propagazione034' if run34 else 'blackout033' if run33 else 'sabotaggio032' if run32 else 'abbandono031' if run31 else 'impianto030' if run30 else 'incursioni029' if run29 else 'zaino028' if run28 else 'spedizione027' if run27 else 'allerta026' if watch else 'quartieri025' if procedural else 'stanze024'
subprocess.run(link,cwd=build,check=True)

if '--qa' in sys.argv:
    qa=True
    link[link.index(str(work/'wl_play.o'))]=next(shlex.split(c)[shlex.split(c).index('-o')+1] for c in commands if c.endswith('/src/wl_play.cpp'))
    if watch:
        link[link.index(str(work/'wl_act2.o'))]=next(shlex.split(c)[shlex.split(c).index('-o')+1] for c in commands if c.endswith('/src/wl_act2.cpp'))
        compile_unit('wl_act2')
    if run29:
        link[link.index(str(work/'wl_draw.o'))]=next(shlex.split(c)[shlex.split(c).index('-o')+1] for c in commands if c.endswith('/src/wl_draw.cpp'))
        compile_unit('wl_draw')
    compile_unit('wl_play')
    link[link.index('-o')+1]='prova041' if run41 else 'prova040' if run40 else 'prova039' if run39 else 'prova038' if run38 else 'prova037' if run37 else 'prova036' if run36 else 'prova035' if run35 else 'prova034' if run34 else 'prova033' if run33 else 'prova032' if run32 else 'prova031' if run31 else 'prova030' if run30 else 'prova029' if run29 else 'prova028' if run28 else 'prova027' if run27 else 'prova026' if watch else 'prova025' if procedural else 'prova024'
    subprocess.run(link,cwd=build,check=True)
