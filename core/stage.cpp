#include "stage.h"
#include "paint.h"
#include <cmath>

namespace spire::draw {
namespace {
struct Stone {
    Color rim,dark,wall,light,cap,reflection,lamp;
};
constexpr Stone materials[]={
    {hex(0x648fa8),hex(0x141532),hex(0x33476e),hex(0x9acde1),hex(0x4e668e),hex(0xa5e9ff),hex(0xffa033)},
    {hex(0x9c5234),hex(0x200e23),hex(0x552840),hex(0xf7a35b),hex(0x824342),hex(0xff9244),hex(0xff5719)},
    {hex(0x7cadde),hex(0x161747),hex(0x3a3d89),hex(0xe6fbff),hex(0x566db7),hex(0xb1f9ff),hex(0x4ffbeb)}
};
void stonePost(const Stone& m,int x,int y,int w,int h) {
    int a=x-w,b=y-h;
    fill(a,b,2*w+1,h,m.dark);fill(a+2,b,2*w-3,h-2,m.wall);
    fill(a+2,b,3,h-2,m.rim);
    fill(x+w-4,b,3,h-2,m.dark);
    fill(x-2,b,2,h-2,m.rim);
    for(int u:{y-5,b}){
        fill(a-3,u,2*w+7,7,m.dark);
        fill(a-2,u+1,2*w+5,3,m.cap);
        fill(a-2,u+1,2*w+4,1,m.light);
        fill(a-1,u+5,2*w+3,1,copper);
    }
    for(int j=0;j<4;j++)
        fill(a-2+j,b-j,2*w+4-j*2,1,j==3?m.light:m.rim);
    diamond(x,b+11,4,m.dark);diamond(x,b+10,2,gold);
}
void sconce(const Stone& m,int x,int y,uint32_t t,int zone,bool gentle) {
    const int top=y-89;
    fill(x-5,top+1,11,87,m.dark);
    fill(x-3,top+1,5,84,copper);
    fill(x-2,top+1,1,84,gold);
    for(int k:{-1,1}){
        int u=x+8*k;
        ring(u,top+16,7,9,copper);
        ring(u,top+15,7,9,gold);
        diamond(x+15*k,top+13,3,copper);
        stroke(x+15*k,top+13,x,top+34,m.dark);
        stroke(x+15*k,top+12,x,top+33,copper);
    }
    for(int u:{top,top+6,top+38,top+69}){
        fill(x-7,u,15,5,m.dark);fill(x-6,u+1,13,2,copper);
        fill(x-5,u+1,9,1,gold);
    }
    for(int j=0;j<36;++j){
        int d=15-j/8;
        int u=top-34+j;
        fill(x-d-1,u,2*d+3,1,m.dark);
        fill(x-d+2,u,2*d-3,1,m.lamp);
        fill(x-d+5,u,d-5,1,snow);
        fill(x+2,u,d-5,1,zone==2?mist:gold);
        if(j%13==7)fill(x-d,u,d*2,1,copper);
    }
    for(int j=0;j<19;j++){
        int d=std::max(2,19-j-j/4);
        int u=top-35-j;
        fill(x-d-1,u,d*2+3,1,m.dark);
        fill(x-d+1,u,d-1,1,j%4==0?m.light:m.cap);
        dot(x-d,u,gold);dot(x+1,u,copper);
    }
    fill(x-18,top-34,37,3,m.dark);fill(x-19,top-35,39,2,gold);
    diamond(x,top-55,5,m.dark);diamond(x,top-55,3,gold);
    int flicker=gentle?0:int(2*sinf(t*.008f)+2*cosf(t*.018f));
    light(x,top-18,83,90,m.lamp,13+flicker);
    light(x,top-18,36,55,m.lamp,19+flicker);
    star(x-6,top-28,13,snow,24);
}
void floor(const Stone& m,int y,int origin,uint32_t t,int zone) {
    // Project courses on the continuous ground plane. Each span has a
    // chamfered top edge and a changing reflection of the nearest light.
    int row=0;
    for(int a=y;a<480;++row) {
        int height=12+(a-y)*25/100;
        int b=a+height;
        for(int j=a;j<b&&j<480;++j) {
            int w=55+(j-y)/2;
            int center=origin+(origin-240)*(j-y)/150+(row%2?w/2:0);
            auto* dst=screen+j*480;
            int left=(center/w)+1;
            for(int i=-left;i*w+center<480;++i) {
                int x=i*w+center;
                int k=(row*853+i*261)&63;
                int dx=std::min(j-a,b-1-j),bevel=std::max(0,3-dx);
                auto c=blend(m.wall,m.cap,16+k/5-(j-a)*6/height);
                if(j==a)c=m.dark;
                else if(j==a+1)c=m.rim;
                else if(j==b-1)c=m.wall;
                int from=std::max(0,x),to=std::min(480,x+w);
                if(to<=from)continue;
                std::fill(dst+from,dst+to,c);
                fill(x-1-bevel,j,2*bevel+2,1,m.dark);
                dot(x+1+bevel,j,m.rim);
                if(j==a+2)fill(x+3,j,w-7,1,m.light,15);
                if(j==b-3)fill(x+4,j,w-10,1,m.dark,12);
                if((j+k)%5==1){
                    int q=(k*97+j*53)%w;
                    fill(x+q,j,2+(k%7),1,m.light,8);
                }
            }
            int flash=int(t/40+j);
            for(int k:{-1,1}) {
                int x=origin+210*k+k*(j-y)/4;
                int u=x+int(5*sinf(j*.48f+t*.003f));
                if((flash/3)%3)fill(u-11,j,12+(j*89)%25,1,m.lamp,14);
            }
            if(zone!=1&&j%3) {
                int x=origin+int(sinf(j*.12f+t*.004f)*21);
                fill(x-23,j,10+j*11%62,1,m.reflection,6);
            }
        }
        a=b;
    }
    for(int i=0;i<9;i++){
        int u=(t+149*i)%1720;
        if(u>=570||zone!=0)continue;
        int x=(i*371)%489+origin-240,yy=y+(i*17)%83;
        ring(x,yy,1+u/22,1+u/79,m.reflection,21-u/28);
    }
}
}
void stageLayer(int zone,int feetY,uint32_t ms,int pan,bool gentle){
    const auto& m=materials[zone];
    int y=feetY-35,center=240-pan;
    floor(m,y,center,ms,zone);
    for(int j=-6;j<=6;j++){
        int x=center+j*56;
        for(int side:{-1,1}){
            int a=x+side*14;
            stroke(x,y-33,a,y-15,m.dark);
            stroke(a,y-15,x,y-2,m.dark);
            stroke(x,y-32,a-side,y-15,copper);
            stroke(a-side,y-15,x,y-3,copper);
        }
        ring(x,y-16,7,9,m.dark);
        ring(x,y-16,6,8,m.rim);
        diamond(x,y-16,3,zone==2?aqua:gold);
        fill(x+25,y-31,6,34,m.dark);fill(x+26,y-31,2,30,m.rim);
    }
    for(int u:{y-33,y-5}){
        fill(0,u,480,8,m.dark);fill(0,u,480,3,m.wall);
        fill(0,u,480,1,m.light);fill(0,u+4,480,1,copper);
    }
    for(int k:{-1,1}){
        int x=center+140*k;
        stonePost(m,x,y,9,41);
        diamond(x,y-49,6,m.dark);diamond(x,y-49,4,copper);
        star(x,y-50,4,gold);
        int a=center+216*k;
        shade(a,y+6,29,8);
        sconce(m,a,y,ms+47*k,zone,gentle);
        stonePost(m,a,y+7,17,52);
        light(a,y+17,63,70,m.lamp,9);
        for(int j=0;j<4;j++){
            int u=a+k*(8+3*j);
            ring(u,y-25-12*j,8,7,zone==0?hex(0x397359):copper,23);
        }
    }
    light(center,feetY+8,125,46,m.reflection,zone==1?4:6);
}
void stage(int zone,int feetY,uint32_t ms,int pan){
    stageLayer(zone,feetY,ms,pan,game.file.gentle);
}
}
