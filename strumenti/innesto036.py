def setup36(render,work,table):
    for i,name in enumerate("WALL36 CRACK36 GAP36 FUSEW36 DOOR36 BEND36 RIP36 FUSED36 RUB36 SCR36".split(),224):
        table[name]=(int(i>=232),i,1,16 if i in (227,231) else 1)
    s=(work/'circuit035.h').read_text().replace('struct Network {','struct Network {\n'+(render/'cuts036.inc').read_text())
    s=s.replace('const char *alias(int cell){','const char *alias(int cell){int i36=index36(cell);if(i36>=0 && cuts[i36].hp>=0)return look36(i36);')
    s=s.replace('return o.str();','save36(o);return o.str();').replace('*this=copy;return true;','if(!copy.load36(input)){return false;}*this=copy;return true;')
    (work/'circuit036.h').write_text(s)
    (work/'props036.h').write_text((render/'props035.h').read_text().replace('PlaySoundLocActor(sound,a);','PlaySoundLocActor(sound,a);if(a->temp1==6)Grid32::net().heard36(cell(a),k==2?14:10);'))

def patch036(unit,code,render,work,qa):
    def edit(key,replacement):
        nonlocal code
        assert code.count(key)==1,(unit,key,code.count(key))
        code=code.replace(key,replacement)
    code=code.replace('circuit035.h','circuit036.h').replace('Officina035','Officina036').replace(str(render/'props035.h'),str(work/'props036.h'))
    if unit=='wl_agent':
        edit('auto crate=Props35::at(p);','''int ci=n.index36(p);
    if(ci>=0&&n.cuts[ci].hp>0){
        auto &c=n.cuts[ci];if(c.door&&n.charge36!=ci&&!n.held){c.hp=0;c.quiet=true;}
        n.held=true;return true;
    }
    auto crate=Props35::at(p);''')
        edit('if(enemy)return false;','''if(enemy)return false;
        int ci=net().index36(i+j*64);
        if(ci>=0){net().hit36(ci,1);PlaySoundLocGlobal("debris/knock",i*65536+32768,j*65536+32768);return true;}''')
    if unit=='r_sprites':
        edit('if(!strcmp(cls,"Kiln24"))','''if(!strcmp(cls,"Rubble36"))alias="RUB36";
        if(!strcmp(cls,"Scrap36"))alias="SCR36";
        if(!strcmp(cls,"Kiln24"))''')
    if unit=='wl_act2':
        key='s.lastTick=now;investigate33(now);'
        edit(key,key+'''
    auto &g=Grid32::net();
    if(g.noise36){
        int source=g.noise36,range=g.range36;g.noise36=g.range36=0;
        Field sound;sound.flood(source,range);int cost=range+1;AActor *best=nullptr;
        for(AActor::Iterator it=AActor::GetIterator();it.Next();){
            AActor *a=it;
            if(a->health<=0||a->temp1>=0||a->target||(a->flags&FL_ATTACKMODE)||!Team22::role(a)||a->movecount>0)continue;
            int d=sound.dist[cell(a)];
            if(d>0&&d<cost){best=a;cost=d;}
        }
        if(best){s.signal=source;s.until=std::max(int(s.until),now+700);
            report("noise36",cell(best),source);start(best,source);}
    }''')
    if unit=='wl_play':
        key='n.init(static_cast<const unsigned char*>(data.GetMem()),Wads.LumpLength(lump),gamestate.mapname);'
        edit(key,key+'''
            int cut=Wads.CheckNumForName(floor==1?"CUT0361":floor==2?"CUT0362":"CUT0363");
            if(cut>=0){FMemLump m36=Wads.ReadLump(cut);n.init36(static_cast<const unsigned char*>(m36.GetMem()),Wads.LumpLength(cut));}''')
        blast=(render/'blast035.inc').read_text().replace('blast35(AActor *src){','blast35(AActor *src,int center=-1){').replace('int p=Props35::cell(src);','int p=src?Props35::cell(src):center;Grid32::net().heard36(p,27);')
        blast=blast.replace('PlaySoundLocActor("works/burst",src);','PlaySoundLocGlobal("works/burst",(p%64<<16)+32768,(p/64<<16)+32768);')
        blast=blast.replace('if(spot->tile &&','if(spot->tile && cost[i]<2){int idx=Grid32::net().index36(v);if(idx>=0)Grid32::net().hit36(idx,6);} if(spot->tile &&')
        edit(f'#include "{render}/blast035.inc"',blast+f'\n#include "{render}/demolition036.inc"')
        edit('climate34();tick35();','climate34();tick35();tick36();')
        edit('hud35();toast34();','hud35();hud36();toast34();')
        if qa:
            edit('WIN035 relics','WIN036 relics')
            edit('auto save32=g.save();','''if(!g.count36)exit(115);
    g.cuts[0].hp=3;g.stock36=1;g.timer36=73;g.charge36=0;
    g.cuts[1].hp=0;g.cuts[1].quiet=true;Run27::tick36();
    auto save32=g.save();''')
            edit('puts("SAVE035_OK")','''int pos36=g.cuts[1].p;
    if(map->GetSpot(pos36%64,pos36/64,0)->tile||g.timer36!=72)exit(116);
    puts("SAVE036_OK")''')
            edit((render.parent.parent/'strumenti/prova035.inc').read_text(),(render.parent.parent/'strumenti/prova036.inc').read_text())
    return code.replace('MEL_PROBE035','MEL_PROBE036')
