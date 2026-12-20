def patch030(unit,code,render,qa):
    def edit(key,replacement):
        nonlocal code
        assert code.count(key)==1,(unit,key,code.count(key))
        code=code.replace(key,replacement)
    if unit=='wl_draw':
        edit('static void bake() {','''static uint8_t fixed30[size*size],pulse30[size*size];
    static int lit30[size*size],count30;
    static void bake() {
        count30=0;memset(pulse30,0,sizeof pulse30);''')
        edit('flags[p]>2','flags[p]>3')
        edit('int value=int((flags[p]==1?88:70)*f*f+.5f);','int value=int((flags[p]==3?108:flags[p]==1?88:70)*f*f+.5f);')
        edit('uint8_t &out=lux[j*size+i];','uint8_t &out=(flags[p]==3?pulse30:lux)[j*size+i];')
        edit('if(changed) bake();','''if(changed){
                bake();
                memcpy(fixed30,lux,sizeof lux);
                for(int i=0;i<size*size;++i)if(pulse30[i]>fixed30[i])lit30[count30++]=i;
            }
            static int previous=-1;
            const int tick=gamestate.TimeCount/5;
            if(changed || tick!=previous){
                previous=tick;
                const int wave[]={68,71,77,85,92,97,100,98,93,86,80,74,71,68,66,65};
                int power=wave[tick%16];
                if(Run27::run().machines&1)power=(power+200)/3;
                if(Watch26::state().until>gamestate.TimeCount)power=wave[(2*tick)%16];
                for(int k=0;k<count30;k++){
                    int i=lit30[k];
                    int value=pulse30[i]*power/100;
                    lux[i]=value>fixed30[i]?value:fixed30[i];
                }
                if(getenv("MEL_TRACE030") && tick<18)printf("LUX030 tick=%d power=%d pixels=%d\\n",tick,power,count30);
            }''')
        if qa:
            edit('if(m.floor && m.hp && gamestate.secretcount && (tick<last || tick-last>=12)){','if(m.floor && (tick<last || tick-last>=(tick<90?5:25))){')
    if unit=='wl_play' and qa:
        edit('WIN029 relics','WIN030 relics')
        edit('SAVE029_OK','SAVE030_OK')
        edit('if(!getenv("MEL_QA_INPUT")){','''if(getenv("MEL_FREEZE030") && gamestate.TimeCount<100){
    if(gamestate.TimeCount==95){puts("POSE030");exit(0);}
 }else if(!getenv("MEL_QA_INPUT")){''')
    return code
