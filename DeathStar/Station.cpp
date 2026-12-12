// SPDX-License-Identifier: Apache-2.0
#include "Station.h"
#include <math.h>
#include <new>
#include <string.h>

namespace orbit {
constexpr uint32_t beamEnd = config::ChargeMs + config::BeamMs;
constexpr uint32_t endMs = beamEnd + config::FadeMs;
static_assert(config::ChargeMs && config::BeamMs && config::FadeMs, "Positive durations required");
static_assert(config::Radius > 0.1f && config::Radius < .48f, "Check sphere radius");

static int clamp8(int n) { return n<0 ? 0 : n>255 ? 255 : n; }
static uint16_t rgb(int r,int g,int b) {
    return uint16_t((clamp8(r)>>3)<<11 | (clamp8(g)>>2)<<5 | (clamp8(b)>>3));
}
static uint32_t mix(uint32_t n) {
    n ^= n >> 16;
    n *= 0x7feb352du;
    n ^= n >> 15;
    n *= 0x846ca68bu;
    return n ^ (n >> 16);
}

bool Station::begin(int w,int h,uint32_t seed) {
    if (h<64 || w<h || w>480) return false;
    w_=w; h_=h; r_=int(h*config::Radius); side_=2*r_+1;
    hull_.reset(new(std::nothrow) uint16_t[side_*side_]);
    light_.reset(new(std::nothrow) uint8_t[w*h]);
    if (!hull_ || !light_) return false;
    for (auto& s : stars_) {
        s.x=int(mix(++seed)%w);
        s.y=int(mix(++seed)%h);
        s.brightness=40+int(mix(++seed)%160);
    }
    theme_=0; clock_=0; elapsed_=endMs;
    bake();
    update(0);
    return true;
}

// Bake the visible hemisphere once. Longitude compresses panels at the limb.
void Station::bake() {
    for (int j=-r_;j<=r_;++j) for (int i=-r_;i<=r_;++i) {
        uint16_t& pixel=hull_[(j+r_)*side_+i+r_];
        pixel=0;
        if (i*i+j*j>r_*r_) continue;
        float x=float(i)/r_, y=float(j)/r_;
        float z=sqrtf(fmaxf(0,1-x*x-y*y));
        float sun=fmaxf(0,.69f*x-.53f*y+.47f*z);
        int u=int((atan2f(x,z)+2)*r_);
        int v=int((asinf(y)+2)*r_);
        int band=v/4;
        int tile=(u+int(mix(band)%13))/10;
        uint32_t panel=mix(tile+band*997), grain=mix(u+v*1531);
        int metal=120+int(panel%65)+int(grain%35);
        if ((panel&15)<3 || v%11==0) metal/=2;
        if ((grain&31)==0) metal+=42;
        int l=int(12+sun*metal+35*powf(1-z,4));
        bool window=(grain%23==0 && v%3==0);
        // Slight elevation of the camera reveals the curve of the trench.
        float belt=fabsf(y+.11f*z)*r_;
        if (belt<2.6f) {
            l=belt<1.6f ? 5 : int(28+sun*185);
            window=belt<.7f && (grain%4==0);
        }
        // Foreshortened dish, recessed rings and a central hub.
        float a=(x-.42f)/.256f, b=(y+.40f)/.276f;
        float d=sqrtf(a*a+b*b-.32f*a*b);
        if (d<1.14f) {
            window=false;
            l=int(94-55*a+46*b+grain%17);
            if (d>1.05f) l=204;
            else if (d>.94f || fabsf(d-.68f)<.042f || d<.24f) l/=3;
            if (d<.10f) l=210;
        }
        pixel=window ? rgb(178,213,250) : rgb(l*85/100,l*94/100,l+12);
    }
}

Phase Station::phase() const {
    if (elapsed_<config::ChargeMs) return Phase::Charge;
    if (elapsed_<beamEnd) return Phase::Beam;
    return elapsed_<endMs ? Phase::Fade : Phase::Idle;
}
float Station::progress() const {
    switch (phase()) {
        case Phase::Charge: return float(elapsed_)/config::ChargeMs;
        case Phase::Beam: return float(elapsed_-config::ChargeMs)/config::BeamMs;
        case Phase::Fade: return float(elapsed_-beamEnd)/config::FadeMs;
        default: return 0;
    }
}
void Station::trigger() {
    if (phase()==Phase::Idle) elapsed_=0;
}

void Station::glow(int x,int y,int radius,int power) {
    int rr=radius*radius;
    for (int j=-radius;j<=radius;j++) for (int i=-radius;i<=radius;i++) {
        int f=rr-i*i-j*j;
        if (f<=0 || x+i<0 || x+i>=w_ || y+j<0 || y+j>=h_) continue;
        auto& p=light_[(y+j)*w_+x+i];
        p=uint8_t(clamp8(p+power*f/rr*f/rr));
    }
}
void Station::line(int x,int y,int u,int v,int power) {
    int n=int(fmaxf(fabsf(float(u-x)),fabsf(float(v-y))));
    if (!n) return;
    for (int i=0;i<=n;++i) {
        int px=x+(u-x)*i/n, py=y+(v-y)*i/n;
        glow(px,py,4,power/10);
        glow(px,py,1,power);
    }
}

void Station::update(uint32_t dt) {
    clock_=(clock_+dt%8000)%8000;
    elapsed_+=dt>endMs-elapsed_ ? endMs-elapsed_ : dt;
    memset(light_.get(),0,w_*h_);
    float angle=clock_*.00078539816f;
    cx_=int(.35f*w_+3*sinf(angle));
    cy_=h_/2+int(2*cosf(angle));
    if (phase()==Phase::Idle) return;
    float t=progress();
    float gain=phase()==Phase::Fade ? (1-t)*(1-t) : 1;
    float charge=phase()==Phase::Charge ? t : 1;
    int x=cx_+int(.42f*r_), y=cy_-int(.40f*r_);
    int fx=x+int(.69f*r_), fy=y-int(.24f*r_);
    glow(x,y,r_/2,int(95*gain*charge));
    for (int k=0;k<8;++k) {
        float a=k*.78539816f;
        int u=x+int(.22f*r_*cosf(a)), v=y+int(.23f*r_*sinf(a));
        float f=fminf(1,fmaxf(0,charge*3-k*.22f));
        if (f>0) line(u,v,u+int(f*(fx-u)),v+int(f*(fy-v)),int(165*gain*f));
    }
    if (phase()==Phase::Beam) {
        int end=fx+int((w_-fx)*fminf(1,t*9));
        int ey=fy-(end-fx)/5;
        for (int k=-2;k<=2;++k) line(fx,fy+k,end,ey+k,k==0 ? 255 : 70);
        glow(fx,fy,r_,int(128*(1-t)));
    }
    float pulse=gain*charge*charge;
    glow(fx,fy,r_/3,int(160*pulse));
    glow(fx,fy,6,int(400*pulse));
}

void Station::composeRows(int y,int count,uint16_t* out,int scale,bool swap) const {
    if (!out || y<0 || y>=h_ || count<1 || count>h_-y || (scale!=1 && scale!=2)) return;
    const int stride=w_*scale;
    for (int j=y;j<y+count;++j) {
        memset(out,0,stride*sizeof(*out));
        for (const auto& s:stars_) if (s.y==j) {
            int x=(s.x+w_-int(clock_)*w_/8000)%w_;
            int l=s.brightness;
            out[x*scale]=rgb(l*3/4,l,l+36);
        }
        for (int i=0;i<w_;++i) {
            uint16_t c=out[i*scale];
            int x=i-cx_+r_, row=j-cy_+r_;
            if (x>=0 && x<side_ && row>=0 && row<side_) {
                uint16_t p=hull_[row*side_+x];
                if (p) c=p;
            }
            int l=light_[j*w_+i];
            if (l) {
                int hot=clamp8((l-190)*4);
                int low=l/6+hot, mid=l/2+hot, high=l*2;
                c=rgb((c>>11)*8+(theme_==0?low:theme_==1?low:high),
                      ((c>>5)&63)*4+(theme_==0?high:theme_==1?l+hot:low),
                      (c&31)*8+(theme_==0?mid:theme_==1?high:low));
            }
            if (swap) c=uint16_t((c<<8)|(c>>8));
            out[i*scale]=c;
            if (scale==2) out[i*scale+1]=c;
        }
        if (scale==2) memcpy(out+stride,out,stride*sizeof(*out));
        out+=stride*scale;
    }
}
}
