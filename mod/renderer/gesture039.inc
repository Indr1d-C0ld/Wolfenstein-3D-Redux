enum Pose39 { Draw39=1,Door39,Locker39,Coin39,Grab39,Drag39,Drop39,Knife39 };
int pose39=0,age39=0,walk39=0,landing39=0,wait39=0,knife39=-1,locker39=0;
static int frames39(int pose){
    static const int counts[]={0,18,16,20,18,12,16,10,16};
    return pose>=1&&pose<=8?counts[pose]:0;
}
void play39(int pose){
    pose39=pose;age39=0;
    if(getenv("MEL_TRACE039"))printf("POSE39 %d\n",pose);
}
void save39(std::ostringstream &o)const{
    o<<' '<<pose39<<' '<<age39<<' '<<walk39<<' '<<landing39<<' '<<wait39<<' '<<knife39<<' '<<locker39;
}
bool load39(std::istringstream &in){
    return (in>>pose39>>age39>>walk39>>landing39>>wait39>>knife39>>locker39)&&unsigned(locker39)<4096&&unsigned(pose39)<=8&&
        unsigned(age39)<unsigned(pose39?2*frames39(pose39):1)&&unsigned(walk39)<32&&
        unsigned(landing39)<4096&&unsigned(wait39)<=28&&(wait39>0)==(landing39>0)&&knife39>=-1&&knife39<=1;
}
