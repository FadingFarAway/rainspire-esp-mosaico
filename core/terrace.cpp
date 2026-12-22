#include "terrace.h"
#include "paint.h"
#include <cmath>
#include <algorithm>

namespace spire::terrace {
using namespace draw;
namespace {
struct Paint {
    Color edge,deep,stone,trim,cap,bright,paving,grout,accent,light;
};
constexpr Paint paints[]={
    {hex(0x11112d),hex(0x232445),hex(0x3a4a70),hex(0x5c7b9c),hex(0x476993),hex(0xa0cae3),
        hex(0x657d9a),hex(0x354265),hex(0x51cbb5),hex(0xffaf47)},
    {hex(0x1a1029),hex(0x392036),hex(0x692f32),hex(0xb76033),hex(0x8c4734),hex(0xffbd74),
        hex(0x9f6559),hex(0x563750),hex(0xff9638),hex(0xff802d)},
    {hex(0x101034),hex(0x26265e),hex(0x385293),hex(0x6a89c5),hex(0x6085cd),hex(0xd5f8ff),
        hex(0x91abd9),hex(0x4461a1),hex(0x75e7ed),hex(0x5dfaff)}
};
struct Torch {float x,y,z;int flicker;};
struct Camera {
    float focusX=0,focusY=0,cs=1,sn=0,shiftX=0,shiftY=0;
    float heroX=0,heroY=0;
    int zone=0,floor=-1,count=0;
    uint32_t time=0;
    Torch lamps[7]{};
#ifdef ESP_PLATFORM
    Point sources[7]{};
#endif
    int next[9][9]{};
    char cells[11][11]{};
} cam;
Paint p;
inline uint32_t randomize(uint32_t a) {
    a^=a>>16;a*=0x21f0aaadu;a^=a>>15;a*=0x735a2d97u;return a^(a>>15);
}
inline char at(int x,int y){return cam.cells[y+1][x+1];}
inline bool path(int x,int y){return at(x,y)!=' '&&at(x,y)!='#';}
inline bool solid(int x,int y){return at(x,y)=='#';}
inline void edge(Point a,Point b,Color c,int opacity=32){
    stroke(a.x,a.y,b.x,b.y,c,opacity);
}
inline Point plus(Point a,int x,int y){return {a.x+x,a.y+y};}
// Convex polygon scan converter. Intersections use 16.16 edge stepping.
// Three- and four-sided faces share the same top-left coverage convention.
void face(Color c,Point a,Point b,Point d,Point e,int alpha=32){
    Point v[4]={a,b,d,e};int lo=480,hi=0;
    for(Point t:v){lo=std::min(lo,t.y);hi=std::max(hi,t.y);}
    lo=std::max(0,lo);hi=std::min(480,hi);
    if(lo>=hi)return;
    int16_t left[480],right[480];
    for(int j=0;j<4;++j){
        Point u=v[j],w=v[(j+1)&3];
        if(u.y==w.y)continue;
        bool forward=u.y<w.y;
        if(!forward)std::swap(u,w);
        int from=std::max(lo,u.y),to=std::min(hi,w.y);
        if(to<=from)continue;
        int step=(w.x-u.x)*65536/(w.y-u.y);
        int x=u.x*65536+(from-u.y)*step+32768;
        int16_t* side=forward?left:right;
        for(int y=from;y<to;++y,x+=step)side[y]=int16_t(x>>16);
    }
    for(int j=lo;j<hi;++j){
        int u=left[j],w=right[j];
        if(u>w)std::swap(u,w);
        u=std::max(0,u);w=std::min(480,w);
        if(w<=u)continue;
        auto* dest=screen+j*480+u;
#ifdef ESP_PLATFORM
        if(alpha==32)solidSpan(dest,w-u,c);
#else
        if(alpha==32)std::fill_n(dest,w-u,c);
#endif
        else for(int i=u;i<w;++i,++dest)*dest=blend(*dest,c,alpha);
    }
}
inline void tri(Color c,Point a,Point b,Point d,int alpha=32){face(c,a,b,d,d,alpha);}
struct Rect { Point nw,ne,se,sw; };
inline Rect plane(float x,float y,float w,float h,float z){
    return {project(x-w,y-h,z),project(x+w,y-h,z),project(x+w,y+h,z),project(x-w,y+h,z)};
}
inline void top(Rect r,Color c,int a=32) {face(c,r.nw,r.ne,r.se,r.sw,a);}
void walls(Rect lower,Rect upper,Color c,Color side,bool trim=true){
    // Test the signed area of each vertical side against the camera.
    auto visible=[](Point a,Point b,Point d){
        return (b.x-a.x)*(d.y-a.y)-(b.y-a.y)*(d.x-a.x)>0;
    };
    if(visible(upper.sw,lower.sw,lower.nw)){
        face(side,upper.sw,lower.sw,lower.nw,upper.nw);
        edge(lower.nw,upper.nw,p.edge);
    }
    if(visible(upper.ne,lower.ne,lower.se)){
        face(side,upper.ne,lower.ne,lower.se,upper.se);
        edge(lower.ne,upper.ne,p.edge);
    }
    face(c,upper.sw,upper.se,lower.se,lower.sw);
    if(trim){
        edge(upper.sw,lower.sw,p.edge);edge(upper.se,lower.se,p.edge);
        edge(lower.sw,lower.se,p.edge);
    }
}
Rect block(float x,float y,float sx,float sy,float from,float to,Color c,Color lid){
    Rect lower=plane(x,y,sx,sy,from),upper=plane(x,y,sx,sy,to);
    walls(lower,upper,c,blend(c,p.edge,12));
    top(upper,lid);edge(upper.nw,upper.ne,p.bright,22);
    edge(upper.sw,upper.se,p.edge);edge(upper.sw,upper.nw,p.trim);
    edge(upper.ne,upper.se,p.deep);
    return upper;
}
void chain(Point a,Point b,int drop){
    Point last=a;
    for(int j=1;j<=12;++j){
        Point u={a.x+(b.x-a.x)*j/12,a.y+(b.y-a.y)*j/12+drop*j*(12-j)/36};
        edge(plus(last,0,1),plus(u,0,1),p.edge);
        edge(last,u,j%2?copper:gold);last=u;
    }
}
void foundation(int x,int y,uint32_t salt){
    Rect slab=plane(x,y,.504f,.504f,-.055f);
    Rect low=plane(x,y,.494f,.494f,-1.47f);
    walls(low,slab,p.deep,p.edge);
    if(at(x,y+1)==' '){
        Point a=slab.sw,b=slab.se,u=low.sw,v=low.se;
        for(int k:{4,9,27,37})edge(plus(a,0,k),plus(b,0,k),k==4?p.trim:p.edge);
        Point center=project(x,y+.5f,-.58f);
        for(int i=-7;i<=7;i++){
            int h=12-std::max(abs(i)-3,0);
            fill(center.x+i,center.y+6-h,1,h+10,p.edge);
            dot(center.x+i,center.y+5-h,p.trim);
        }
        Color flame=cam.zone==2?aqua:gold;
        if(salt%3){
            for(int i:{-3,1})fill(center.x+i,center.y-3,3,12,flame);
            fill(center.x-5,center.y+1,10,2,p.deep);
            light(center.x,center.y+4,18,19,p.light,11);
        }
        for(int k=0;k<2;k++){
            Point q=k?b:a,lower=k?v:u;
            edge(plus(q,-1,0),plus(lower,-1,0),p.edge);
            edge(q,lower,p.stone);edge(plus(q,2,0),plus(lower,2,0),p.trim);
            diamond(q.x,q.y+7,3,copper);
        }
        if(salt%4==0)chain(plus(a,0,6),plus(b,0,6),17);
    }
}
Color lit(Color base,float x,float y){
    // Coarse, three-band diffuse illumination plus a drifting cloud shadow.
    int a=int(9+x*.9f-y*.65f);
    int wave=int((cam.time/72+unsigned(x*37+y*23+740))%390);
    int sun=std::max(0,52-abs(195-wave));
    Color c=blend(base,p.bright,std::clamp(a/2+sun/6,0,18));
    for(int k=0;k<cam.count;k++){
        const auto& l=cam.lamps[k];
        float dx=x-l.x,dy=y-l.y;
        int d=int(13-(dx*dx+dy*dy)*4)+l.flicker/3;
        if(d>0)c=blend(c,p.light,d);
    }
    return c;
}
void tile(int x,int y,uint32_t salt){
    Rect full=plane(x,y,.509f,.509f,0);
    top(full,p.grout);
    Color surface=lit(blend(p.paving,p.stone,salt%6),x,y);
    Rect r=plane(x,y,.471f,.462f,0);
    top(r,surface);
    edge(r.nw,r.ne,blend(surface,p.bright,21));
    edge(r.nw,r.sw,p.bright,12);
    edge(r.sw,r.se,p.grout,25);
    edge(plus(r.sw,0,-1),plus(r.se,0,-1),p.grout,9);
    edge(r.ne,r.se,p.grout,12);
    // Cast stepped shadows along walls from an upper-left key light.
    if(solid(x,y-1)){
        face(p.edge,r.nw,r.ne,plus(r.ne,6,7),plus(r.nw,4,7),10);
        face(p.edge,r.nw,r.ne,plus(r.ne,2,3),plus(r.nw,2,3),8);
    }
    if(solid(x-1,y))face(p.edge,r.nw,plus(r.nw,5,4),plus(r.sw,5,0),r.sw,9);
    if(solid(x+1,y))face(p.edge,r.ne,plus(r.ne,-3,3),plus(r.se,-4,0),r.se,6);
    Point m=project(x,y);
    if(cam.zone==1||salt%6==1){
        for(int t:{-1,1})for(int k:{-1,1}){
            Point q=project(x+t*.368f,y+k*.338f);
            if(cam.zone==1){
                diamond(q.x,q.y,2,p.grout);dot(q.x,q.y-1,gold);
            }else{
                stroke(q.x,q.y,q.x-t*4,q.y,p.bright,22);
                stroke(q.x,q.y,q.x,q.y-k*4,p.bright,22);
            }
        }
    }
    if((salt>>8)%5==0){
        // Recessed stones and brass inlays. Thin, near-facing highlights.
        Point a=project(x-.318f,y-.292f),b=project(x+.321f,y+.292f);
        stroke(a.x,a.y,b.x,a.y+1,p.grout,14);stroke(b.x,a.y+1,b.x,b.y,p.grout,16);
        stroke(a.x,a.y,a.x,b.y-1,p.bright,14);stroke(a.x,b.y-1,b.x,b.y,p.bright,14);
        for(int i=0;i<3;++i)dot(a.x+1+i,b.y-3,p.bright,26);
    }
    if((salt>>5)%6==0){
        int dx=(salt&4)?1:-1;
        for(int k=0;k<7;++k){
            int yy=m.y-14+k;
            int xx=m.x+dx*(12+(k<4?-k:k-7));
            dot(xx,yy,p.grout,21);dot(xx+1,yy,p.bright,17);
        }
    }
    for(int n=0;n<5;++n){
        uint32_t v=randomize(salt+n*128);
        int xx=m.x+int(v%35)-17,yy=m.y+int((v>>9)%24)-11;
        fill(xx,yy,1+int(v>>28)%5,1,(v&2)?p.grout:p.bright,5+n);
    }
    if(cam.zone==0){
        int spec=std::max(0,20-abs((int(cam.time/82+salt)%90)-45));
        for(int i=0;i<3;++i){
            int off=int((salt+cam.time/156+i*13)%12)-6;
            fill(m.x+off-6,m.y+8-3*i,4+spec/2,1,p.bright,(spec+5)/2);
        }
    }
    if(at(x,y+1)==' '){
        edge(r.sw,r.se,copper);
        edge(plus(r.sw,0,-1),plus(r.se,0,-1),gold,23);
    }
}
void sprig(int x,int y,uint32_t seed,int amount){
    constexpr Color leaf[]={hex(0x123443),hex(0x15534e),hex(0x288662),hex(0x55b763),hex(0xb0e478)};
    for(int i=0;i<amount;i++){
        unsigned n=randomize(seed+i*43);
        int u=x+int(n%19)-9,v=y+int((n>>10)%10)-5;
        int size=2+int(n>>27)%3;
        int move=int((cam.time/310+n)%7);
        u+=(move==4||move==5);
        diamond(u,v+1,size+1,leaf[0]);
        diamond(u,v,size,leaf[1+(n%3)]);
        fill(u-1,v-2,2,1,leaf[4]);
        if(n%6==0){diamond(u+2,v-3,2,hex(0xb393ff));dot(u+2,v-4,snow);}
    }
}
// Roof halves meet on a ridge in tower coordinates. The outer gables
// are separately projected so a turn of the camera reveals their side.
void mansard(int x,int y,float z,uint32_t seed) {
    const float h=.36f+.085f*(seed%3);
    const float ridge=z+h;
    Color slate=seed%2?hex(0x295586):hex(0x28577b);
    auto a=plane(x,y,.505f,.51f,z+.05f);
    auto l=project(x-.502f,y,ridge),r=project(x+.502f,y,ridge);
    tri(p.stone,a.nw,l,a.sw);tri(p.deep,a.ne,r,a.se);
    face(p.stone,a.nw,a.ne,r,l);
    face(slate,l,r,a.se,a.sw);
    for(int j=1;j<=4;++j){
        float t=j*.2f,dy=y+t*.51f;
        auto p1=project(x-.5f,dy,ridge-(h-.05f)*t);
        auto p2=project(x+.5f,dy,ridge-(h-.05f)*t);
        edge(p1,p2,p.deep);
        edge(plus(p1,0,1),plus(p2,0,1),p.bright,15);
        for(int u=0;u<4;++u){
            float xx=x-.415f+u*.238f+(j%2)*.077f;
            auto joint=project(xx,dy,ridge-(h-.05f)*t);
            fill(joint.x,joint.y-3,1,3,p.deep,25);dot(joint.x+1,joint.y-2,p.bright,16);
        }
    }
    edge(a.sw,a.se,p.edge);edge(plus(a.sw,0,1),plus(a.se,0,1),p.trim);
    edge(l,a.sw,p.bright);edge(r,a.se,p.deep);
    edge(l,r,copper);edge(plus(l,0,-1),plus(r,0,-1),gold);
    if(seed%3==0){
        block(x-.24f,y+.03f,.088f,.104f,ridge-.13f,ridge+.25f,p.stone,p.trim);
        block(x-.24f,y+.03f,.123f,.135f,ridge+.24f,ridge+.31f,p.deep,p.trim);
    }else {
        float u=x+.08f;
        auto base=block(u,y+.327f,.144f,.119f,z+.09f,z+.385f,p.deep,p.trim);
        Point m=project(u,y+.446f,z+.214f);
        fill(m.x-3,m.y-2,7,6,p.light);fill(m.x,m.y-3,1,7,p.deep);
        light(m.x,m.y,12,10,p.light,12);
        Point peak=project(u,y+.424f,z+.596f);
        tri(p.stone,base.sw,base.se,peak);
        tri(p.deep,base.ne,base.se,peak);
        edge(peak,base.sw,gold);edge(peak,base.se,copper);
    }
}
void garden(int x,int y,float z,uint32_t seed) {
    // Honey locust, with a lit lower canopy and clusters of wisteria.
    auto b=project(x,y,z+.08f),a=project(x,y,z+.73f);
    for(int i=-3;i<=3;++i)edge(plus(b,i,1),plus(a,i,5),i==-1?hex(0xad6343):hex(0x42253b));
    for(int i:{-1,1}) {
        edge(plus(a,i*12,0),plus(b,0,-4),copper);
        edge(plus(a,i*12,1),plus(b,0,-3),p.deep);
    }
    shade(b.x,b.y+2,15,5,16);
    for(int lob=0;lob<5;lob++){
        int dx=lob==4?0:(lob-2)*9+4,dy=lob==4?-9:abs(dx)/3;
        int w=int(sinf(.0021f*cam.time+lob*.27f)*1.6f);
        int sx=a.x+dx+w,sy=a.y+dy;
        for(int j=-7;j<=8;j++){
            int width=10-j*j/10;
            fill(sx-width,sy+j,2*width+1,1,j>=5?hex(0x11293c):j>=2?hex(0x125051):hex(0x1c7864));
            dot(sx-width,sy+j,hex(0x72c069),24);
        }
        sprig(sx,sy-2,seed+lob*37,12);
        for(int n=0;n<4;n++){
            uint32_t q=randomize(seed+lob*520+n);
            int xx=sx+int(q%17)-8,yy=sy+int((q>>8)%9)-4;
            if(q%3==1){
                diamond(xx,yy,2,hex(0xae76de));fill(xx,yy-1,2,1,snow);
                fill(xx,yy+2,1,3+q%4,hex(0xb587f4));
            }else fill(xx,yy,3,1,hex(0x91d671));
        }
    }
}
void boiler(int x,int y,float z,uint32_t seed){
    float h=.19f+.075f*sinf(cam.time*.0022f+float(seed%13));
    block(x,y,.308f,.286f,z,z+.125f,p.deep,p.stone);
    for(int d:{-1,1}) {
        float u=x+.19f*d;
        block(u,y,.068f,.132f,z+.12f,z+.23f+h,copper,gold);
        auto q=project(u,y+.143f,z+.21f);
        light(q.x,q.y,12,13,p.light,11);
    }
    auto cap=block(x,y,.345f,.266f,z+.18f+h,z+.32f+h,p.deep,p.trim);
    edge(cap.sw,cap.se,gold);
    auto pt=project(x,y,z+.33f+h);
    ring(pt.x,pt.y,8,6,p.deep);
    ring(pt.x,pt.y-1,7,5,gold);
    diamond(pt.x,pt.y,3,p.edge);
    for(int j=0;j<3;j++) {
        int dt=(seed+cam.time+j*757)%2140;
        if(dt>1034)continue;
        int k=pt.x+int(sinf((dt+j*134)*.005f)*3)+j*3-3;
        int yy=pt.y-dt/35;
        fill(k-2,yy,6,2,mist,14-dt/75);
        fill(k-1,yy-2,3,2,mist,12-dt/87);
    }
}
void armillary(int x,int y,float z,uint32_t seed){
    block(x,y,.243f,.21f,z,z+.072f,p.deep,copper);
    auto m=project(x,y,z+.485f);
    float a=float(cam.time%9800)*.00064114f+float(seed%90);
    ring(m.x,m.y,14,14,copper);ring(m.x,m.y-1,14,14,gold);
    ring(m.x,m.y,int(4+fabsf(cosf(a))*9),13,aqua);
    ring(m.x,m.y,16,5,mist);
    diamond(m.x,m.y,5,p.accent);diamond(m.x,m.y,3,snow);
    int px=m.x+int(16*cosf(a)),py=m.y+int(5*sinf(a));
    star(px,py,6,gold);
    light(m.x,m.y,16,16,p.light,14);
}
void cog(Point at,int r,int rate,bool backward){
    int x=at.x,y=at.y;
    int h=r*3/4;
    float angle=(backward?-1:1)*float(cam.time%rate)*(6.28318f/rate);
    for(int n=0;n<10;++n){
        float a=angle+.628319f*n;
        int u=int(cosf(a)*r),v=int(sinf(a)*h);
        fill(x+u-2,y+v-2,5,6,p.edge);fill(x+u-2,y+v-2,4,4,copper);
        if(n%2)stroke(x,y,x+u,y+v,gold,23);
    }
    for(int k:{1,0,-1,-2})ring(x,y,r+k,h+k,k==0?gold:k==1?p.edge:copper);
    diamond(x,y,4,p.edge);diamond(x,y-1,3,gold);dot(x,y-1,p.deep);
}
void shard(Point bottom,int h,int radius,Color base){
    int x=bottom.x,y=bottom.y;
    Point t{x+radius/2,y-h},l{x-radius,y-h*2/3},r{x+radius,y-h*2/3};
    Point m{x,y-h/2};
    tri(hex(0xecfcff),t,l,m);tri(aqua,t,m,r);
    face(base,l,m,bottom,{x-radius+1,y-3});
    face(hex(0x5772d2),m,r,{x+radius-1,y-3},bottom);
    edge(l,t,snow);edge(t,r,aqua);edge(l,m,mist);edge(m,bottom,aqua);
}
void lantern(float x,float y,float z){
    Point b=project(x,y,z),q=project(x,y,z+.61f);
    for(int n=-2;n<=2;n++)edge(plus(b,n,0),plus(q,n,0),n==-1?copper:p.edge);
    int a=q.x,v=q.y;
    fill(a-7,v-10,15,15,p.edge);
    fill(a-5,v-8,11,12,p.light);
    fill(a-3,v-7,7,10,snow);
    fill(a-1,v-12,2,17,copper);
    fill(a-8,v-11,17,2,gold);
    fill(a-7,v+4,15,2,copper);
    for(int h=0;h<6;++h)fill(a-7+h,v-12-h,15-h*2,1,h%2?p.deep:p.stone);
    diamond(a,v-18,2,gold);
    diamond(b.x,b.y,4,p.deep);dot(b.x-1,b.y-2,gold);
}
void stairs(int x,int y,bool up){
    Color c=up?gold:aqua;
    top(plane(x,y,.47f,.48f,.012f),p.edge);
    for(int step=0;step<5;++step){
        float yy=y-.342f+.17f*step;
        float z=up?.087f*(4-step):-.035f*(4-step);
        Rect r=block(x,yy,.321f,.076f,z-.11f,z,p.deep,up?p.trim:p.stone);
        edge(r.sw,r.se,c,25);
    }
    for(int dx:{-1,1}){
        float a=x+.383f*dx;
        block(a,y,.057f,.475f,0,.148f,p.deep,copper);
        block(a,y-.338f,.072f,.069f,0,.46f,copper,gold);
    }
    Point m=project(x,y,.42f);
    int xx=m.x,yy=m.y+int(cam.time/400%2),d=up?1:-1;
    light(xx,yy,17,17,c,12);
    for(int k:{-1,1})for(int u=-2;u<=2;u++)stroke(xx+u,yy-6*d,xx+k*8+u,yy+1*d,p.edge);
    for(int k:{-1,1})for(int u=-1;u<=1;u++)stroke(xx+u,yy-6*d,xx+k*8+u,yy+1*d,c);
}
}
Point project(float x,float y,float z){
    float xx=x-4,yy=y-4;
    float u=xx*cam.cs-yy*cam.sn,v=xx*cam.sn+yy*cam.cs;
    // A pinhole camera tilted down over the tower. Elevation changes both
    // apparent size and the silhouette of each curb, step, and parapet.
    float k=1.f/(1.f-.0215f*v-.017f*z);
    return {int(240.5f+cam.shiftX+u*46.8f*k),int(242.5f+cam.shiftY+(v*35.9f-z*30.1f)*k)};
}
int parallaxX(){return int(-cam.shiftX);}
int parallaxY(){return int(-cam.shiftY);}
void begin(float fx,float fy){
    cam.time=game.now;cam.heroX=fx;cam.heroY=fy;
    cam.zone=game.bg();p=paints[cam.zone];cam.floor=game.s().floor;
    cam.focusX=fx-4;cam.focusY=fy-4;
    float yaw=.048f+.012f*cam.focusX+.005f*((cam.floor%3)-1);
    if(cam.floor%2)yaw=-yaw;
    cam.cs=cosf(yaw);cam.sn=sinf(yaw);
    cam.shiftX=-cam.focusX*3.45f;
    cam.shiftY=-cam.focusY*3.25f;
    for(int y=-1;y<=9;++y)for(int x=-1;x<=9;++x)
        cam.cells[y+1][x+1]=rain::tile(game.s(),x,y);
    cam.count=0;
    for(int y=0;y<9;y++)for(int x=0;x<9;x++){
        cam.next[y][x]=-1;
        if(!solid(x,y)||y==0||cam.count==6)continue;
        if(!solid(x,y-1)&&at(x,y-1)!=' '&&at(x,y-1)!='.')continue;
        int near=0;
        for(int k=0;k<cam.count;k++){
            float dx=x-cam.lamps[k].x,dy=y-cam.lamps[k].y;
            if(dx*dx+dy*dy<7.1f)++near;
        }
        if(near)continue;
        int index=cam.count++;
        cam.next[y][x]=index;
        float z=path(x,y-1)?.37f:.69f;
        cam.lamps[index]={x+(x<4?-.18f:.18f),y+.22f,z,
            int(randomize(game.now/108+index)%6)-2};
#ifdef ESP_PLATFORM
        const auto& src=cam.lamps[index];
        cam.sources[index]=project(src.x,src.y,src.z);
#endif
    }
}
void deck(){
    for(int y=0;y<9;y++)for(int x=0;x<9;x++){
        if(at(x,y)==' ')continue;
        if(at(x,y+1)==' '||at(x-1,y)==' '||at(x+1,y)==' ')foundation(x,y,randomize(x+y*15+cam.floor*93));
    }
    for(int y=0;y<9;y++)for(int x=0;x<9;x++){
        if(!path(x,y))continue;
        tile(x,y,randomize(x+y*15+cam.floor*93));
    }
}
// Two hinged leaves, jambs, barrel arch and a keyhole. The moving edge
// follows an arc around a fixed vertical pin in world space. Retraction
// below the walking plane keeps the open cell legible at 480 pixels.
void gate(int x,int y,int kind,int age){
    constexpr Color lit[]={hex(0xffcb39),hex(0x48c9ff),hex(0xff6a56)};
    constexpr Color dark[]={hex(0x9f4225),hex(0x273784),hex(0x941a40)};
    constexpr Color main[]={hex(0xf28f19),hex(0x2083df),hex(0xde2844)};
    float u=std::min(1.f,age/128.f);
    float sink=std::max(0.f,(age-115)/145.f);
    float high=1.f-sink*sink;
    if(high<=.01f)return;
    float co=cosf(u*u*(3-2*u)*1.57f),si=sinf(u*u*(3-2*u)*1.57f);
    Color albedo=main[kind],sun=lit[kind],shadeColor=dark[kind];
    float front=y+.228f;
    auto center=project(x,front,high*.58f);
    shade(center.x,project(x,front).y,23,5,25);
    light(center.x,center.y,28,26,sun,12);
    auto ll=project(x-.436f,front),rr=project(x+.436f,front);
    edge(ll,rr,p.deep);edge(plus(ll,0,-1),plus(rr,0,-1),gold);
    for(int side:{-1,1}){
        float hinge=x+side*.34f;
        auto leaf=[&](float r,float z){
            return project(hinge-side*.339f*r*co,front-r*.339f*si,z*high);
        };
        for(int j=0;j<4;++j){
            float l=j*.25f,r=l+.25f;
            float zl=.882f+l*(2-l)*.265f,zr=.882f+r*(2-r)*.265f;
            auto a=leaf(l,.032f),b=leaf(r,.032f),c=leaf(r,zr),d=leaf(l,zl);
            face(albedo,a,b,c,d);
            edge(a,d,shadeColor);
            edge(b,c,sun);
            edge(c,d,sun);
            edge(a,b,shadeColor);
        }
        if(high>.44f){
            for(float z:{.18f,.73f}){
                auto a=leaf(0,z),b=leaf(.42f,z);
                edge(a,b,ink);edge(plus(a,0,-1),plus(b,0,-1),copper);
                dot(b.x,b.y-1,snow);
            }
        }
        float xx=x+.383f*side;
        block(xx,front-.051f,.06f,.127f,0,high*.927f,p.deep,p.trim);
        auto pin=project(xx,front+.083f,.18f*high),cap=project(xx,front+.083f,.839f*high);
        edge(pin,cap,sun);edge(plus(pin,1,0),plus(cap,1,0),shadeColor);
        for(float h:{0.f,.78f})
            block(xx,front-.04f,.085f,.151f,h*high,(h+.132f)*high,p.deep,copper);
    }
    for(int i=0;i<12;++i){
        auto arch=[&](int j,float rad,float depth){
            float a=j*(3.141593f/12);
            return project(x+cosf(a)*rad,front+depth,high*(.88f+sinf(a)*rad));
        };
        Point a=arch(i,.443f,.045f),b=arch(i+1,.443f,.045f);
        Point c=arch(i+1,.333f,.045f),d=arch(i,.333f,.045f);
        auto s=arch(i,.443f,-.095f),t=arch(i+1,.443f,-.095f);
        face(i%2?p.trim:p.stone,a,b,t,s);
        face(i%2?sun:albedo,a,b,c,d);
        edge(a,b,p.edge);edge(c,d,shadeColor);edge(a,d,shadeColor);
        edge(s,t,p.bright);
    }
    auto k=project(x,front+.073f,high*1.279f);
    if(high>.42f){
        diamond(k.x,k.y,5,p.edge);diamond(k.x,k.y,4,sun);diamond(k.x,k.y,2,gold);
    }
    if(age<86){
        auto crest=[&](int r,Color c){
            if(kind==0){
                for(int j=-r;j<=r;++j){
                    int half=r-std::max(0,abs(j)-r/2);
                    fill(center.x-half,center.y+j,half*2+1,1,c);
                }
            }else if(kind==1)diamond(center.x,center.y,r+1,c);
            else{
                for(int j=0;j<=r;j++){
                    int a=r-j/2;
                    fill(center.x-a,center.y-r+j,a*2+1,1,c);
                    fill(center.x-a,center.y+r-j,a*2+1,1,c);
                }
            }
        };
        crest(9,ink);crest(8,copper);crest(7,gold);crest(6,shadeColor);crest(5,sun);
        diamond(center.x,center.y-1,2,ink);fill(center.x-1,center.y,3,4,ink);
        star(center.x-5,center.y-6,4,snow);
    }
    if(age>0){
        int alpha=std::max(0,28-abs(age-78)/6);
        light(center.x,center.y,32,35,sun,alpha);
        star(center.x,center.y,16,snow,alpha);
    }
}
void object(int x,int y){
    char c=at(x,y);
    if(c=='['||c==']'){stairs(x,y,c==']');return;}
    if(c!='#')return;
    unsigned v=randomize(x+y*53+cam.floor*441);
    bool low=path(x,y-1);
    float h=low?.37f:.69f;
    if(y==0)h=1.04f;
    int lamp=cam.next[y][x];
    Color tint=lit(p.cap,x,y);
    Rect base=plane(x,y,.51f,.51f,-.076f);
    Rect rim=plane(x,y,.50f,.50f,h-.12f);
    walls(base,rim,p.stone,p.deep);
    if(!solid(x,y+1)){
        edge(plus(rim.sw,0,2),plus(rim.se,0,2),p.deep);
        float dy=y+.5f;
        for(int j:{-1,1}){
            Point a=project(x+.40f*j,dy,-.04f),b=project(x+.40f*j,dy,h-.09f);
            edge(a,b,p.edge);edge(plus(a,2,0),plus(b,2,0),p.trim);
            if(!low)diamond(b.x,a.y-4,1,copper);
        }
        Point m=project(x,dy,(h-.12f)*.5f);
        if(!low){
            fill(m.x-7,m.y-3,15,7,p.deep);
            for(int i=-5;i<=5;i+=5)fill(m.x+i-1,m.y-2,3,4,cam.zone?p.light:p.trim);
        }
    }
    Rect roof=block(x,y,.502f,.506f,h-.127f,h,p.deep,tint);
    edge(roof.sw,roof.se,p.bright,19);
    Rect plate=plane(x,y,.407f,.400f,h+.01f);
    top(plate,blend(p.deep,tint,18));
    edge(plate.sw,plate.se,p.trim);
    edge(plate.nw,plate.ne,p.deep);
    edge(plate.sw,plate.nw,p.deep);
    Point center=project(x,y,h+.01f);
    if(cam.zone==0){
        const bool outer=!y || at(x,y-1)==' ';
        const bool house=(outer||(solid(x,y-1)&&(v%7)<3))&&lamp<0;
        const bool tree=!low&&lamp<0&&v%4<2&&(!house||((x+y)%3==1));
        if(tree)garden(x,y,h,v);
        else if(house)mansard(x,y,h,v);
        else if((v>>4)%4==1&&lamp<0){
            for(int k=-2;k<=2;++k){
                auto a=project(x+k*.128f,y-.30f,h+.02f);
                auto b=project(x+k*.128f,y+.30f,h+.02f);
                edge(a,b,p.deep);edge(plus(a,1,0),plus(b,1,0),p.trim);
            }
        }
        int count=(tree||house)?0:((v>>4)%4==1?1:2+v%3);
        for(int n=0;n<count;++n){
            unsigned r=randomize(v+n*101);
            float xx=x+int(r%67)*.01f-.33f,yy=y+int((r>>8)%51)*.01f-.255f;
            Point a=project(xx,yy,h+.015f);
            sprig(a.x,a.y,v+n*333,5+int((r>>18)%4));
        }
        if(v%3==0){
            int n=0;
            for(int a=0;a<11;a++){
                n+=int((v>>a)&1)*2-1;
                fill(center.x-13+n,center.y+13+a,3,2,hex(0x206457));
                if(a%3==0)diamond(center.x-12+n,center.y+15+a,2,hex(0x6abb59));
            }
        }
    }else if(cam.zone==1){
        if(!low && lamp<0 && (x*7+y+cam.floor)%3==1)boiler(x,y,h,v);
        else if(v%3==0||lamp>=0){
            for(int k=-2;k<=2;k++){
                auto a=project(x-.27f,y+k*.126f,h+.04f),b=project(x+.27f,y+k*.126f,h+.04f);
                edge(a,b,p.edge);edge(plus(a,0,1),plus(b,0,1),p.light,17);
            }
        }else cog(center,10+v%4,7200+int(v%8)*1600,v%2);
    }else {
        Rect snowcap=plane(x,y-.11f,.436f,.31f,h+.021f);
        top(snowcap,blend(p.trim,p.bright,13));
        edge(snowcap.nw,snowcap.ne,p.bright);
        if(!low&&lamp<0&&(x*7+y+cam.floor)%4==2)armillary(x,y,h,v);
        else if(v%3&&lamp<0){
            shard(plus(center,-6,1),12,5,hex(0x359aaa));
            shard(plus(center,2,3),low?16:23,6,hex(0x53cbe9));
            shard(plus(center,8,6),11,4,hex(0x6490d8));
        }else{
            ring(center.x,center.y,12,9,p.bright,19);
            for(int k:{-1,1})diamond(center.x+13*k,center.y+11,2,gold);
        }
    }
    if(lamp>=0){
        const auto& l=cam.lamps[lamp];lantern(l.x,l.y,l.z);
    }
}
actors::KeyLight cast(int x,int y,int r){
    int dx=-7,dy=3,best=112*112,energy=0;
    for(int i=0;i<cam.count;++i){
        const auto& l=cam.lamps[i];
#ifdef ESP_PLATFORM
        auto src=cam.sources[i];
#else
        auto src=project(l.x,l.y,l.z);
#endif
        int xx=x-src.x,yy=y-src.y,d=xx*xx+yy*yy;
        if(d>=best)continue;
        best=d;energy=3+(112*112-best)/1350+l.flicker/2;
        int len=std::max(1,abs(xx)+abs(yy));
        dx=xx*16/len;dy=yy*11/len;
    }
    for(int t=3;t>=1;--t){
        int width=r-2*t;
        shade(x+t*dx/3,y+t*dy/3,width,5+t,12-t);
    }
    return {energy?p.light:p.bright,energy?energy:4,dx>0};
}
void radiance(){
    for(int i=0;i<cam.count;i++){
        const auto& l=cam.lamps[i];
        Point q=project(l.x,l.y,l.z+.68f);
        int gain=game.file.gentle?0:l.flicker;
        light(q.x,q.y,49,45,p.light,14+gain);
        light(q.x,q.y,16,14,p.light,19+gain);
        light(q.x,q.y+35,20,38,p.light,6+gain/2);
        star(q.x,q.y,8,snow,19+gain);
        for(int j=1;j<6;j++){
            int d=int(randomize((cam.time/181+i)*8+j)%10)-5;
            fill(q.x+d-4,q.y+20+j*6,7+abs(d),1,p.light,10-j);
        }
    }
}
}
