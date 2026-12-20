// Pre-indexed, bottom-centred frames. Reserve index zero for transparency.
static bool drawHands39(){
    auto &g=Grid32::net();auto &pl=players[ConsolePlayer];
    if(!pl.mo||pl.health<=0||!g.count36||Battle::state().reload||
        control[ConsolePlayer].buttonstate[bt_attack]||Battle::state().kick)return false;
    int pose=g.pose39,frame=g.age39/2;
    if(!pose&&g.dragging38){pose=g.Drag39;frame=g.walk39/2;}
    if(!pose)return false;
    static std::vector<unsigned char> frames[9];
    auto &bank=frames[pose];
    if(bank.empty()){
        char key[9];snprintf(key,sizeof key,"HAND039%d",pose);
        int id=Wads.CheckNumForName(key);
        int size=g.frames39(pose)*320*160;
        if(id<0||Wads.LumpLength(id)!=size){printf("MISSING039 %d\n",pose);return false;}
        FMemLump data=Wads.ReadLump(id);
        auto src=static_cast<const unsigned char*>(data.GetMem());
        bank.assign(src,src+size);
    }
    const unsigned char *src=bank.data()+frame*320*160;
    const int w=std::min(int(viewwidth),int(viewheight)*2),left=(viewwidth-w)/2;
    for(int y=0;y<viewheight;y++){
        auto row=src+320*(y*160/viewheight);
        auto dest=vbuf+y*vbufPitch+left;
        for(int x=0;x<w;x++){
            unsigned char c=row[x*320/w];
            if(c)dest[x]=c;
        }
    }
    if(getenv("MEL_TRACE039"))printf("HAND39 %d %d %d\n",int(gamestate.TimeCount),pose,frame);
    return true;
}
