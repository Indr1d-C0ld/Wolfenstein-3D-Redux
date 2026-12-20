def patch031(unit,code,render,qa):
    def edit(key,replacement):
        nonlocal code
        assert code.count(key)==1,(unit,key,code.count(key))
        code=code.replace(key,replacement)
    if unit=='wl_play':
        edit('namespace Run27 {',f'#include "{render}/fabbrica031.inc"\nnamespace Run27 {{')
        edit('int n=stage();auto &r=run();','int n=stage();Factory31::enter(n);auto &r=run();')
        edit('Watch26::tick(); Run27::tick();','Watch26::tick(); Run27::tick(); Factory31::tick();')
        if qa:
            edit('WIN030 relics','WIN031 relics')
            edit('SAVE030_OK','SAVE031_OK')
            edit('if(gamestate.TimeCount==95){puts("POSE030");exit(0);}', '''if(gamestate.TimeCount==95){puts("POSE031");exit(0);}
    if(getenv("MEL_SWITCH031")){
        if(gamestate.TimeCount==30)Run27::run().machines=1;
        if(gamestate.TimeCount==60){Run27::run().machines=3;Watch26::state().until=100;}
    }''')
    if unit=='r_sprites':
        mark='if(!strcmp(cls,"Ivy24"))alias="IVY24";'
        edit(mark,mark+'''
        if(!strcmp(cls,"Vent31"))alias="VENT31";
        if(!strcmp(cls,"Arc31"))alias=(Run27::run().machines&1)&&Watch26::state().until<=gamestate.TimeCount?"COLD31":"ARC31";
        if(!strcmp(cls,"Leak31"))alias=(Run27::run().machines&2)?"DRY31":"LEAK31";''')
        mark='const unsigned int texWidth = tex->GetWidth();'
        idx=code.index(mark,code.index('void ScaleSprite(AActor *actor'))
        code=code[:idx]+r"""if(getenv("MEL_SHOW031") && gamestate.TimeCount%10<2)
            printf("FX31 %s tile=%d center=%d top=%d size=%d x=%d t=%d\n",tex->Name.GetChars(),actor->tilex+64*actor->tiley,xcenter,upperedge>>3,height>>3,actx,gamestate.TimeCount);
        """+code[idx:]
    if unit=='wl_draw':
        edit('static void bake() {','static uint8_t red31[size*size];\n    static void bake() {\n        memset(red31,0,sizeof red31);')
        edit('flags[p]>3','flags[p]>4')
        edit('flags[p]==3?108','flags[p]==4?126:flags[p]==3?108')
        edit('flags[p]==3?pulse30:lux','flags[p]==4?red31:flags[p]==3?pulse30:lux')
        edit('if(pulse30[i]>fixed30[i])','if(pulse30[i]>fixed30[i] || red31[i]>fixed30[i])')
        edit('for(int k=0;k<count30;k++){','''bool alarm=Watch26::state().until>gamestate.TimeCount;
                int emergency=alarm?wave[(tick*2)%16]:(Run27::run().machines&1)?80:wave[tick%16];
                if(getenv("MEL_TRACE031") && tick<20)printf("LIGHT31 t=%d emergency=%d restored=%d alarm=%d\\n",tick,emergency,int(bool(Run27::run().machines&1)),int(alarm));
                for(int k=0;k<count30;k++){''')
        edit('int value=pulse30[i]*power/100;','int value=std::max(int(pulse30[i])*power,int(red31[i])*emergency)/100;')
    return code
