def setup34(render,work,table):
    for i,name in enumerate('MAT34 WET34 ARC34 FOAM34 BLAZE34'.split()):
        table[name]=(1,202+i,1,[1,16,16,1,24][i])
    light=work/'light033.h'
    light.write_text(light.read_text().replace('if(s.live())return base;', '''if(s.spread && n.depth[p]<=4)return 123-18*n.depth[p]+(s.phase33*7)%21;
    if(s.live())return base;'''))
    s=(work/'circuit033.h').read_text()
    s=s.replace('namespace Grid32 {',f'#include "{render}/awards034.h"\nnamespace Grid32 {{',1)
    s=s.replace('int beacon()', (render/'hazard034.inc').read_text()+'    int beacon()')
    s=s.replace('return age<0?', '''if(foam)return "FOAM34";
        if(arc)return "ARC34";
        if(wet && (age<0||age>=48))return "WET34";
        if(age>=48 && smoke>40)return "SMOKE33";
        return age<0?''').replace('age<260?"SMOKE33":"ASH33"','"ASH33"')
    s=s.replace('if(b[i].spill(j)==cell)return b[i].leak(j);','{if(b[i].mat(j)==cell)return b[i].surface();if(b[i].spill(j)==cell)return b[i].leak(j);}')
    fields=dict(wet=490,fan=1,smoke=350,spread=245,foam=280,spent=1,arc=25)
    s=s.replace('<<s.burn;','<<s.burn' + ''.join("<<' '<<s."+k for k in fields)+';')
    s=s.replace('>>s.burn))','>>s.burn'+''.join('>>s.'+k for k in fields)+'))')
    s=s.replace('unsigned(s.dark)>700',''.join(f'unsigned(s.{k})>{v}||' for k,v in fields.items())+'unsigned(s.dark)>700')
    s=s.replace('inline bool trace()', '''inline int density(int cell){
    auto &n=net();if(unsigned(cell)>=4096||!n.owner[cell])return 0;
    int d=n.depth[cell];
    return d>4?0:n.b[n.owner[cell]-1].smoke*(5-d)/5;
}
inline bool clear34(int p,int q){
    int dx=q%64-p%64,dy=q/64-p/64;
    int steps=abs(dx)+abs(dy);
    if(steps<=2)return true;
    for(int i=0;i<=steps;i++){
        int x=(p%64*steps+dx*i+steps/2)/steps,y=(p/64*steps+dy*i+steps/2)/steps;
        if(density(x+64*y)>=170)return false;
    }
    return true;
}
inline bool trace()''')
    s=s.replace('auto &n=net();n.last=', '''if(!strcmp(action,"breaker"))award(s->live()?35:30);
    if(!strcmp(action,"lever")&&s->armed)award(31);
    if(!strcmp(action,"bullet")&&s->hits==2)award(32);
    if(!strcmp(action,"trip"))award(34);
    if(!strcmp(action,"valve"))award(36);
    auto &n=net();n.last=''')
    (work/'circuit034.h').write_text(s)
def patch034(unit,code,render,work,qa):
    def edit(key,replacement):
        nonlocal code
        assert code.count(key)==1,(unit,key,code.count(key))
        code=code.replace(key,replacement)
    code=code.replace('circuit033.h','circuit034.h').replace('Officina033','Officina034')
    if unit=='wl_play':
        edit('static void sectors33()',f'#include "{render}/gallery034.inc"\n#include "{render}/climate034.inc"\nstatic void sectors33()')
        edit('if(!control[0].buttonstate[bt_use])','if(pl.mo && pl.health>0){medals34();climate34();}\n    if(!control[0].buttonstate[bt_use])')
        edit('if(d>1)continue;', 'if(d>1 && !(shock&&s.soaked(a->tilex+64*a->tiley)))continue;')
        edit('bool shock=s.flash==28;', '''bool shock=s.flash==28;
        if(shock&&!s.burn)s.burn=1;
        if(shock&&s.wet){s.arc=25;Grid32::award(38);}''')
        edit('trace("kit");','trace("kit");Grid32::award(53);')
        edit('notice28();hud29();hud32();','notice28();hud29();hud32();climateHud34();toast34();')
        code=code.replace('H[%d] I J','H[%d] I J G')
        edit('else if(Keyboard[SDL_SCANCODE_J])journal29();','else if(Keyboard[SDL_SCANCODE_G])gallery34();else if(Keyboard[SDL_SCANCODE_J])journal29();')
        edit('r.xp+=50;trace("exit");','''r.xp+=50;trace("exit");
        Grid32::award(53+r.floor);
        if(players[0].health==100)Grid32::award(57);
        if(r.floor==3)Grid32::award(gamestate.killtotal?59:58);''')
        edit('}else say(32,159,it()?"INVIO termina":"ENTER finish",CR_GOLD);','''}else {
            say(32,159,it()?"INVIO fine   G traguardi":"ENTER end   G medals",CR_GOLD);
            if(page==2){auto &a=Grid32::album();if(a.end){int id=a.queue[a.end-1];icon34(id,262,12,30);
                say(32,145,it()?badges34[id].name:badges34[id].english,CR_LIGHTBLUE);}}
        }''')
        edit('if(!page && Keyboard[SDL_SCANCODE_ESCAPE])','if(Keyboard[SDL_SCANCODE_G]){gallery34();continue;}\n        if(!page && Keyboard[SDL_SCANCODE_ESCAPE])')
        if qa:
            code=code.replace('WIN033 relics','WIN034 relics').replace('SAVE033_OK','SAVE034_OK')
            edit('auto save32=g.save();','g.b[0].foam=82;g.b[0].spent=1;g.b[1].smoke=233;g.b[1].wet=310;auto save32=g.save();')
            edit((render.parent.parent/'strumenti/prova033.inc').read_text(),(render.parent.parent/'strumenti/prova034.inc').read_text())
            code=code.replace('MEL_PROBE033','MEL_PROBE034')
    if unit=='wl_agent':
        edit(f'#include "{render}/controls032.inc"',(render/'controls032.inc').read_text().replace('s->toggle();','if(s->hits==2){award(33);}s->toggle();'))
    if unit=='wl_act2':
        edit('namespace Watch26 {','''static bool clearSmoke34(AActor *a,AActor *b){
    return a && b && Grid32::clear34(a->tilex+64*a->tiley,b->tilex+64*b->tiley);
}
namespace Watch26 {''')
        code=code.replace('CheckLine(a,a->target)','(clearSmoke34(a,a->target)&&CheckLine(a,a->target))')
        code=code.replace('if(SightPlayer(a,','if(clearSmoke34(a,players[0].mo)&&SightPlayer(a,')
        code=code.replace('if (CheckLine (self, target))','if (clearSmoke34(self,target)&&CheckLine (self, target))')
        code=code.replace('&& CheckLine(self, self->target)','&& clearSmoke34(self,self->target) && CheckLine(self, self->target)')
    if unit=='r_sprites':
        edit('!strcmp(cls,"Fuel33")','!strcmp(cls,"Fuel33")||!strcmp(cls,"Mat34")')
    if unit=='wl_draw':
        edit('void R_RenderView()\n{',f'#include "{render}/fog034.inc"\nvoid R_RenderView()\n{{')
        edit('Battle::flash(); DrawPlayerWeapon','Battle::flash(); haze34(); DrawPlayerWeapon')
        code=code.replace('MEL_PROBE033','MEL_PROBE034')
    return code
