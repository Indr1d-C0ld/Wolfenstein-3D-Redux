#pragma once
#include <stdint.h>
namespace Forge {
    const int density=16, size=64*density;
    extern bool active;
    extern uint8_t lux[size*size];
    // Fixed-point coordinates. Centre the grid on texels and clamp to the
    // current cell so interpolation never leaks light across solid geometry.
    inline int sample(int x,int y) {
        if (unsigned(x)>=64u*65536 || unsigned(y)>=64u*65536) return 0;
        int u=(x>>8)-8, v=(y>>8)-8;
        int a=x>>16, b=y>>16;
        int i=clamp<int>(u>>4,a*16,a*16+15);
        int j=clamp<int>(v>>4,b*16,b*16+15);
        int right=(i%16==15 || u<i*16)?0:1;
        int down=(j%16==15 || v<j*16)?0:size;
        const uint8_t *p=lux+j*size+i;
        int fx=u&15, fy=v&15;
        return ((p[0]*(16-fx)+p[right]*fx)*(16-fy)
              +(p[down]*(16-fx)+p[down+right]*fx)*fy+128)>>8;
    }
}
