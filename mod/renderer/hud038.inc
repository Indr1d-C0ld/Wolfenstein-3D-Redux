static void hud38(){
    auto &g=Grid32::net();
    static const char *it38[]={"","Z   Elimina","X   Trascina","X   Lascia","L   Nascondi   X   Lascia","Occupato   X   Lascia","Tieni C   poi Z"};
    static const char *en38[]={"","Z   Takedown","X   Drag","X   Drop","L   Hide   X   Drop","Occupied   X   Drop","Hold C   then Z"};
    static const char *msg[]={"","Eliminazione silenziosa","Corpo a terra","Corpo nascosto","Caduto scoperto"};
    static const char *eng[]={"","Silent takedown","Body dropped","Body concealed","Body discovered"};
    if(g.notice38)say(14,72,(it()?msg:eng)[g.message38],CR_GOLD);
    if(g.prompt38)say(14,60,(it()?it38:en38)[g.prompt38],CR_WHITE);
}
