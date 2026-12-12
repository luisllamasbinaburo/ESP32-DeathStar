// SPDX-License-Identifier: Apache-2.0
#include "Station.h"
#include "SpinGesture.h"
#include <vector>
#include <cstdio>
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"Failed at %d: %s\n",__LINE__,#x); return 1; } } while(0)
using namespace orbit;

int main() {
    SpinGesture gesture;
    CHECK(!gesture.update(100,5));
    CHECK(!gesture.update(500,.25f));
    CHECK(gesture.update(500,.25f));
    for (int w : {160,240}) {
        int h=w==160 ? 120 : 135;
        Station s,other;
        CHECK(!s.begin(-1,h));
        CHECK(s.begin(w,h) && other.begin(w,h));
        CHECK(s.phase()==Phase::Idle);
        s.trigger();
        other.trigger();
        CHECK(s.phase()==Phase::Charge);
        s.update(config::ChargeMs-1);
        s.trigger();
        s.update(1);
        other.update(config::ChargeMs);
        CHECK(s.phase()==Phase::Beam);
        std::vector<uint16_t> a(w*h),b(w*h),scaled(w*h*4+2,1234);
        s.composeRows(0,h,a.data());
        other.composeRows(0,h,b.data());
        CHECK(a==b);
        for (int y=0;y<h;y+=8)
            s.composeRows(y,h-y<8?h-y:8,scaled.data()+1+y*w*4,2,true);
        CHECK(scaled.front()==1234 && scaled.back()==1234);
        for (int j=0;j<h*2;j++) for (int i=0;i<w*2;i++) {
            auto c=a[j/2*w+i/2];
            CHECK(scaled[1+j*w*2+i]==uint16_t((c<<8)|(c>>8)));
        }
        for (int k=1;k<=3;k++) {
            s.nextTheme();
            s.composeRows(0,h,b.data());
            CHECK((a==b)==(k==3));
        }
        s.update(config::BeamMs);
        CHECK(s.phase()==Phase::Fade);
        s.update(UINT32_MAX);
        CHECK(s.phase()==Phase::Idle);
    }
}
