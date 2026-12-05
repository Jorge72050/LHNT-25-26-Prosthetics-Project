#pragma once
#include <stdint.h>
#include <stddef.h>

// Locate Button 1 in a mouse application collection. Offsets are per input
// report ID; Output and Feature items have independent layouts.
struct Button { unsigned id, bit; };
inline bool locateButton(const uint8_t* p, size_t n, Button& out) {
    unsigned offsets[256]={}, page=0, id=0, size=0, count=0, depth=0, mouse=0;
    unsigned usages[32]={}, used=0, lo=0, hi=0;
    bool found=false;
    for(size_t i=0;i<n;) {
        unsigned h=p[i++], len=h&3; if(len==3) len=4;
        if(h==0xfe || len>n-i) return false;
        uint32_t v=0; for(unsigned j=0;j<len;j++) v|=uint32_t(p[i++])<<(8*j);
        unsigned usage=len==4?v:(page<<16)|v;
        switch(h&0xfc) {
        case 0x04: page=v; break;
        case 0x74: size=v; break;
        case 0x84: if(!v || v>255) return false; id=v; break;
        case 0x94: count=v; break;
        case 0xa4: case 0xb4: case 0xa8: return false; // unsupported push/pop/delimiter
        case 0x08: if(used>=32) return false; usages[used++]=usage; break;
        case 0x18: lo=usage; break;
        case 0x28: hi=usage; break;
        case 0xa0: ++depth; if(v==1 && used && usages[0]==0x10002) mouse=depth; break;
        case 0xc0: if(!depth) return false; if(mouse==depth) mouse=0; --depth; break;
        case 0x80:
            if(size>64 || count>4096 || offsets[id]>65535) return false;
            if(mouse && (v&3)==2 && size==1) {
                for(unsigned k=0;k<count;k++) {
                    unsigned u=k<used?usages[k]:(!used && lo && hi>=lo && k<=hi-lo?lo+k:0);
                    if(u==0x90001 && !found) {out={id, offsets[id]+k}; found=true;}
                }
            }
            offsets[id]+=size*count; break;
        }
        if((h&12)==0) {used=0; lo=hi=0;}
    }
    return found && !depth;
}
