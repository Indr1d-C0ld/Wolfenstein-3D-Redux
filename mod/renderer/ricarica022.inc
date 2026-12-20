    const int kind22=Team22::role(actor);
    if(kind22 && Team22::mode(actor)==Team22::Reload && spr.rotations==8){
        static const char *names[]={"","GARDF0","OFFIF0","SSWVE0","MTNTF0"};
        FTexture *reload=TexMan.FindTexture(names[kind22],FTexture::TEX_Sprite);
        if(reload){
            const int duration=Team22::duration(kind22);
            const int elapsed=duration-Team22::left(actor);
            tex=Raster016::sample(reload,0,elapsed,duration);
            flip=false;
            if(getenv("MEL_TRACE022"))printf("VISIBLE022 %s %d\n",names[kind22],elapsed*6/duration);
        }
    }else{
        // During aim keep the seated magazine. Only a real reload cycles the hand.
        if(kind22 && spr.rotations==0){
            std::string name(tex->Name.GetChars());
            if(name=="GARDF0" || name=="OFFIF0" || name=="SSWVE0" || name=="MTNTF0"){elapsed=5;span=6;}
        }
        tex=Raster016::sample(tex,view,elapsed,span);
    }
