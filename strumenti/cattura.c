#include <SDL.h>
#include <dlfcn.h>
#include <stdio.h>
void SDL_RenderPresent(SDL_Renderer *r) {
    static unsigned frames,done;
    void (*present)(SDL_Renderer*) = dlsym(RTLD_NEXT, "SDL_RenderPresent");
    if (!done && ++frames > 40 && SDL_GetTicks() > 4600) {
        int w,h;
        if(SDL_GetRendererOutputSize(r,&w,&h)) exit(2);
        SDL_Surface *s=SDL_CreateRGBSurfaceWithFormat(0,w,h,32,SDL_PIXELFORMAT_ARGB8888);
        if(!s || SDL_RenderReadPixels(r,NULL,s->format->format,s->pixels,s->pitch)) exit(3);
        unsigned colors[256],n=0;
        for(int y=0;y<h && n<256;y++) for(int x=0;x<w && n<256;x++){
            unsigned c=((unsigned*)((char*)s->pixels+y*s->pitch))[x]&0xffffff;
            unsigned i=0;
            while(i<n && colors[i]!=c)i++;
            if(i==n) colors[n++]=c;
        }
        printf("Frame %u, %dx%d, colori RGB distinti (conteggio fino a 256) %u\n",frames,w,h,n);
        if(SDL_SaveBMP(s,getenv("SHOT"))) exit(8);
        SDL_FreeSurface(s);
        if(n<16) exit(4);
        SDL_Event e={.type=SDL_QUIT};
        SDL_PushEvent(&e);
        frames=0;
        done=1;
    }
    present(r);
}
