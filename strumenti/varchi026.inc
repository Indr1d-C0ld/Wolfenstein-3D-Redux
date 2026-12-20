// QA: compare flood reachability between the tiles on either side of the gold gate.
if(const char *gate=getenv("MEL_GATE026")){
    static int prior=-1;
    int p=atoi(gate);
    if(p<65||p>4030)exit(70);
    int d=open(p-1)&&open(p+1)?1:64;
    Field f;f.flood(p-d,4095);
    int linked=f.dist[p+d]>=0;
    if(linked!=prior){
        printf("GATE026 tick=%d cell=%d linked=%d\n",gamestate.TimeCount,p,linked);
        prior=linked;
    }
    if(linked!=int(open(p)))exit(71);
}
