def setup40(render,work):
    p=work/'armi021.inc'
    s=p.read_text().replace('phase=18*','phase=24*').replace('phase=(tic-start)/4','phase=(tic-start)/3')
    s=s.replace('oy-=s.kick*FRACUNIT/15;', '''int age=37;
            for(int t:s.cases)if(t)age=std::min(t,age);
            double impulse=age<14?std::sin(age*3.141593/14.):0.;
            oy-=int((s.kick/22.+impulse*1.6)*FRACUNIT);''')
    s=s.replace('    char id[24]', '''    if(pose=='A'&&!p.thrustspeed&&!s.kick){
        oy+=int(.54*(1.-std::cos(tic*.029))*FRACUNIT);
        ox+=int(.38*std::sin(tic*.029)*FRACUNIT);
    }
    char id[24]''')
    p.write_text(s)

def patch040(unit,code,render,work,qa):
    def edit(key,new):
        nonlocal code
        assert code.count(key)==1,key[:60]
        code=code.replace(key,new)
    header=f'#include "{render}/light040.h"\n'
    if unit=='wl_draw':
        v=(render/'view039.inc').read_text().replace('    for(int y=','    auto light=Light40::sample(pl.mo,true);\n    for(int y=')
        edit(f'#include "{render}/view039.inc"',header+v.replace('if(c)dest[x]=c;', 'if(c)dest[x]=Forge::active?Light40::ramp[12+light.at(x,w)][c]:c;'))
    if unit=='r_sprites':
        mark='void ScaleSprite(AActor *actor'
        edit(mark,header+mark)
        mark=f'#include "{render}/uniformi029.inc"'
        edit(mark,mark+'''
        bool lit40=Forge::active && !(actor->flags&FL_BRIGHT) && !frame->fullbright && !actor->IsKindOf(NATIVE_CLASS(Key));
        auto side40=Light40::sample(lit40?actor:nullptr,false);''')
        pixel='*dest = colormap[src[y>>FRACBITS]];'
        assert code.count(pixel)==3
        code=code.replace(pixel,'''{
                    BYTE c=colormap[src[y>>FRACBITS]];
                    *dest=lit40?Light40::ramp[12+side40.at(x>>FRACBITS,texWidth)-((y>>FRACBITS)>tex->GetHeight()*4/5)][c]:c;
                }''',1)
        mark='for(x = startX*xStep;x < xRun;x += xStep)'
        edit(mark,'''auto view40=Light40::sample(players[ConsolePlayer].mo,true);
    int column40=x1+startX;
    for(x = startX*xStep;x < xRun;x += xStep,++column40)''')
        left,right=code.rsplit(pixel,1)
        code=left+'*dest=Forge::active?Light40::ramp[12+view40.at(column40,viewwidth)][src[y>>FRACBITS]]:colormap[src[y>>FRACBITS]];'+right
    if unit=='wl_play' and qa:
        edit('WIN039 relics','WIN040 relics')
        edit('puts("SAVE039_OK")','puts("SAVE040_OK")')
        edit((render.parent.parent/'strumenti/prova039.inc').read_text(),(render.parent.parent/'strumenti/prova040.inc').read_text())
    return code.replace('Officina039','Officina040').replace('MEL_PROBE039','MEL_PROBE040')
