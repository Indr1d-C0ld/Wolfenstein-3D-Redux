def setup39(render,work,table):
    for j in range(10):
        assert not any(e[1]==740+j for e in table.values())
        table[f'L39{j}']=(1,740+j,1,1)
    original=(render/'demolition036.inc').read_text()
    (work/'doors039.inc').write_text(original.replace('if(c.hp!=0)continue;',
        'if(c.hp!=0 || (c.quiet&&g.pose39==g.Door39&&g.age39<12))continue;'))
    s=(work/'circuit038.h').read_text().replace('struct Network {','struct Network {\n'+(render/'gesture039.inc').read_text())
    s=s.replace('save38(o);','save38(o);save39(o);').replace('!copy.load38(input)','!copy.load38(input)||!copy.load39(input)')
    s=s.replace('if(c.door)return c.hp==3?', 'if(c.door&&c.quiet){return "DOOR36";}if(c.door)return c.hp==3?')
    (work/'circuit039.h').write_text(s)
    src=(render/'steps037.inc').read_text()
    i=src.index('g.ttl37=30');j=src.index('if(getenv("MEL_TRACE037")',i)
    src=src[:i]+'''g.play39(g.Coin39);g.landing39=last;g.wait39=28;
            '''+src[j:]
    (work/'steps039.inc').write_text(src)
    src=(render/'bodies038.inc').read_text()
    for event,pose in [('silent','Knife'),('drop','Drop'),('drag','Grab'),('stash','Locker')]:
        key=f'report("{event}38"'
        assert src.count(key)==1
        src=src.replace(key,f'g.play39(g.{pose}39);'+key)
    src=src.replace('g.play39(g.Locker39);','g.locker39=front;g.play39(g.Locker39);').replace('held->hidden&=~N38::Tow38;held=nullptr;', 'held->hidden&=~N38::Tow38;g.play39(g.Drop39);held=nullptr;')
    (work/'bodies039.inc').write_text(src)
def patch039(unit,code,render,work,qa):
    code=code.replace('circuit038.h','circuit039.h').replace('Officina038','Officina039')
    def edit(key,replacement):
        nonlocal code
        assert code.count(key)==1,(unit,key,code.count(key))
        code=code.replace(key,replacement)
    if unit=='wl_agent':
        edit('c.hp=0;c.quiet=true;','c.hp=0;c.quiet=true;n.play39(n.Door39);')
        edit('isRepeatable |= trig.repeatable;', '''if(spot->tile && (spot->tile->offsetVertical||spot->tile->offsetHorizontal))
                    Grid32::net().play39(Grid32::Network::Door39);
                isRepeatable |= trig.repeatable;''')
    if unit=='wl_act2':
        edit(str(render/'bodies038.inc'),str(work/'bodies039.inc'))
    if unit=='r_sprites':
        edit('alias=Props35::art(actor);','''alias=Props35::art(actor);
            auto &g=Grid32::net();
            if(g.pose39==g.Locker39&&g.locker39==Props35::cell(actor)&&Props35::kind(actor)==4&&actor->temp1<6){
                static const char *names[]={"L390","L391","L392","L393","L394","L395","L396","L397","L398","L399"};
                int angle=std::min(9,std::min(g.age39,39-g.age39));
                alias=names[angle];
            }''')
    if unit=='wl_draw':
        edit('void R_RenderView()',f'#include <vector>\n#include "{render}/view039.inc"\nvoid R_RenderView()')
        edit('haze34(); DrawPlayerWeapon ();','haze34(); if(!drawHands39())DrawPlayerWeapon ();')
        if qa:code=code.replace('getenv("MEL_PROBE038")?4','getenv("MEL_PROBE038")?2')
    if unit=='wl_play':
        edit(str(render/'demolition036.inc'),str(work/'doors039.inc'))
        edit(str(render/'steps037.inc'),str(work/'steps039.inc'))
        edit('static void tick32(){',f'#include "{render}/hands039.inc"\nstatic void tick32(){{')
        edit('Run27::steps37();','Run27::handsTick39();Run27::steps37();')
        if qa:
            edit('WIN038 relics','WIN039 relics')
            edit('auto save32=g.save();','''g.play39(g.Coin39);g.age39=9;g.landing39=561;g.wait39=19;
    auto save32=g.save();''')
            edit('puts("SAVE038_OK")','puts("SAVE039_OK")')
            edit((render.parent.parent/'strumenti/prova038.inc').read_text(),(render.parent.parent/'strumenti/prova039.inc').read_text())
    return code.replace('MEL_PROBE038','MEL_PROBE039')
