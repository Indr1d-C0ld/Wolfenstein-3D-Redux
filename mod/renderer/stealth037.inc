// Static room cells come from ROOM037n. A sweep belongs to a guard's original post.
unsigned char rooms37[4096]={};
struct Sweep37 {int goal=0,until=0,phase=0;};
std::map<int,Sweep37> sweep37;
int low37=0,coins37=3,stride37=0,lastX37=0,lastY37=0;
int radius37=0,ttl37=0,expose37=0,move37=0,flash37=0,delay37=0;
bool held37=false,run37=false;
void save37(std::ostringstream &o)const{
    o<<' '<<coins37<<' '<<low37<<' '<<stride37<<' '<<delay37<<' '<<flash37<<' '<<sweep37.size();
    for(auto &r:sweep37)o<<' '<<r.first<<' '<<r.second.goal<<' '<<r.second.until<<' '<<r.second.phase;
}
bool load37(std::istringstream &in){
    int n;
    if(!(in>>coins37>>low37>>stride37>>delay37>>flash37>>n)||unsigned(coins37)>3||unsigned(low37)>10||
        unsigned(stride37)>150000||unsigned(delay37)>40||unsigned(flash37)>35||unsigned(n)>4096)return false;
    sweep37.clear();
    for(int i=0;i<n;++i){
        int home;Sweep37 s;
        if(!(in>>home>>s.goal>>s.until>>s.phase)||unsigned(home)>=4096||unsigned(s.goal)>=4096||
           s.until<0||unsigned(s.phase)>1)return false;
        sweep37[home]=s;
    }
    return true;
}
