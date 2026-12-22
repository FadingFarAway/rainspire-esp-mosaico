#include "stage.h"
#include "paint.h"
#include <cmath>
#ifdef ESP_PLATFORM
#include "esp_heap_caps.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#endif

namespace spire::draw {
namespace {
constexpr float tau=6.283185307f;
constexpr Color honey=hex(0xff992d), dusk=hex(0x182047),slate=hex(0x313d6b);
constexpr Color copperRed=hex(0x8d4133);
struct View {
    uint32_t t;
    int dx,dy,ground;
    bool lightning,west,gentle;
    float phase(int period) const { return (t%period)*(tau/period); }
    int yaw(int z) const { return dx*z/32; }
    bool title() const {return ground==418;}
    bool map() const {return ground==0;}
    int horizon() const {return map()?278-dy/2:ground-74;}
};
uint32_t hash(uint32_t x) {
    x=(x^(x>>16))*0x7feb352du;
    x=(x^(x>>15))*0x846ca68bu;
    return x^(x>>16);
}
void gradient(int y,int h,Color a,Color b) {
    for(int j=std::max(0,y);j<std::min(y+h,480);j++)
#ifdef ESP_PLATFORM
        solidSpan(screen+j*480,480,blend(a,b,(j-y)*32/h));
#else
        std::fill_n(screen+j*480,480,blend(a,b,(j-y)*32/h));
#endif
}
void oval(int x,int y,int rx,int ry,Color c,int alpha=32){
    for(int j=-ry;j<=ry;++j){
        int w=int(sqrtf(float(ry*ry-j*j))*rx/ry+.5f);
        fill(x-w,y+j,2*w+1,1,c,alpha);
    }
}
// Multiple drifting banks. Each lit rim follows the outline of the cloud.
void stratus(const View& v,int height,int lane,Color base,Color hot){
    for(int k=0;k<8;k++){
        unsigned z=hash(91*lane+17*k);
        int x=int((k*108+(z&63)+v.t/(178-lane*27))%864)-192-v.yaw(3+lane*4);
        int y=height+int((z>>9)%66)-33;
        if(x<-122||x>602)continue;
        for(int j=0;j<6;++j){
            unsigned q=hash(z+j);
            int rx=14+int((q>>3)%41),ry=3+int((q>>11)%14),cx=x+j*19-50;
            int cy=y-((j<3?j:5-j)*4)+int(q%6);
            oval(cx,cy,rx+2,ry+2,hot,13);
            oval(cx,cy-2,rx,ry+2,base,26);
            fill(cx-4-rx,cy+ry,rx*2,1,hot,14);
        }
        fill(x-78,y+9,114,2,base,16);
        fill(x-41,y+14,103,1,hot,10);
    }
}
void dome(int x,int y,int r,int h,Color base,Color rim){
    for(int j=0;j<h;j++){
        int w=1+(r-1)*j*(j+h)/(2*h*h);
        fill(x-w,y-h+j,2*w+1,1,blend(base,black,8));
        fill(x-w,y-h+j,w+w/3,1,base);
        if(j%7==5)fill(x-w,y-h+j,2*w,1,black,11);
        dot(x-w,y-h+j,rim);
        dot(x+w,y-h+j,dusk);
        if(j%7<4)dot(x,y-h+j,rim,14);
    }
    fill(x-1,y-h-8,2,9,black);
    diamond(x,y-h-8,2,gold);
    fill(x-r-1,y,2*r+3,3,dusk);
    fill(x-r-1,y,2*r+3,1,rim);
}
void lancet(int x,int y,int r,int h,Color lit,Color shadow){
    for(int u=-r;u<=r;u++){
        int k=abs(u);
        fill(x+u,y+k,1,h-k,shadow);
        if(k+1<r)fill(x+u,y+2+k,1,h-4-k,lit);
    }
    if(r>3){
        fill(x,y+2,1,h-2,shadow);
        fill(x-r,y+h/2,r*2,1,shadow);
    }
    fill(x-r-1,y+h,r*2+3,1,hex(0x7994b3));
}
void bellTower(const View& v,int x,int bottom,int size,int h){
    int y=bottom-h;
    int r=size;
    fill(x-r,y,2*r+1,h,dusk);
    fill(x-r+1,y,r+3,h,slate);
    fill(x-r,y,2,h,hex(0x607fa3));
    fill(x+r-4,y,3,h,slate);
    for(int j=0;j<h-11;j+=17){
        fill(x-r,y+j,r*2+1,2,dusk);
        if(r>7){
            lancet(x-r/2,y+j+2,3,12,gold,dusk);
            lancet(x+r/2,y+j+2,3,12,honey,dusk);
        }else fill(x-1,y+j+5,2,5,gold);
    }
    dome(x,y,r+3,h/2+10,hex(0x225578),aqua);
    diamond(x,bottom-h-h/2-18,1,snow);
    (void)v;
}
void clocktower(const View& v,int x,int y,int water){
    const int r=25;
    for(int d:{-1,1}){
        bellTower(v,x+d*39,water,10,std::max(23,water-y-8+5*d));
        int a=x+27*d;
        fill(a-5,y-57,11,water-y+56,dusk);
        fill(a-3,y-54,4,water-y+51,hex(0x426284));
        dome(a,y-54,8,24,slate,gold);
        diamond(a,y-53,3,gold);
    }
    fill(x-r-4,y-57,2*r+9,water-y+57,black);
    fill(x-r-1,y-56,2*r+3,water-y+56,slate);
    for(int j=-2;j<=2;++j) {
        int xx=x+j*10;
        lancet(xx,y-53,5,21,j%2?gold:honey,dusk);
        for(int k=y+37;k<water-18;k+=32)lancet(xx,k,4,26,j%2?honey:gold,dusk);
    }
    for(int d:{-1,1}){
        int a=x+d*(r+3);
        fill(a-3,y-51,6,water-y+51,hex(0x2a486c));
        fill(a-3,y-51,1,water-y+51,hex(0x9ddcf5));
        for(int k=y-51;k<water;k+=17)fill(a-3,k,6,1,copper);
        fill(x-35,y+d*30,71,4,dusk);
        fill(x-35,y+d*30,71,1,gold);
    }
    dome(x,y-58,29,59,hex(0x285783),aqua);
    for(int k=-1;k<=1;k++){
        fill(x-9+k,y-103+k,19,1,k==0?gold:dusk);
        fill(x-4+k,y-116+k,10,1,k==0?gold:dusk);
    }
    star(x,y-126,7,gold);
    // Tiny pennant with two separate tails caught in the crosswind.
    for(int i=1;i<=30;++i) {
        int offset=int(sinf(v.phase(1650)+i*.22f)*i/8);
        int ht=i<22?9:std::max(1,9-(i-21)*2);
        fill(x+i,y-124+offset,1,ht,hex(0xcd3b46));
        dot(x+i,y-124+offset,gold);
        if(i>18)dot(x+i,y-115+offset,red);
    }
    oval(x,y,29,29,black);
    ring(x,y,28,28,copper);
    ring(x,y,27,27,gold);
    oval(x,y,23,23,honey);
    oval(x,y,18,18,gold);
    ring(x,y,16,16,copperRed);
    for(int n=0;n<12;n++){
        float a=n*tau/12;
        int u=int(sinf(a)*21),w=int(cosf(a)*21);
        diamond(x+u,y+w,n%3?1:2,dusk);
        if(n%3==0)diamond(x+u*4/3,y+w*4/3,2,gold);
    }
    const float ang=v.phase(60000);
    for(int i=-1;i<=1;i++){
        stroke(x,y+i,x-11,y-9+i,ink);
        stroke(x+i,y,x+i+int(17*sinf(ang)),y-int(17*cosf(ang)),ink);
    }
    diamond(x,y,3,copperRed);
    dot(x,y,snow);
    light(x,y,64,64,honey,10);
    light(x,y,30,30,gold,9);
    star(x+18,y-19,6,snow);
}
void roofHouse(int x,int y,int w,int h,int base,unsigned z){
    if(x+w<0||x-w>479||base<=y)return;
    Color top=z%3==1?hex(0x236683):z%3==2?hex(0x335585):hex(0x354577);
    fill(x-w,y,w*2,base-y,dusk);
    fill(x-w+2,y,w+w/2,base-y,slate);
    fill(x-w+1,y,2,base-y,hex(0x6079a0));
    // Chimney, stepped slate, ridge caps, small attic window.
    fill(x+w/3,y-h+4,6,h,dusk);
    fill(x+w/3-1,y-h+3,8,3,slate);
    for(int j=0;j<h;j++){
        int dx=w/4+j*(3*w/4+4)/h;
        int xx=x-1-w/7+j*w/(7*h),yy=y+j-h;
        fill(xx-dx,yy,2*dx+1,1,dusk);
        fill(xx-dx+1,yy,dx+dx/2,1,j%5==4?blend(top,dusk,12):top);
        dot(xx-dx+1,yy,hex(0xa4ccdb));
        if(j%5==0)fill(xx-dx+2,yy,dx/2+1,1,hex(0x72bacb),20);
        if(dx>8&&j%5==2)dot(xx+int(hash(z+j)%dx)-dx/2,yy,mist,15);
    }
    fill(x-w-2,y,2*w+5,3,black);fill(x-w-2,y,2*w+5,1,hex(0x6d92bc));
    fill(x-w/3-3,y-h,2*w/3+3,2,hex(0x77a3c2));
    if(w>=17)lancet(x-w/5,y-13,5,11,gold,dusk);
    for(int yy=y+4;yy+11<=base;yy+=16){
        fill(x-w,yy+11,2*w,2,dusk);
        for(int xx=x-w+6;xx<=x+w-3;xx+=10){
            unsigned zz=hash(z+xx+yy);
            Color lit=(zz&7)<3?hex(0x3e6690):zz%3?hex(0xffac49):gold;
            lancet(xx,yy,4,10,lit,black);
            if(zz%4==1 && lit==gold)light(xx,yy+4,11,13,honey,10);
        }
    }
}
void aqueduct(int base,int dx,int span,Color baseColor){
    for(int i=-1;i<6;i++) {
        int x=i*span+span/2-dx,r=span/2-6;
        for(int k=-span/2;k<span/2;k++) {
            int h=abs(k)<r?int(sqrtf(float(r*r-k*k))*.66f):0;
            fill(x+k,base-11,1,11+r-h,baseColor);
            fill(x+k,base+r-h-3,1,3,dusk);
            dot(x+k,base+r-h-4,hex(0x6989a5));
        }
        fill(x-r-7,base-17,span,2,baseColor);
        for(int j=-span/2;j<span/2;j+=8)fill(x+j,base-17,2,7,baseColor);
        fill(x-r-6,base-11,span,1,mist,20);
        diamond(x-r-6,base-17,2,gold);
        light(x-r-6,base-18,10,11,honey,17);
    }
}
void fork(const View& v){
    int tick=int(v.t%15600);
    if(!v.lightning || tick<10538 || tick>10988)return;
    int brightness=std::max(31-abs(tick-10640)/4,22-abs(tick-10894)/5);
    if(brightness<=0)return;
    unsigned seed=hash(v.t/15600+15);
    int x=((seed%2)?420:58)-v.yaw(2),y=-7;
    if(v.title())x=415;
    light(x,60,107,126,hex(0xacbbff),brightness/2);
    for(unsigned i=0;i<18;i++){
        unsigned z=hash(seed+i);
        int xx=x+int(z%35)-17,yy=y+int((z>>7)%8)+6;
        for(int k=-3;k<=3;++k)stroke(x+k,y,xx+k,yy,hex(0x8edaff),brightness/(abs(k)+1));
        stroke(x,y,xx,yy,snow,brightness);
        if(i%3==1){
            int sign=(i%2)?1:-1;
            stroke(xx,yy,xx+sign*17,yy+6,aqua,brightness/2);
            stroke(xx+sign*17,yy+6,xx+sign*26,yy+19,mist,brightness/2);
        }
        x=xx;y=yy;
    }
}
void harbor(const View& v){
    int h=v.horizon();
    gradient(0,h+8,hex(0x111637),hex(0x53bbcb));
    int cy=v.map()?118-v.dy/3:v.title()?140:v.ground==269?102:std::max(69,h*2/3);
    int cx=(v.map()?(v.west?429:51):v.title()?348:240)-v.yaw(11);
    light(cx,cy,165,157,hex(0x69dbed),11);
    stratus(v,45,0,hex(0x212c54),hex(0x768fbd));
    stratus(v,cy,1,hex(0x386698),hex(0xa2e6ef));
    fork(v);
    for(int i=-3;i<=34;++i) {
        unsigned z=hash(i+43);
        int x=16*i-v.yaw(5),y=h-int(z%42)-30;
        int w=7+int((z>>5)%9),a=13+int((z>>9)%40);
        Color c=blend(hex(0x2b5178),hex(0x72b8d2),i%2?6:14);
        fill(x-w,y,w*2,h-y,c);
        for(int k=0;k<a;++k)fill(x-w*k/a,y-a+k,w*k*2/a+1,1,c);
        if(z%4==0)fill(x,y-a-8,1,14,c);
        for(int j=0;j<11;j++)
            fill(x-w+3+j%3*4,y+4+j/3*7,2,3,z&(256u<<j)?gold:slate,17);
    }
    aqueduct(h-53,v.yaw(7),86,hex(0x345174));
    clocktower(v,cx,cy,h);
    bellTower(v,86-v.yaw(14),h,15,81);
    bellTower(v,403-v.yaw(14),h,12,96);
    for(int j=0;j<2;j++){
        for(int i=-2;i<15;i++){
            unsigned z=hash(i+74+j*33);
            int x=i*42-v.yaw(16+4*j)+j*16;
            int dep=abs(240-x);
            int y=h-int(z%26)-12-(dep*(j?3:6))/24-17*(1-j);
            roofHouse(x,y,20+int(z%7),19+int((z>>8)%24),h,z);
        }
    }
    fill(0,h,480,6,dusk);
    // Ripples sample the just-rendered buildings at changing depths.
    for(int y=h+4;y<480;y++){
        int d=y-h-4;
        int src=std::max(0,h-1-d*3/4);
        unsigned a=hash(d*1017);
        int dx=int(2*sinf(v.phase(1840)+d*.26f))+(int((a+v.t/112)%7)-3)*(1+d/48);
        Color tint=blend(hex(0x195371),hex(0x0b1936),std::min(32,d/5));
        auto* row=screen+y*480;
        for(int x=0;x<480;++x)row[x]=blend(tint,screen[src*480+std::clamp(x+dx,0,479)],13);
        if(a%3==0)fill(int((a+v.t/110)%502)-20,y,5+int(a%27),1,aqua,13);
        if(a%2==0)fill(cx+dx*2-6,y,4+int(a%14),1,gold,16);
    }
    aqueduct(h-3,v.yaw(23),116,dusk);
    // A veil of rain separates the much smaller distant windows from the cast.
    if(!v.map()) {
        fill(0,h-32,480,62,hex(0x254575),5);
        for(int j=0;j<31;j++){
            int a=(30-j)/6;
            fill(0,h-33-j,480,1,hex(0x254575),a);
            fill(0,h+30+j,480,1,hex(0x254575),a);
        }
    }
}
// A radial drum, spokes and teeth. A second, offset pass gives the
// wheel its visible thickness against the firebox.
void wheel(int x,int y,int r,int teeth,float angle,bool near){
    Color low=near?hex(0x3f1931):hex(0x452039);
    Color mid=near?hex(0xb55d35):hex(0x7a3440);
    Color hi=near?hex(0xffb55a):hex(0xc3593e);
    int band=std::max(5,r/7),hub=r/5,lip=band*2/3;
    for(int pass=1;pass>=0;pass--){
        int xx=x+pass*4,yy=y+pass*6;
        for(int i=0;i<teeth;i++){
            float a=i*(tau/teeth)+angle;
            float c=cosf(a),s=sinf(a);
            int u=int(.5f+r*c),w=int(.5f+r*s);
            int n=int((c-s)*5);
            Color l=pass?ink:blend(mid,hi,11+n);
            for(int k=-lip;k<=lip;k++){
                int fx=xx-int(k*s),fy=yy+int(k*c);
                stroke(fx+u-int(c*3),fy+w-int(s*3),fx+u+int(c*lip),fy+w+int(s*lip),
                        pass?ink:k==-lip?hi:k==lip?low:l);
                if(i%3==0 && abs(k)*4<band*3)
                    stroke(fx,fy,fx+u,fy+w,pass?ink:blend(low,l,std::clamp(k*2+15,0,32)));
            }
        }
        for(int j=-r;j<=r;j++) {
            int outer=int(sqrtf(float(r*r-j*j)));
            int m=(r-band)*(r-band)-j*j;
            int inner=m>0?int(sqrtf(float(m))):0;
            Color base=pass?ink:blend(mid,low,13+j*9/r);
            fill(xx-outer,yy+j,outer-inner+1,1,base);
            fill(xx+inner,yy+j,outer-inner+1,1,base);
        }
        if(!pass){
            ring(xx,yy,r,r,hi);ring(xx,yy,r-2,r-2,low);
            ring(xx,yy,r-band,r-band,low);ring(xx,yy,r-band+2,r-band+2,hi,22);
            for(int i=0;i<teeth;i+=3){
                float a=i*(tau/teeth)+angle;
                int u=int((r-band*.5f)*cosf(a)),w=int((r-band*.5f)*sinf(a));
                diamond(xx+u,yy+w,2,low);
                dot(xx+u,yy+w-1,hi);
            }
        }
        oval(xx,yy,hub+2,hub+2,pass?ink:low);
    }
    ring(x,y,hub,hub,hi);
    oval(x,y,hub-3,hub-3,mid);
    diamond(x,y,hub-6>2?hub-6:2,low);
    dot(x-2,y-2,gold);
}
void cable(const View& v,int x,int shift){
    int start=v.t/121%21;
    for(int j=-1;j<=24;++j){
        int y=21*j+(shift?-start:start);
        for(int ox:{-1,0,1}){
            ring(x+ox,y,4,8,ink);
            ring(x+ox,y+10,1,7,ink);
        }
        ring(x-1,y,4,8,copperRed);
        fill(x-1,y+6,1,8,copper);
        dot(x+2,y-5,gold);
    }
}
void forge(const View& v){
    int center=240-v.yaw(8),h=v.horizon();
    int axis=std::max(60,h-75);
    gradient(0,h,hex(0x190f2b),hex(0xa84030));
    gradient(h,480-h,hex(0xa84030),hex(0x1a0c27));
    for(int k=-3;k<=3;++k){
        int u=center+86*k;
        int top=axis-72+abs(k)*15;
        for(int i=-30;i<=30;i++){
            int a=top+(i*i)/35;
            fill(u+i,a,1,h+75-a,hex(0x3c1828));
            fill(u+i,a,1,5,copperRed);
            dot(u+i,a,gold,16);
            if(abs(i)<24) {
                int flicker=int(19*sinf(v.phase(2090)+.18f*i+k*2)+6*sinf(v.phase(1180)+.33f*i));
                fill(u+i,a+10,1,h+10-a,hex(0xc43823));
                fill(u+i,h-32+flicker,1,60-flicker,honey);
                fill(u+i,h-10+flicker/2,1,18-flicker/2,gold);
            }
        }
        for(int i=-3;i<=3;i++){
            fill(u+i*7-1,top+24,3,125,hex(0x642136));
            fill(u+i*7-1,top+24,1,125,honey);
        }
        for(int j=0;j<6;j++){
            fill(u-23,top+38+j*24,46,3,copperRed);
            fill(u-23,top+38+j*24,46,1,honey);
        }
        fill(u+31,0,20,480,hex(0x301129));
        fill(u+33,0,3,480,copperRed);
        fill(u+38,0,3,480,hex(0x6e3240));
        for(int j=0;j<10;j++){
            int t=j*53+11;
            fill(u+29,t,25,6,dusk);
            fill(u+29,t+1,25,1,copper);
        }
        light(u,h-8,51,100,honey,21);
    }
    wheel(119-v.yaw(14),axis-105,69,24,-v.phase(32000),false);
    wheel(327-v.yaw(14),axis-131,101,36,v.phase(48000),false);
    for(int x:{50,420})cable(v,x-v.yaw(13),x==50);
    int r=v.ground==269||v.ground==224?56:78;
    int ax=240-v.yaw(17);
    wheel(ax,axis,r,24,v.phase(23800),true);
    for(int k:{-1,1}){
        wheel(ax+k*(r+53),axis+41,45,15,-v.phase(14875),true);
        wheel(ax+k*(r+132),axis-23,51,18,v.phase(17850),true);
    }
    // Fire reflected from the furnace throat and cast-iron catwalk.
    int bridge=h+10;
    for(int i=-2;i<20;i++){
        int x=i*29-v.yaw(21);
        fill(x,bridge-28,5,31,ink);
        stroke(x,bridge-24,x+27,bridge-2,copperRed);
        stroke(x,bridge-2,x+27,bridge-24,copperRed);
        fill(x,bridge+11,4,138,ink);
        stroke(x,bridge+106,x+58,bridge+11,ink);
    }
    fill(0,bridge-27,480,4,ink);
    fill(0,bridge-28,480,1,gold);
    fill(0,bridge-3,480,14,ink);
    fill(0,bridge+3,480,2,copperRed);
    fill(0,bridge+11,480,1,honey);
    for(int side:{-1,1}) {
        int x=240+side*219-v.yaw(23);
        cable(v,x+side*20,side==1);
        wheel(x,bridge+82,72,21,-side*v.phase(26000),true);
    }
    light(ax,axis+r,116,75,honey,14);
    light(ax,axis,r/2,r/2,honey,6);
    for(int k=0;k<96;++k){
        unsigned z=hash(k+9);
        int y=bridge+35-int(((z>>10)+v.t/(6+(z&7)))%267);
        int x=int(z%480)+int(9*sinf(v.phase(2590)+k+y*.06f));
        fill(x,y,1+int(z%2),1+int(z%4),z%3?gold:honey,12+int(z%19));
    }
}
void aurora(const View& v,int y,int layer,Color glow) {
    float theta=v.phase(26000+layer*4800);
    for(int i=-6;i<=480;i+=2) {
        float phi=(i+v.yaw(4))*.021f+layer*2+theta;
        float wave=26*sinf(phi)+12*sinf(1.78f*phi+theta);
        int base=y+int(wave)+int(2*sinf(i*.27f+theta));
        int rise=59+int(24*cosf(phi+theta)+13*sinf(i*.2f+theta*3));
        int hi=11+int(5*cosf(phi));
        for(int u=0;u<=rise;u+=2) {
            int a=hi*(rise-u)/rise;
            int x=i+u/5;
            dot(x,base-u,glow,a);dot(x+1,base-u,glow,a);
            dot(x,base-u-1,glow,a);dot(x+1,base-u-1,glow,a);
        }
        fill(i,base+1,2,2,glow,hi/2);
    }
}
void island(const View& v,int x,int y,int w,int tiers) {
    for(int i=-w;i<=w;i++) {
        int d=w-abs(i);
        unsigned z=hash((i+w)/5+457);
        int h=4+d*2/3+int(z%16);
        Color c=blend(hex(0x181940),hex(0x424e8b),z%30);
        fill(x+i,y,1,h,c);
        fill(x+i,y,1,2+int(z%4),mist);
        if(z%9<2)fill(x+i,y+4,1,h-5,aqua,17);
        if(i%4==0)dot(x+i,y+h,aqua,22);
    }
    for(int j=-tiers;j<=tiers;j++){
        int a=x+j*w/(tiers+1);
        int r=w/(tiers*3+3);
        int h=14+w/2-abs(j)*7+int(hash(j+222)%19);
        bellTower(v,a,y,r,h);
        fill(a-r-2,y-2,r*2+4,3,snow);
        if(r>=7)light(a,y-16,14,19,aqua,11);
    }
    for(int u:{-1,1}){
        int xx=x+u*w*2/3;
        for(int j=0;j<w+21;++j){
            int a=(w+21-j)*20/(w+21);
            fill(xx-2,y+4+j,5,1,aqua,a);
            if((j+67-v.t/64%31)%19<8)dot(xx+1,y+4+j,snow,a);
        }
    }
}
void celestial(const View& v){
    const int h=v.horizon(),mx=(v.map()?402:239)-v.yaw(3),my=std::max(55,h-117);
    gradient(0,h+50,hex(0x0a0b30),hex(0x775ebc));
    gradient(h+50,430-h,hex(0x775ebc),hex(0x102448));
    aurora(v,72,0,hex(0x59ddff));aurora(v,133,1,hex(0x4bffcf));
    for(int i=0;i<165;i++) {
        unsigned z=hash(i+734);
        int x=int(z%496)-8-v.yaw(4),y=int((z>>9)%273);
        int a=31-abs(1150-int((v.t+z)%2300))/52;
        if(i%13==1)star(x,y,2+z%5,snow,a);
        else dot(x,y,snow,a);
    }
    light(mx,my,125,124,hex(0x6bdafa),16);
    int r=v.map()?44:56;
    oval(mx,my,r,r,hex(0xe2ffff));oval(mx-4,my-6,r-6,r-6,hex(0xf7ffff));
    for(int i=0;i<41;i++) {
        unsigned z=hash(i+402);
        int dx=int(z%80)-40,dy=int((z>>9)%80)-40;
        if(dx*dx+dy*dy<(r-8)*(r-8))oval(mx+dx,my+dy,3+int(z%5),2+int(z%5),hex(0x81a7da),4);
    }
    ring(mx,my,r+2,r+2,snow,28);ring(mx,my,r+7,r+7,aqua,16);
    for(int k=0;k<3;k++){
        float tilt=-.33f+k*.31f,phase=v.phase(33200)+k*2.08f;
        for(int i=0;i<321;i++){
            float a=i*(tau/320);
            int xx=int((99+k*20)*cosf(a)),yy=int(30*sinf(a)+tilt*xx);
            if(xx*xx+yy*yy>r*r||sinf(a)>0)dot(mx+xx,my+yy,k==1?gold:aqua,22);
        }
        int xx=int((99+k*20)*cosf(phase)),yy=int(30*sinf(phase)+tilt*xx);
        star(mx+xx,my+yy,7,gold);light(mx+xx,my+yy,10,10,gold,16);
    }
    stratus(v,h-39,0,hex(0x565999),hex(0xead5ff));
    island(v,98-v.yaw(7),h-32+int(sinf(v.phase(9540))*4),44,2);
    island(v,366-v.yaw(8),h+19+int(cosf(v.phase(12860))*7),70,2);
    stratus(v,h+33,1,hex(0x37447c),hex(0xb2e4ff));
    island(v,-5-v.yaw(15),h+67+int(sinf(v.phase(12650))*8),69,2);
    island(v,473-v.yaw(19),h+94+int(cosf(v.phase(10500))*6),67,2);
    stratus(v,h+123,2,hex(0x2b3968),hex(0x789fce));
    stratus(v,h+175,3,hex(0x202955),hex(0x708eda));
}
void renderSky(int zone,const View& v){
    switch(zone){
    case 0:harbor(v);break;
    case 1:forge(v);break;
    default:celestial(v);break;
    }
}
#ifdef ESP_PLATFORM
void renderBackdrop(int zone,const View& v){
    renderSky(zone,v);
    if(v.map())fill(0,41,480,392,black,11);
    else stageLayer(zone,v.ground,v.t,v.dx,v.gentle);
}
// Each task owns one buffer. The single outstanding request transfers
// ownership of the back buffer, and the reply hands it back after drawing.
// Neither the worker nor its drawing helpers ever read live game state.
struct SkyJob {
    View view;
    int zone;
    Color* target;
};
struct SkyCache {
    QueueHandle_t request=nullptr,ready=nullptr;
    SkyJob front{};
    Color* back=nullptr;
    bool busy=false;

    static void worker(void* arg){
        auto& cache=*static_cast<SkyCache*>(arg);
        for(;;){
            SkyJob job;
            if(xQueueReceive(cache.request,&job,portMAX_DELAY)!=pdTRUE)continue;
            screen=job.target;
            renderBackdrop(job.zone,job.view);
            xQueueSend(cache.ready,&job,portMAX_DELAY);
            vTaskDelay(1);
        }
    }
    bool start(){
        auto* buffers=static_cast<Color*>(heap_caps_malloc(2*480*480*sizeof(Color),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
        if(!buffers)return false;
        request=xQueueCreate(1,sizeof(SkyJob));
        ready=xQueueCreate(1,sizeof(SkyJob));
        if(!request||!ready||xTaskCreatePinnedToCore(worker,"rain-sky",6144,this,1,nullptr,0)!=pdPASS){
            if(request)vQueueDelete(request);
            if(ready)vQueueDelete(ready);
            heap_caps_free(buffers);
            return false;
        }
        front={View{},-1,buffers};
        back=buffers+480*480;
        return true;
    }
    static bool matches(const SkyJob& a,const SkyJob& b){
        return a.zone==b.zone&&a.view.ground==b.view.ground&&a.view.west==b.view.west&&
               a.view.lightning==b.view.lightning&&a.view.gentle==b.view.gentle;
    }
    void draw(int zone,View v){
        SkyJob current{v,zone,back},done;
        if(busy&&xQueueReceive(ready,&done,0)==pdTRUE){
            busy=false;
            if(matches(done,current)){
                back=front.target;
                front=done;
            }
        }
        if(!matches(front,current)){
            // The first frame of a scene must never show the previous one.
            renderBackdrop(zone,v);
            front={v,zone,front.target};
            memcpy(front.target,screen,480*480*sizeof(Color));
            return;
        }
        if(!busy&&v.t!=front.view.t){
            current.target=back;
            busy=xQueueSend(request,&current,0)==pdTRUE;
        }
        memcpy(screen,front.target,480*480*sizeof(Color));
    }
};
#endif
}
void sky(int zone,uint32_t ms,int panX,int panY,int feetY){
    View v{ms,panX,panY,feetY,game.climate().lightning,(game.s().floor&1)!=0,game.file.gentle!=0};
    renderSky(zone,v);
}
#ifdef ESP_PLATFORM
void backdrop(int zone,uint32_t ms,int panX,int panY,int feetY){
    View v{ms,panX,panY,feetY,game.climate().lightning,(game.s().floor&1)!=0,game.file.gentle!=0};
    static SkyCache cache;
    static const bool available=cache.start();
    if(available)cache.draw(zone,v);
    else renderBackdrop(zone,v);
}
#endif
}
