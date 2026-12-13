// SPDX-License-Identifier: Apache-2.0
// Bitmap alphabet adapted from Luis Llamas' ESP32-EnterpriseD.
#include "Game.h"
#include <algorithm>
#include <math.h>
#include <new>
#include <cstdio>
#include <cstring>

namespace arcade {
constexpr uint16_t rgb(int r,int g,int b) {
    return uint16_t((r>>3)<<11 | (g>>2)<<5 | (b>>3));
}
constexpr uint16_t white=0xffff,cyan=rgb(68,238,255),pink=rgb(255,66,136),
                   gold=rgb(255,201,60),green=rgb(91,250,151),night=rgb(6,9,24);
int Game::randomInt(int limit) {
    seed^=seed<<13; seed^=seed>>17; seed^=seed<<5;
    return int(seed%unsigned(limit));
}
bool Game::begin(int w,int h) {
    if (w<160 || w>480 || h<90 || h>270) return false;
    pixels.reset(new(std::nothrow) uint16_t[240*135]);
    if (!pixels) return false;
    w_=w; h_=h; A=B=false; tx=ty=0;
    restart(true);
    render();
    return true;
}
void Game::restart(bool automatic) {
    bot=automatic; pause=over=won=tapA=tapB=false;
    carry=0; seed=589; score=tick=wait=0;
    reset();
}
void Game::finish(bool victory) {
    over=true; won=victory; wait=0;
}
void Game::update(uint32_t dt,bool a,bool b,float x,float y) {
    const bool chord=a && b && !(A && B);
    const bool downA=a && !A,downB=b && !B;
    A=a; B=b;
    tx=std::max(-1.f,std::min(1.f,x));
    ty=std::max(-1.f,std::min(1.f,y));
    if (bot && (downA || downB)) restart(false);
    else if (over && (downA || downB)) restart(downB);
    else if (chord && !over) {
        pause=!pause;
        tapA=tapB=false;
    } else if (!pause) {
        tapA|=downA; tapB|=downB;
    }
    if (!pause) {
        carry+=std::min(dt,uint32_t(200));
        while (carry>=20) {
            carry-=20;
            if (over) {
                if (bot && ++wait>=45) restart(true);
            } else {
                ++tick;
                step();
            }
            tapA=tapB=false;
        }
    }
    render();
}
void Game::dot(int x,int y,uint16_t c) {
    if (unsigned(x)<240 && unsigned(y)<135) pixels[y*240+x]=c;
}
void Game::box(int x,int y,int w,int h,uint16_t c) {
    int l=std::max(x,0),r=std::min(240,x+w);
    if (r<=l) return;
    for (int j=std::max(y,0);j<std::min(y+h,135);j++)
        std::fill(pixels.get()+j*240+l,pixels.get()+j*240+r,c);
}
void Game::line(int x,int y,int u,int v,uint16_t c) {
    int n=std::max(1,std::max(abs(u-x),abs(v-y)));
    for (int i=0;i<=n;i++) dot(x+(u-x)*i/n,y+(v-y)*i/n,c);
}
void Game::disc(int x,int y,int r,uint16_t c,bool fill) {
    for (int j=-r;j<=r;j++) for (int i=-r;i<=r;i++) {
        int d=i*i+j*j;
        if (d<=r*r && (fill || d>=(r-1)*(r-1))) dot(x+i,y+j,c);
    }
}
void Game::text(int x,int y,const char* s,uint16_t c,int size) {
    static const char keys[]="0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ-";
    static const uint16_t glyphs[]={
        075557,026227,071747,071717,055711,074717,074757,071111,075757,075717,
        027575,065656,074447,065556,074647,074644,074557,055755,072227,011157,
        055655,044447,057755,057775,075557,075744,075573,075765,074717,072222,
        055557,055552,055775,055255,055222,071247,000700
    };
    for (;*s;s++,x+=4*size) {
        const char* p=strchr(keys,*s);
        if (!p) continue;
        for (int j=0;j<5;j++) for (int i=0;i<3;i++)
            if (glyphs[p-keys] & (1<<(14-3*j-i))) box(x+i*size,y+j*size,size,size,c);
    }
}
void Game::number(int x,int y,int v,uint16_t c,int size) {
    char buf[16];
    std::snprintf(buf,sizeof(buf),"%d",v);
    text(x,y,buf,c,size);
}
void Game::stars(int scroll) {
    for (int i=1;i<=95;i++) {
        int x=(i*173+i*i*41+scroll*(1+i%3))%240;
        dot(x,13+(i*61+i*i*9)%121,i%4?rgb(39,46,87):rgb(119,139,189));
    }
}
void Game::render() {
    box(0,0,240,135,night);
    draw();
    box(0,0,240,11,rgb(9,14,31));
    box(0,10,240,1,rgb(46,62,90));
    text(5,2,"FLAPPY BIRDS",gold);
    text(98,2,bot?"DEMO  A PLAY":"PLAYER",bot?gold:white);
    text(180,2,"SCORE",white);
    number(206,2,score,gold);
    if (pause || over) {
        box(56,51,128,42,gold);
        box(57,52,126,40,night);
        const char* title=pause?"PAUSED":won?"YOU WIN":"GAME OVER";
        text(121-int(strlen(title))*4,60,title,white,2);
        const char* hint=pause?"A AND B TO RESUME":bot?"A TO PLAY":"A RETRY   B DEMO";
        text(120-int(strlen(hint))*2,78,hint,gold);
    }
}
void Game::composeRows(int y,int count,uint16_t* out,bool swap) const {
    if (!out || y<0 || y>=h_ || count<1 || count>h_-y) return;
    for (int j=y;j<y+count;j++) {
        const auto* row=pixels.get()+(j*135/h_)*240;
        for (int i=0;i<w_;i++) {
            uint16_t c=row[i*240/w_];
            *out++=swap?uint16_t((c<<8)|(c>>8)):c;
        }
    }
}

void Game::reset() {
    altitude=72; velocity=0; flap=scroll=0;
    for (int i=0;i<3;i++) gates[i]={138+i*99,70+(i==1?-16:i==2?18:0),false};
}
void Game::step() {
    int target=70,nearest=999;
    for (auto g:gates) if (g.x>=39 && g.x<nearest) { nearest=g.x; target=g.y; }
    if (flap) --flap;
    if (bot?(velocity>0 && altitude+velocity*3>target+5):(tapA || tapB)) {
        velocity=-2.55f; flap=7;
    }
    velocity=std::min(4.5f,velocity+.19f);
    altitude+=velocity;
    if (altitude<17 || altitude>124) { finish(); return; }
    int move=1+(tick%3==0)+(score>=10 && tick%4==1);
    scroll+=move;
    for (auto& g:gates) {
        g.x-=move;
        if (abs(g.x-53)<15 && fabsf(altitude-g.y)>22) { finish(); return; }
        if (!g.passed && g.x<38) {
            g.passed=true;
            if (++score==25) { finish(true); return; }
        }
        if (g.x<-12) { g.x+=297; g.y=48+randomInt(49); g.passed=false; }
    }
}
void Game::draw() {
    for (int j=11;j<135;j++) box(0,j,240,1,rgb(61+j,118+j/2,209-j/5));
    disc(186,40,18,rgb(255,222,148));
    for (int i=0;i<5;i++) {
        int x=(i*67+310-scroll/6%310)%310-31,y=28+(i*19)%49;
        uint16_t cloud=rgb(255,232,211);
        box(x-13,y,31,3,cloud); disc(x,y-2,5,cloud); disc(x+7,y,3,cloud);
    }
    for (int x=0;x<240;x++) {
        int a=abs((x+scroll/5)%94-47);
        int b=abs((x+scroll/3)%80-40);
        box(x,69+a,1,80,rgb(104,105,167));
        if (a<9) box(x,69+a,1,10-a,rgb(241,218,216));
        box(x,94+b/2,1,71,rgb(48,88,133));
        box(x,110+b/3,1,45,rgb(28,66,100));
    }
    for (auto g:gates) for (int sign:{-1,1}) {
        int y=g.y+sign*27;
        for (int k=0;k<105;k++) {
            int w=7+(k/13)%3;
            box(g.x-w,y+k*sign,2*w,1,rgb(63,38,72));
            box(g.x-w+1,y+k*sign,4,1,rgb(152,72,97));
            box(g.x+1,y+k*sign,3,1,rgb(102,51,87));
            if (k%17==0) box(g.x-w,y+k*sign,2*w,1,rgb(42,34,67));
        }
        box(g.x-10,y+(sign<0?-4:0),20,5,rgb(12,74,73));
        box(g.x-10,y+(sign<0?-1:0),20,2,rgb(75,222,136));
        for (int k=0;k<5;k++) box(g.x-9+4*k,y+1,2,2+(k*7)%6,rgb(33,151,108));
    }
    box(0,130,240,5,rgb(19,54,67));
    for (int x=0;x<240;x++) box(x,129-(x+scroll)%3,1,3,green);
    int y=int(altitude);
    // Turquoise hummingbird with a swept tail and a coral gorget.
    for (int i=0;i<10;i++) box(48-i,y+i/2,2,3,rgb(16,54,87));
    disc(52,y,6,night); disc(52,y,5,cyan);
    disc(57,y-3,5,night); disc(57,y-3,4,green);
    box(59,y-4,9,1,night); box(56,y-6,2,2,night);
    box(54,y,5,3,pink); box(52,y+3,4,2,white);
    int tip=flap>3?-12:((tick/4)%2?-9:5);
    for (int i=0;i<11;i++) box(51-i,y+tip*i/10-2,2,5-i/3,rgb(11,83,121));
    line(51,y-2,41,y+tip-2,cyan);
}
}
