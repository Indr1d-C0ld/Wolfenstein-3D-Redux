// Two absorbent work mats touch the center trench, one below each control.
int wet=0,fan=0,smoke=0,spread=0,foam=0,spent=0,arc=0;
int mat(int i)const{return pos[i+1]+(pos[3]-pos[0])/3;}
bool soaked(int p)const{return wet&&(p==pos[3]||p==spill(0)||p==spill(1)||p==mat(0)||p==mat(1));}
bool hot()const{return (burn>0&&burn<92)||spread>0;}
const char *surface()const{
    if(foam)return "FOAM34";
    if(arc)return "ARC34";
    if(wet)return "WET34";
    if(spread)return "BLAZE34";
    return burn>=92?"ASH33":"MAT34";
}
