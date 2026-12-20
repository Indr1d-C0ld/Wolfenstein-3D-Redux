#include <SDL.h>
#include <dlfcn.h>
#include <stdio.h>
void SDL_RenderPresent(SDL_Renderer *r) {
    static unsigned frames;
    static Uint32 when=4000;
    void (*present)(SDL_Renderer*)=dlsym(RTLD_NEXT,"SDL_RenderPresent");
    if (frames<29 && SDL_GetTicks()>=when) {
        char file[4096];
        snprintf(file,sizeof file,"%s-%02u.bmp",getenv("SHOT"),frames++);
        int w,h;
        if(SDL_GetRendererOutputSize(r,&w,&h)) exit(2);
        SDL_Surface *s=SDL_CreateRGBSurfaceWithFormat(0,w,h,32,SDL_PIXELFORMAT_ARGB8888);
        if(!s || SDL_RenderReadPixels(r,NULL,s->format->format,s->pixels,s->pitch)||SDL_SaveBMP(s,file)) exit(3);
        SDL_FreeSurface(s);
        SDL_Event k={0};
        k.type=SDL_KEYDOWN;k.key.keysym.scancode=SDL_SCANCODE_UP;k.key.keysym.sym=SDLK_UP;k.key.state=SDL_PRESSED;
        if(frames==1)SDL_PushEvent(&k);
        k.type=((frames+4)%6) ? SDL_KEYUP : SDL_KEYDOWN;
        k.key.keysym.scancode=SDL_SCANCODE_SPACE;k.key.keysym.sym=SDLK_SPACE;k.key.state=((frames+4)%6)?SDL_RELEASED:SDL_PRESSED;SDL_PushEvent(&k);
        when=SDL_GetTicks()+360;
        if(frames==29){SDL_Event e={.type=SDL_QUIT};SDL_PushEvent(&e);}
    }
    present(r);
}
