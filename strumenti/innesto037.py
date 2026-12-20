def setup37(render,work):
    shader=work/'render023.inc'
    text=shader.read_text().replace('if(e.page>=194)','if(e.kind!=2 && e.page>=194)').replace('if(e.page==216)phase','if(e.kind!=2 && e.page==216)phase').replace('if(e.page>=221 &&','if(e.kind!=2 && e.page>=221 &&')
    text=text.replace('const int key=e.page*10000','''bool guard37=e.kind==2 && yaw==0 && e.page>=200 && e.page<=232 && (e.page-200)%8==0;
    const int key=(e.page+(guard37?500:0))*10000''')
    shader.write_text(text)
    s=(work/'circuit036.h').read_text().replace('struct Network {','struct Network {\n'+(render/'stealth037.inc').read_text())
    s=s.replace('save36(o);','save36(o);save37(o);').replace('!copy.load36(input)','!copy.load36(input)||!copy.load37(input)')
    (work/'circuit037.h').write_text(s)
def patch037(unit,code,render,work,qa):
    code=code.replace('circuit036.h','circuit037.h').replace('Officina036','Officina037')
    def edit(key,replacement):
        nonlocal code
        assert code.count(key)==1,(unit,key,code.count(key))
        code=code.replace(key,replacement)
    if unit=='wl_agent':
        key='static const int MAXTHRUST = 0x5800l * 2;'
        edit(key,key+'\n    if(Grid32::net().low37>=6)speed=speed*45/100;')
    if unit=='wl_draw':
        edit('viewz = curbob - players[ConsolePlayer].mo->viewheight;', 'viewz = curbob - players[ConsolePlayer].mo->viewheight + Grid32::net().low37*65536;')
        edit('void R_RenderView()',f'#include "{render}/hud037.inc"\nvoid R_RenderView()')
        edit('\tR_RenderView();','\tR_RenderView();hud37();')
    if unit=='wl_act2':
        if qa:
            edit('static bool patrol(AActor *a){','''bool probe37(AActor *a){return sense37(a);}
static bool patrol(AActor *a){''')
        edit('ACTION_FUNCTION(A_Look)\n', 'namespace Watch26 { static bool sense37(AActor*); }\nACTION_FUNCTION(A_Look)\n')
        edit('SightPlayer(self, minseedist','if(Watch26::sense37(self))SightPlayer(self, minseedist')
        edit('namespace Watch26 {\nstatic int cell',f'#include "{render}/sight037.inc"\nnamespace Watch26 {{\nstatic int cell')
        edit('static bool patrol(AActor *a){',f'#include "{render}/search037.inc"\nstatic bool patrol(AActor *a){{')
        edit('if(clearSmoke34(a,players[0].mo)&&SightPlayer','if(sense37(a)&&clearSmoke34(a,players[0].mo)&&SightPlayer')
        edit('if(fault33(a->movecount) && here','sweep37(a,home,here);\n        if(fault33(a->movecount) && here')
        edit('if(!b->target && b->SeeState','if(Watch26::sense37(b) && !b->target && b->SeeState')
        edit('report("noise36",cell(best),source);start(best,source);','''report("noise36",cell(best),source);start(best,source);
            auto &job=g.sweep37[-best->temp1];job.goal=source;job.phase=0;job.until=now+1050;
            s.until=std::max(int(s.until),job.until);''')
        edit('if(s.lastShot!=Battle::state().seq){','if(s.lastShot!=Battle::state().seq){g.flash37=28;')
    if unit=='wl_play':
        key='if(!Grid32::pending().empty()'
        edit(key,'''int rm=Wads.CheckNumForName(floor==1?"ROOM0371":floor==2?"ROOM0372":"ROOM0373");
            if(rm>=0&&Wads.LumpLength(rm)==4104){
                FMemLump l=Wads.ReadLump(rm);auto data37=static_cast<const unsigned char*>(l.GetMem());
                if(!memcmp(data37,n.tag,8))memcpy(n.rooms37,data37+8,4096);
            }
            '''+key)
        edit('namespace Run27 {',f'#include "{work}/light033.h"\nnamespace Run27 {{\n#include "{render}/steps037.inc"')
        edit('Watch26::tick(); Run27::tick();','''Run27::steps37();
if(players[0].mo)Grid32::net().expose37=Forge::active?Forge::sample(players[0].mo->x,players[0].mo->y):24;
Watch26::tick(); Run27::tick();''')
        if qa:
            edit('namespace Run27 {','namespace Watch26 { bool probe37(AActor*); } namespace Run27 {')
            edit('WIN036 relics','WIN037 relics')
            edit('auto save32=g.save();','''g.coins37=1;g.low37=8;g.stride37=1234;g.sweep37[300].goal=450;
    auto save32=g.save();''')
            edit('puts("SAVE036_OK")','puts("SAVE037_OK")')
            edit((render.parent.parent/'strumenti/prova036.inc').read_text(),(render.parent.parent/'strumenti/prova037.inc').read_text())
    return code.replace('MEL_PROBE036','MEL_PROBE037')
