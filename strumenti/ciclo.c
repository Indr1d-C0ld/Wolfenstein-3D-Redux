#include <SDL.h>
#include <dlfcn.h>
#include <stdio.h>
void SDL_RenderPresent(SDL_Renderer *r) {
    static unsigned frames;
    static Uint32 when=4200;
    void (*present)(SDL_Renderer*)=dlsym(RTLD_NEXT,"SDL_RenderPresent");
    if (frames<12 && SDL_GetTicks()>=when) {
        char file[4096];
        snprintf(file,sizeof file,"%s-%02u.bmp",getenv("SHOT"),frames++);
        int w,h;
        if(SDL_GetRendererOutputSize(r,&w,&h)) exit(2);
        SDL_Surface *s=SDL_CreateRGBSurfaceWithFormat(0,w,h,32,SDL_PIXELFORMAT_ARGB8888);
        if(!s || SDL_RenderReadPixels(r,NULL,s->format->format,s->pixels,s->pitch)||SDL_SaveBMP(s,file)) exit(3);
        SDL_FreeSurface(s);
        when=SDL_GetTicks()+83;
        if(frames==12){SDL_Event e={.type=SDL_QUIT};SDL_PushEvent(&e);}
    }
    present(r);
}
