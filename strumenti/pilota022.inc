// QA build only. Stationary invulnerable observer.
players[0].mo->health=players[0].health=1000;
if(gamestate.TimeCount>=atoi(getenv("MEL_END022"))){
    puts("END022");fflush(stdout);exit(0);
}
