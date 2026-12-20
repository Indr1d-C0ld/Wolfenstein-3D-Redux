// Live patrols are indexed by their assigned post, as in sweep37.
// Dead actors carry their own persisted state in the native archived hidden field.
enum Body38 { Quiet38=1, Tow38=2, Stored38=4, Seen38=8, Mark38=0x3800 };
struct Doubt38 {int score=0,last=0;};
std::map<int,Doubt38> doubt38;
int peak38=0,prompt38=0,message38=0,notice38=0;
bool dragging38=false,z38=false,x38=false,l38=false;
void save38(std::ostringstream &o)const{
    o<<' '<<dragging38<<' '<<doubt38.size();
    for(auto &e:doubt38)o<<' '<<e.first<<' '<<e.second.score<<' '<<e.second.last;
}
bool load38(std::istringstream &in){
    int n;
    if(!(in>>dragging38>>n)||unsigned(n)>4096)return false;
    doubt38.clear();
    for(int i=0;i<n;++i){
        int home;Doubt38 d;
        if(!(in>>home>>d.score>>d.last)||unsigned(home)>=4096||unsigned(d.score)>100||unsigned(d.last)>=4096)return false;
        doubt38[home]=d;
    }
    return true;
}
