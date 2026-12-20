// Test-only SDL mixer observation. Do not change the game volume or samples.
#include <SDL_mixer.h>
#include <dlfcn.h>
#include <stdio.h>
int Mix_PlayChannel(int channel,Mix_Chunk *chunk,int loops){
    int (*play)(int,Mix_Chunk*,int)=dlsym(RTLD_NEXT,"Mix_PlayChannel");
    int rc=play(channel,chunk,loops);
    int hz,n;Uint16 format;
    if(Mix_QuerySpec(&hz,&format,&n)&&chunk&&hz>0&&n>0){
        int ms=(int)(1000.0*chunk->alen/(hz*n*(SDL_AUDIO_BITSIZE(format)/8)));
        printf("MIX31 channel=%d ms=%d bytes=%u\n",rc,ms,chunk->alen);
    }
    return rc;
}
