// QA only. Test the actual loaded bindings and native input processing.
if(getenv("MEL_QA_INPUT") && gamestate.TimeCount>=8){
    static int stage=0;
    const int keys[]={SDL_SCANCODE_W,SDL_SCANCODE_S,SDL_SCANCODE_A,SDL_SCANCODE_D,SDL_SCANCODE_E,SDL_SCANCODE_R,SDL_SCANCODE_LSHIFT};
    if(stage<7)Keyboard[keys[stage]]=true;
    MouseWheel[di_south]=stage==10;MouseWheel[di_north]=stage==11;
    PollControls(true);
    auto &c=control[0];
    bool tests[]={c.controly<0,c.controly>0,c.controlstrafe<0&&!c.controlx,c.controlstrafe>0&&!c.controlx,
      bool(c.buttonstate[bt_use]),bool(c.buttonstate[bt_reload]),bool(c.buttonstate[bt_run]),
      bool(c.buttonstate[bt_attack]),bool(c.buttonstate[bt_use]),c.controlx>0&&!c.controly,
      bool(c.buttonstate[bt_nextweapon]),bool(c.buttonstate[bt_prevweapon])};
    printf("INPUT025 %d %d grab=%d\n",stage,tests[stage],IN_IsInputGrabbed());
    if(!tests[stage])exit(9);
    if(stage<7)Keyboard[keys[stage]]=false;
    if(++stage==12){printf("INPUT_OK\n");exit(0);}
}else PollControls(!i);
