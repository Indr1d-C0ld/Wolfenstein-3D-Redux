def setup41(render,work):
    p=work/'circuit039.h'
    s=p.read_text().replace('int pose39=0','int target41=0,delay41=0,anchor41=0;bool latch41=false;\nint pose39=0')
    s=s.replace('return pose>=1&&pose<=8?', 'if(pose>=9&&pose<=15){return 24;}return pose>=1&&pose<=8?')
    s=s.replace("<<locker39;","<<locker39<<' '<<target41<<' '<<delay41<<' '<<latch41<<' '<<anchor41;")
    s=s.replace('>>locker39)&&unsigned(locker39)', '''>>locker39>>target41>>delay41>>latch41>>anchor41)&&unsigned(anchor41)<4096&&unsigned(target41)<4096&&
        unsigned(delay41)<=40&&(!target41||(pose39>=9&&delay41>=7&&age39<delay41))&&unsigned(locker39)''')
    s=s.replace('unsigned(pose39)<=8','unsigned(pose39)<=15')
    s=s.replace('pose39?2*frames39(pose39):1','pose39>=9?delay41+18:pose39?2*frames39(pose39):1')
    p.write_text(s)

def patch041(unit,code,render,work,qa):
    def edit(key,new):
        nonlocal code
        assert code.count(key)==1,(unit,key[:70],code.count(key))
        code=code.replace(key,new)
    if unit=='wl_agent':
        code=code.replace('n.play39(n.Door39);','')
        start=code.index('void APlayerPawn::Cmd_Use()')
        i=code.index('if(Grid32::use(checkx',start)
        j=code.index('\n}',code.index('P_ChangeSwitchTexture(spot',i))+2
        effect=code[i:j].replace('this','self').replace('GiveInventory(','self->GiveInventory(')
        effect=effect.replace('Grid32::net().play39(Grid32::Network::Door39);','Grid32::net().held=true;')
        code=code[:start]+'''static void apply41(APlayerPawn *self,int checkx,int checky,MapTrigger::Side direction){
    '''+effect+'\n'+(render/'contatto041.inc').read_text()+code[start:i]+'''auto &g=Grid32::net();
    int p=checkx+64*checky,delay=0;
    if(g.count36){
        if(g.latch41||g.target41)return;
        int kind=Grid32::kind41(p,delay);
        if(kind){
            if(Grid32::busy41())return;
            g.latch41=true;
            Grid32::begin41(p,kind,delay);
            return;
        }
    }
    apply41(this,checkx,checky,direction);
}'''+code[j:]
    if unit=='wl_play':
        edit('namespace Run27 {','namespace Grid32 {void advance41();} namespace Run27 {')
        edit('Run27::handsTick39();','Run27::handsTick39();Grid32::advance41();')
        edit('#include "'+str(render/'hands039.inc')+'"',(render/'hands039.inc').read_text().replace('2*g.frames39(g.pose39)','(g.pose39>=9?g.delay41+18:2*g.frames39(g.pose39))'))
        edit('it()?"USA   Apri cassa":"USE   Open crate"','it()?"Tieni USA   Solleva":"Hold USE   Lift"')
        edit('it()?"USA":"USE",label','k==2?(it()?"Tieni USA":"Hold USE"):(it()?"USA":"USE"),label')
        edit(f'#include "{work}/doors039.inc"',(work/'doors039.inc').read_text().replace('USA porta','Tieni USA porta').replace('USE door','Hold USE door'))
        if qa:
            edit('g.play39(g.Coin39);g.age39=9;g.landing39=561;g.wait39=19;', 'g.play39(10);g.age39=9;g.target41=g.anchor41=g.cuts[1].p;g.delay41=33;g.latch41=true;')
            edit('WIN040 relics','WIN041 relics')
            edit('puts("SAVE040_OK")','puts("SAVE041_OK")')
            root=render.parent.parent
            edit((root/'strumenti/prova040.inc').read_text(),'if(getenv("MEL_FORCE041")){\n'+(root/'strumenti/resistenza041.inc').read_text()+'\n}else{\n'+(root/'strumenti/prova041.inc').read_text()+'\n}')
            edit('// Run tics', '''// Run tics
        if(getenv("MEL_BATCH041")&&getenv("MEL_ROUTE")&&!getenv("MEL_PROBE041"))tics=6;''')
            edit('if(use && !pressed &&', '''if(pressed&&use>=90&&use<=95&&waiting%70==0)pressed=false;
    if(use && !pressed && !Battle::state().kick && !Battle::state().reload &&''')
            edit('if(use>=800 && pressed)', 'if(Grid32::net().target41){cmd.buttonstate[bt_use]=true;}else {\n if(use>=800 && pressed)')
            edit('if(use<800 && use!=54)cmd.controly=-70;', 'if(use<800 && use!=54)cmd.controly=-70;\n }')
    if unit=='wl_draw':
        edit('frames[9];','frames[16];')
        edit('snprintf(key,sizeof key,"HAND039%d",pose);','''if(pose>=9)snprintf(key,sizeof key,"GRIP041%c",'A'+pose-9);
        else snprintf(key,sizeof key,"HAND039%c",'0'+pose);''')
        edit('if(!pose)return false;', '''if(!pose)return false;
    int shift41=0;
    if(pose>=9){
        frame=g.target41?14*g.age39/std::max(1,g.delay41):14+std::max(0,g.age39-g.delay41)/2;
        frame=std::min(23,frame);
        if(g.anchor41){
            double angle=double(pl.mo->angle)*6.28318530718/4294967296.;
            double dx=g.anchor41%64+.5-pl.mo->x/65536.,dy=g.anchor41/64+.5-pl.mo->y/65536.;
            shift41=std::max(-64,std::min(64,int(149*(dx*std::sin(angle)+dy*std::cos(angle)))));
            if(!g.target41)shift41=shift41*(23-frame)/9;
        }
    }''')
        edit('unsigned char c=row[x*320/w];','int u=x*320/w-shift41;if(unsigned(u)>=320)continue;unsigned char c=row[u];')
    return code.replace('Officina040','Officina041').replace('MEL_PROBE040','MEL_PROBE041')
