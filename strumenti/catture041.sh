#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
inc=$PWD/.re/sysroot/usr/include
cat >.re/041/panel.c <<'C'
#include <SDL.h>
#include <dlfcn.h>
#include <stdio.h>
static void press(SDL_Scancode code){
 SDL_Event e={.type=SDL_KEYDOWN};
 e.key.keysym.scancode=code;e.key.keysym.sym=SDL_GetKeyFromScancode(code);
 SDL_PushEvent(&e);
}
void SDL_RenderPresent(SDL_Renderer *r) {
    static unsigned frames;
    static Uint32 when=8500;
    void (*present)(SDL_Renderer*)=dlsym(RTLD_NEXT,"SDL_RenderPresent");
    if (SDL_GetTicks()>=when) {
        char file[4096];
        snprintf(file,sizeof file,"%s-%02u.bmp",getenv("SHOT"),frames++);
        int w,h;
        if(SDL_GetRendererOutputSize(r,&w,&h)) exit(2);
        SDL_Surface *s=SDL_CreateRGBSurfaceWithFormat(0,w,h,32,SDL_PIXELFORMAT_ARGB8888);
        if(!s || SDL_RenderReadPixels(r,NULL,s->format->format,s->pixels,s->pitch)||SDL_SaveBMP(s,file)) exit(3);
        SDL_FreeSurface(s);
        when=SDL_GetTicks()+450;
        if(frames==4)press(SDL_SCANCODE_2);
        if(frames==7)press(SDL_SCANCODE_G);
        if(frames==9)press(SDL_SCANCODE_D);
        if(frames==11)press(SDL_SCANCODE_ESCAPE);
        if(frames==13){SDL_Event e={.type=SDL_QUIT};SDL_PushEvent(&e);}
    }
    present(r);
}
C
cc -shared -fPIC -I"$inc" -I"$inc/SDL2" -I"$inc/x86_64-linux-gnu" .re/041/panel.c -ldl -o .re/041/panel.so
lang=${1:-it}
export SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy SDL_RENDER_DRIVER=software MEL_TRACE041=1 MEL_TRACE035=1 MEL_TRACE036=1 MEL_TRACE040=1 MEL_TRACE031=1 MEL_TRACE029=1 MEL_TRACE027=1 ECWOLF_PROFILO=qa041menu-$lang SHOT=$PWD/.re/041/$lang
LD_PRELOAD=$PWD/.re/041/panel.so timeout -k 2 50 stdbuf -oL strumenti/contatto041.sh "$lang" 42 azione avanzata avanzata wasd --res 960 600 >.re/041/menu-$lang.log 2>&1
grep 'RUN27 equip' .re/041/menu-$lang.log
