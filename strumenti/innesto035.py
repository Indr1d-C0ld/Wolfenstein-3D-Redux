def setup35(work,table):
    for i,name in enumerate('BOX35 OPEN35 SPLIT35 WOOD35 PANE35 CUT35 TANK35 LEAK35 FUSE35 BOOM35 IRON35 CASE35 DENT35 JUNK35 CHIP35 SHARD35 FLAKE35'.split(),207):
        table[name]=(1,i,1,{211:16,214:16,215:8,216:24,221:14,222:14,223:14}.get(i,1))
    sh=work/'render023.inc'
    sh.write_text(sh.read_text().replace('e.page==195?2:4','e.page==195||e.page==216||e.page==215?2:4'))
    sh.write_text(sh.read_text().replace('const int key=e.page','if(e.page>=221 && e.page<=223){phase=std::min(13,elapsed/2);}if(e.page==216)phase=std::min(23,elapsed/2);\n    const int key=e.page'))
    s=(work/'circuit034.h').read_text().replace('#pragma once','#pragma once\n#include <map>')
    s=s.replace('struct Network {','''struct Network {
    // At most four recent impacts per face, encoded by texture column.
    std::map<int,unsigned> marks;
    void scar(int p,int side,int u){
        unsigned &v=marks[p*4+side];
        v=(v<<8)|unsigned(u<1?1:u>255?255:u);
        if(getenv("MEL_TRACE035"))printf("SCAR35 p=%d face=%d u=%d\\n",p,side,u);
    }''')
    s=s.replace('return o.str();',"""o<<' '<<marks.size();for(auto &h:marks)o<<' '<<h.first<<' '<<h.second;
        return o.str();""")
    s=s.replace('if(!valid)return false;','''int count35;if(!valid||!(input>>count35)||unsigned(count35)>16384)return false;
        copy.marks.clear();
        for(int i=0;i<count35;i++){
            int index;unsigned bits;
            if(!(input>>index>>bits)||unsigned(index)>=16384||!bits)return false;
            copy.marks[index]=bits;
        }''')
    (work/'circuit035.h').write_text(s)
def patch035(unit,code,render,work,qa):
    def edit(key,replacement):
        nonlocal code
        assert code.count(key)==1,(unit,key,code.count(key))
        code=code.replace(key,replacement)
    code=code.replace('circuit034.h','circuit035.h').replace('Officina034','Officina035')
    common=f'#include "{render}/props035.h"\n'
    if unit=='wl_agent':
        edit('namespace Grid32 {',common+'namespace Grid32 {')
        edit('auto &n=net();int k;', '''auto &n=net();int k;
    auto crate=Props35::at(p);
    if(crate && Props35::kind(crate)==1 && crate->temp1<6){
        if(!n.held && crate->temp1<5){
            crate->temp1=5;
            Bag28::bag().add((p%3),Bag28::bag().roll(3500+p)%3);
            PlaySoundLocActor("debris/open",crate);
            if(getenv("MEL_TRACE035"))printf("OPEN35 tile=%d\\n",p);
        }
        n.held=true;return true;
    }''')
        edit('static void bullet(AActor *a){','static bool bullet(AActor *a,AActor *enemy){')
        first=code.index('static bool bullet(');last=code.index('\n}\n}',first)
        b=code[first:last].replace('return;','return false;')
        b=b.replace('if(tx<ty){','''bool vert=tx<ty;double t=std::min(tx,ty);
        if(enemy && t>((double(enemy->x)-a->x)*dx-(double(a->y)-enemy->y)*dy)/65536.)return false;
        if(vert){''')
        b=b.replace('if(!spot->tile)continue;', '''if(!spot->tile){
            AActor *target=Props35::at(i+64*j);
            if(target && (target->flags&FL_SOLID)){
                Props35::hit(target,false);return true;
            }
            continue;
        }
        if(enemy)return false;''')
        b=b.replace('if(s && !k && s->hits<2){','''if(!s && !spot->tile->offsetVertical && !spot->tile->offsetHorizontal){
            double v=vert?y+dy*t:x+dx*t;
            int u=int((v-floor(v))*256);
            if(vert?sx<0:sy>0)u=255-u;
            net().scar(i+64*j,vert?(sx>0?0:1):(sy>0?2:3),u);
        }
        if(s && !k && s->hits<2){''')
        code=code[:first]+b+'\n    return false;'+code[last:]
        edit('if(!closest){Grid32::bullet(self);return false;}','if(Grid32::bullet(self,closest)||!closest)return false;')
    if unit=='r_sprites':
        mark='void ScaleSprite(AActor *actor'
        edit(mark,common+mark)
        edit('tex=Raster016::sample(tex,view,elapsed,span,alias);','''if(!alias){
            alias=Props35::art(actor);
            if(alias)elapsed=actor->temp1>=30?actor->temp1-30:28-actor->movecount;
        }
        tex=Raster016::sample(tex,view,elapsed,span,alias);''')
    if unit=='wl_play':
        edit('namespace Run27 {',common+'namespace Run27 {')
        edit('static void sectors33()',f'#include "{render}/blast035.inc"\nstatic void sectors33()')
        edit('medals34();climate34();','medals34();climate34();tick35();')
        edit('climateHud34();toast34();','climateHud34();hud35();toast34();')
        if qa:
            edit('WIN034 relics','WIN035 relics')
            edit('auto save32=g.save();','''g.scar(777,2,114);g.scar(777,2,129);int crate35=0,glass35=0;
    for(AActor::Iterator it=AActor::GetIterator();it.Next();){
        AActor *a=it;
        if(Props35::kind(a)==1){crate35=Props35::cell(a);a->temp1=5;}
        if(Props35::kind(a)==2){glass35=Props35::cell(a);Props35::hit(a,true);}
    }
    auto save32=g.save();''')
            edit('puts("SAVE034_OK")','''auto c35=Props35::at(crate35),w35=Props35::at(glass35);
    if(!c35||!w35||c35->temp1!=5||w35->temp1!=6||(w35->flags&FL_SOLID))exit(105);
    puts("SAVE035_OK")''')
            edit((render.parent.parent/'strumenti/prova034.inc').read_text(),(render.parent.parent/'strumenti/prova035.inc').read_text())
            code=code.replace('MEL_PROBE034','MEL_PROBE035')
    if unit=='wl_draw':
        flash=(render/'effetti021.inc').read_text().replace('if(age>6)return;',"""if(age>6)return;
    // The engine reserves and remaps some indices after loading GAMEPAL.
    static byte light35[7][256];static bool ready35=false;
    if(!ready35){
        for(int i=0;i<256;i++)for(int k=1;k<=7;k++){
            auto c=GPalette.BaseColors[i];
            int r=std::min(255,int(c.r)+k*13);
            int g=std::min(255,int(c.g)+k*10);
            int b=std::min(255,int(c.b)+k*6);
            light35[k-1][i]=ColorMatcher.Pick(r,g,b);
        }
        ready35=true;
    }""").replace('pix=warm[level-1][pix]','pix=light35[level-1][pix]')
        edit(f'#include "{render}/effetti021.inc"',flash)
        edit('void ScalePost()', '#include "colormatcher.h"\nvoid ScalePost()')
        edit('int ywcount, yoffs, yw, yd, yendoffs;', '''int ywcount, yoffs, yw, yd, yendoffs;
    unsigned dents=0;
    auto &marks=Grid32::net().marks;
    if(!marks.empty() && lasttilehit && (lastside==0||lastside==1)){
        int p=lasttilehit->GetX()+64*lasttilehit->GetY();
        int side=lastside?(viewx/65536<p%64?0:1):(viewy/65536<p/64?2:3);
        auto it=marks.find(4*p+side);
        if(it!=marks.end())dents=it->second;
    }
    auto scar35=[&](int row)->byte{
        byte orig=postsource[row];
        for(unsigned bits=dents;bits;bits>>=8){
            int u=bits&255,dx=(lasttexture>>8)-u;
            if(abs(dx)>15)continue;
            int dy=row*256/(texyscale>>2)-128+int((bits^(bits>>5))%9)-4;
            int r=dx*dx+dy*dy+((dx*9+dy*13+u)&15);
            if(r<42)return GPalette.BlackIndex;
            if(r<108)return dy>2?ColorMatcher.Pick(213,190,154):ColorMatcher.Pick(53,42,36);
            if(r<185 && ((u+dx*3+dy*7)&7)<2)return ColorMatcher.Pick(96,81,69);
        }
        return orig;
    };''')
        assert code.count('curshades[postsource[yw]]')==2
        code=code.replace('curshades[postsource[yw]]','curshades[dents?scar35(yw):postsource[yw]]').replace('MEL_PROBE034','MEL_PROBE035')
    return code
