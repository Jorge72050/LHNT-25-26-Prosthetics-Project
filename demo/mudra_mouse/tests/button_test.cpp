#include "../src/button.hpp"
#include <cassert>
int main(){
    // Composite layout: report 3, mouse with 8 padding bits before Button 1.
    uint8_t map[]={5,1,9,2,0xa1,1,0x85,3,0x75,8,0x95,1,0x81,1,
                   5,9,0x19,1,0x29,3,0x75,1,0x95,3,0x81,2,0xc0};
    Button b{};
    assert(locateButton(map,sizeof map,b) && b.id==3 && b.bit==8);
    assert(!locateButton(map,sizeof map-1,b));
    map[3]=6; // keyboard application must not qualify
    assert(!locateButton(map,sizeof map,b));
}
