#include "paint.h"
#include <cstdarg>
#include <cstring>
#include <cstdio>
#include <cmath>
#ifdef ESP_PLATFORM
#include "esp_heap_caps.h"
#endif
namespace spire::draw {
#ifdef ESP_PLATFORM
__thread Color* screen;
#else
Color* screen;
#endif
void fill(int x,int y,int w,int h,Color c,int a){
    int x0=std::max(0,x),y0=std::max(0,y),x1=std::min(480,x+w),y1=std::min(480,y+h);
    if(x1<=x0||y1<=y0||a<=0)return;
#ifdef ESP_PLATFORM
    auto* dst=screen+y0*480+x0;
    if(x1-x0==1){
        if(a==32)for(int j=y0;j<y1;++j,dst+=480)*dst=c;
        else for(int j=y0;j<y1;++j,dst+=480)*dst=blend(*dst,c,a);
        return;
    }
    if(a==32){
        for(int j=y0;j<y1;++j,dst+=480)solidSpan(dst,x1-x0,c);
        return;
    }
    // Expand the constant source once. The subtraction and the interpolation
    // are modulo 2^32, just as in blend().
    constexpr uint32_t mask=0x07e0f81f;
    uint32_t src=((uint32_t(c)*65537u)&mask)*a;
    for(int j=y0;j<y1;++j,dst+=480){
        for(int i=0;i<x1-x0;++i){
            uint32_t d=(uint32_t(dst[i])*65537u)&mask;
            uint32_t sum=(((src-d*a)>>5)+d)&mask;
            dst[i]=Color(sum|(sum>>16));
        }
    }
#else
    for(int j=y0;j<y1;j++){
        auto* p=screen+j*480+x0;
        if(a==32)std::fill_n(p,x1-x0,c);
        else for(int i=x0;i<x1;i++,p++)*p=blend(*p,c,a);
    }
#endif
}
void stroke(int x,int y,int x2,int y2,Color c,int a){
#ifdef ESP_PLATFORM
    if(y==y2){fill(std::min(x,x2),y,abs(x2-x)+1,1,c,a);return;}
    if((x<0&&x2<0)||(x>=480&&x2>=480)||(y<0&&y2<0)||(y>=480&&y2>=480))return;
#endif
    int dx=abs(x2-x),sx=x<x2?1:-1,dy=-abs(y2-y),sy=y<y2?1:-1,e=dx+dy;
    for(;;){
        dot(x,y,c,a);
        if(x==x2&&y==y2)return;
        int e2=2*e;if(e2>=dy){e+=dy;x+=sx;}if(e2<=dx){e+=dx;y+=sy;}
    }
}
void diamond(int x,int y,int r,Color c){
    for(int q=-r;q<=r;q++){int d=r-abs(q);fill(x-d,y+q,1+2*d,1,c);}
}
void star(int x,int y,int r,Color c,int alpha) {
    for(int i=1;i<=r;i++){
        int a=alpha*(r+1-i)/r;
        dot(x+i,y,c,a);dot(x-i,y,c,a);dot(x,y+i,c,a);dot(x,y-i,c,a);
    }
    dot(x,y,snow,alpha);
}
void ring(int x,int y,int rx,int ry,Color c,int a){
    if(rx<1||ry<1)return;
    int last=0;
    for(int i=0;i<=ry;++i){
        int u=int(rx*sqrtf(1.f-float(i*i)/(ry*ry))+.5f);
        if(!i)last=u;
        int n=std::max(1,last-u);
        if(i==ry)fill(x-last+1,y+i,2*last-1,1,c,a);
        if(i==ry)fill(x-last+1,y-i,2*last-1,1,c,a);
        for(int v=0;v<n;++v){
            dot(x+u+v,y+i,c,a);dot(x-u-v,y+i,c,a);
            if(i){dot(x+u+v,y-i,c,a);dot(x-u-v,y-i,c,a);}
        }
        last=u;
    }
}
void shade(int x,int y,int rx,int ry,int a){
    if(rx<=0||ry<=0)return;
    int hx=65536/(rx*rx),hy=65536/(ry*ry);
    for(int j=-ry;j<=ry;j++){
        int d=65536-j*j*hy;
        for(int i=-rx;i<=rx;i++){
            int v=(d-i*i*hx)*a>>16;
            if(v>0)dot(x+i,y+j,black,v);
        }
    }
}
void light(int x,int y,int rx,int ry,Color c,int power){
    if(rx<=0||ry<=0||power<=0)return;
    int kx=1048576/(rx*rx),ky=1048576/(ry*ry);
#ifdef ESP_PLATFORM
    // Add all three channels in parallel with a guard bit above each one.
    // The radial falloff and the saturation match the scalar renderer.
    if(power<=48){
        constexpr uint32_t mask=0x07e0f81f;
        uint32_t add[49];
        for(int i=1;i<=power;++i){
            uint32_t r=std::min(31,((c>>11)*i)>>5);
            uint32_t g=std::min(63,(((c>>5)&63)*i)>>5);
            uint32_t b=std::min(31,((c&31)*i)>>5);
            add[i]=(r<<11)|(g<<21)|b;
        }
        int lo=std::max(-rx,-x),hi=std::min(rx,479-x);
        for(int j=std::max(-ry,-y);j<=std::min(ry,479-y);++j){
            int row=1048576-j*j*ky;
            if(row<0)continue;
            int width=rx;
            if(kx>0&&rx>=24){
                int minD=int(sqrtf(65536.f/power));
                if(row<(minD<<12))continue;
                width=int(sqrtf(float(row-(minD<<12))/kx))+1;
            }
            auto* line=screen+(y+j)*480;
            for(int i=std::max(lo,-width);i<=std::min(hi,width);++i){
                int d=(row-i*i*kx)>>12;
                if(d<1)continue;
                int a=d*d*power>>16;
                if(!a)continue;
                Color& pixel=line[x+i];
                uint32_t sum=((uint32_t(pixel)*65537u)&mask)+add[a];
                uint32_t carry=sum&0x08010020u;
                sum|=(carry>>5)*31u|((carry&0x08000000u)>>6);
                sum&=mask;
                pixel=Color(sum|(sum>>16));
            }
        }
        return;
    }
#endif
    for(int j=std::max(-ry,-y);j<=std::min(ry,479-y);++j){
        int row=1048576-j*j*ky;
        for(int i=std::max(-rx,-x);i<=std::min(rx,479-x);++i){
            int d=(row-i*i*kx)>>12;
            if(d<1)continue;
            int a=(d*d*power)>>16;
            if(!a)continue;
            auto& p=screen[(y+j)*480+x+i];
            int r=(p>>11)+(((c>>11)*a)>>5),g=((p>>5)&63)+((((c>>5)&63)*a)>>5),b=(p&31)+(((c&31)*a)>>5);
            p=(std::min(r,31)<<11)|(std::min(g,63)<<5)|std::min(b,31);
        }
    }
}
void panel(int x,int y,int w,int h,bool selected,int alpha){
    const bool sheet=h>100;
    const int cut=sheet?9:4;
    Color rim=selected?silk:sheet?hex(0xc49e69):hex(0x476374);
    Color hi=selected?hex(0x246365):sheet?hex(0x15354b):hex(0x19384d);
    Color lo=selected?hex(0x103e4d):sheet?hex(0x081628):indigo;
    for(int i=0;i<h;i++){
        int d=std::min(i,h-i-1),off=std::max(0,cut-d);
        int n=w-2*off;
        if(!d){fill(x+off,y+i,n,1,rim);continue;}
        fill(x+off,y+i,n,1,blend(hi,lo,i*32/h),alpha);
        dot(x+off,y+i,rim);dot(x+w-1-off,y+i,rim);
        if(i==1)fill(x+off+1,y+i,n-2,1,selected?jade:slate,6);
    }
    if(sheet){
        for(int u:{-1,1})for(int v:{-1,1}){
            int px=u>0?x+5:x+w-6,py=v>0?y+5:y+h-6;
            stroke(px+u*21,py,px+u*7,py,silk,20);
            stroke(px,py+v*21,px,py+v*7,silk,20);
            stroke(px+u*7,py,px,py+v*7,silk,20);
            diamond(px+4*u,py+4*v,3,silk);diamond(px+4*u,py+4*v,1,indigo);
        }
    }
}
void warning(int x,int y){
    // A bright ink outline and a paper-white exclamation stay legible
    // on both the moonlit paving and the brass furnace floor.
    diamond(x,y,10,black);diamond(x,y,9,hex(0xffad83));
    diamond(x,y,8,cinnabar);diamond(x,y,7,hex(0xb71933));
    fill(x-1,y-5,3,6,porcelain);fill(x-1,y+2,3,2,porcelain);
}
void portrait(int id,int x,int y,int size){
    panel(x-5,y-5,size+10,size+10);
    int px=x+size/2,py=y+size-2;
    light(px,py-size/2,size/2,size/2,id==2?aqua:gold,10);
    shade(px,py,size/3,6);
    actors::npc(screen,px,py,id==2,game.now,2);
}
const char* fmt(const char* f,...){
    static char buf[8][168];static unsigned index;
    char* s=buf[++index%8];
    va_list ap;va_start(ap,f);vsnprintf(s,168,tr(f),ap);va_end(ap);return s;
}
namespace {
int letter(const char*& s){
    int v=uint8_t(*s++);
    if(v<128)return v;
    int n=v<224?1:v<240?2:3;v&=127>>(n+1);
    while(n--&&*s)v=(v<<6)|(uint8_t(*s++)&63);
    return v;
}
struct Face{
    const uint8_t* data;
    int cell,n,step;
    explicit Face(int id) {
        data=asset(id==3?20:21+id);
        cell=data[2];n=data[0]+data[1]*256;step=4+cell*cell/2;data+=4;
    }
    const uint8_t* glyph(int code)const{
        int a=0,b=n-1;
        while(a<=b){
            int m=(a+b)/2;auto* p=data+m*step;
            int c=p[0]+p[1]*256;
            if(code==c)return p;
            if(code<c)b=m-1;else a=m+1;
        }
        return n>31 ? data+31*step : data;
    }
    void paint(const uint8_t* g,int x,int y,Color c,bool shadow)const{
        int ox=x+(int(g[2])-cell)/2;
        auto* a=g+4;
        for(int j=0;j<cell;j++)for(int i=0;i<cell;i++){
            int at=j*cell+i,v=(at&1)?a[at/2]&15:a[at/2]>>4;
            if(!v)continue;
            if(shadow)dot(ox+i+1,y+j+1,black,v+6);
            dot(ox+i,y+j,c,v==15?32:v*2);
        }
    }
};
}
int width(const char* s,int sz){
    s=tr(s);
    Face f(sz);int w=0;
    while(*s)w+=f.glyph(letter(s))[2];
    return w;
}
void text(int x,int y,const char* s,Color c,int sz,int align,bool shadow){
    s=tr(s);
    Face f(sz);
    if(sz!=3)--y;
    if(align)x-=width(s,sz)/(align==1?2:1);
    while(*s){
        auto* glyph=f.glyph(letter(s));f.paint(glyph,x,y-f.cell/2,c,shadow);x+=glyph[2];
    }
}
void fit(int x,int y,const char* s,int maxWidth,Color c,int sz,int align){
    while(sz>0&&width(s,sz)>maxWidth)--sz;
    text(x,y,s,c,sz,align);
}
void heading(int x,int y,const char* label,Color c){
    label=tr(label);
    Face f(2);
    int gap=game.file.language==Language::English?0:2;
    int w=0;
    for(const char* p=label;*p;)w+=f.glyph(letter(p))[2]+gap;
    x-=(w-gap)/2;
    while(*label){
        auto* glyph=f.glyph(letter(label));
        f.paint(glyph,x,y-f.cell/2-1,c,true);
        x+=glyph[2]+gap;
    }
}
void numeral(int x,int y,int value,Color color){
    // Tabular figures, anchored at the left. Thicken hairlines by a
    // fraction of a pixel using the preceding sample of the glyph.
    Face f(2);
    const char* p=fmt("%d",value);
    while(*p){
        auto* glyph=f.glyph(*p++);
        int left=x+(14-f.cell)/2;
        for(int j=0;j<f.cell;++j){
            int last=0;
            for(int i=0;i<f.cell;++i){
                int at=j*f.cell+i,byte=glyph[4+at/2];
                int v=(at&1)?byte&15:byte>>4;
                int alpha=std::min(32,(v*32+last*11+7)/15);
                if(alpha)dot(left+i,y+j-f.cell/2-1,color,alpha);
                last=v;
            }
        }
        x+=14;
    }
}
namespace {
template<class Draw> void titleLayers(Draw draw){
    for(int j=-2;j<=3;++j)for(int k=-2;k<=2;k+=2)draw(k,j,black);
    draw(0,2,copper);
    draw(0,0,gold);
    draw(-1,-1,snow);
}
#ifdef ESP_PLATFORM
// Compile the 21 passes over the large title glyphs into a sparse list.
// Only a fully opaque sample discards the layers under it. Antialiased
// edges retain their original sequence of blends against the moving dial.
struct TitleInk {
    struct Mark { uint16_t offset; Color color; uint8_t alpha; };
    Mark* marks=nullptr;
    int count=0,left=0,top=0;
    explicit TitleInk(const char* s){
        Face font(3);
        int w=width(s,3),stride=w+16,rows=font.cell+12;
        if(stride>288||rows>128)return;
        left=w/2+8;top=font.cell/2+6;
        constexpr int caps=MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT;
        auto* mask=static_cast<uint8_t*>(heap_caps_calloc(rows,stride,caps));
        if(!mask)return;
        int pen=8;
        bool valid=true;
        while(*s&&valid){
            const uint8_t* g=font.glyph(letter(s));
            int origin=pen+(int(g[2])-font.cell)/2;
            for(int j=0;j<font.cell;++j)for(int i=0;i<font.cell;++i){
                int at=j*font.cell+i;
                int v=(at&1)?g[4+at/2]&15:g[4+at/2]>>4;
                if(!v)continue;
                if(origin+i<4||origin+i>=stride-4){valid=false;break;}
                auto& a=mask[(j+6)*stride+origin+i];
                if(a){valid=false;break;}
                a=v==15?32:v*2;
            }
            pen+=g[2];
        }
        int capacity=2*stride*rows;
        if(valid)marks=static_cast<Mark*>(heap_caps_malloc(capacity*sizeof(Mark),caps));
        if(marks)for(int j=3;j<rows-2&&valid;++j)for(int i=2;i<stride-2;++i){
            int start=count;
            titleLayers([&](int dx,int dy,Color c){
                uint8_t a=mask[(j-dy)*stride+i-dx];
                if(!a)return;
                if(a==32)count=start;
                if(count>start&&marks[start].alpha==32){
                    marks[start].color=blend(marks[start].color,c,a);
                }else if(count<capacity){
                    marks[count++]={uint16_t(j*480+i),c,a};
                }else valid=false;
            });
        }
        heap_caps_free(mask);
        if(!valid&&marks){heap_caps_free(marks);marks=nullptr;}
    }
};
#endif
}
void titleText(int x,int y,const char* label){
    label=tr(label);
#ifdef ESP_PLATFORM
    // A cached title belongs to one writing system. Build each only on demand.
    const auto& ink=[&]() -> const TitleInk& {
        if(game.file.language==Language::English){static const TitleInk en(label);return en;}
        if(game.file.language==Language::Japanese){static const TitleInk ja(label);return ja;}
        static const TitleInk zh(label);return zh;
    }();
    if(ink.marks){
        auto* base=screen+(y-ink.top)*480+x-ink.left;
        for(int i=0;i<ink.count;++i){
            const auto& m=ink.marks[i];
            auto& pixel=base[m.offset];
            pixel=m.alpha==32?m.color:blend(pixel,m.color,m.alpha);
        }
        return;
    }
#endif
    titleLayers([&](int dx,int dy,Color c){text(x+dx,y+dy,label,c,3,1,false);});
}
namespace {
// Break Latin text between words. Keep punctuation with its last CJK character.
// Layout and painting share the same advances, including explicit line breaks.
const char* lineEnd(const Face& face,const char* s,int w){
    int used=0;
    const char* space=nullptr;
    for(const char* p=s;*p;){
        const char* start=p;
        int cp=letter(p);
        if(cp=='\n')return start;
        if(cp==' ')space=start;
        used+=face.glyph(cp)[2];
        if(used>w && start>s){
            if(game.file.language==Language::English && space && space>s)return space;
            return start;
        }
        if(start!=s&&*p){
            const char* q=p;
            int next=letter(q);
            if((next==U'，'||next==U'。'||next==U'？'||next==U'！'||next==U'、'||next==U'」')&&
               used+face.glyph(next)[2]>w)return start;
        }
    }
    return s+std::strlen(s);
}
const char* following(const char* p){
    if(*p=='\n')return p+1;
    while(*p==' ')++p;
    return p;
}
}
void para(int x,int y,const char* s,int w,Color c,int sz,int dy,int bottom){
    s=tr(s);
    for(;;){
        Face f(sz);
        int rows=0;
        for(const char* p=s;*p;++rows)p=following(lineEnd(f,p,w));
        int step=rows>1?std::min(dy,(bottom-y)/(rows-1)):dy;
        if(step<f.cell&&sz>0){--sz;continue;}
        while(*s){
            const char* stop=lineEnd(f,s,w);
            int u=0;
            while(s<stop){
                auto* g=f.glyph(letter(s));
                f.paint(g,x+u,y-f.cell/2,c,false);u+=g[2];
            }
            s=following(stop);
            y+=step;
        }
        return;
    }
}
void button(int x,int y,int w,int h,const char* label,bool on){
    panel(x,y,w,h,on,on?32:30);
    int cy=y+h/2;
    if(w>=150 && width(label,2)+60<=w)heading(x+w/2,cy,label,on?porcelain:mist);
    else fit(x+w/2,cy,label,w-(on?44:10),on?porcelain:mist,1,1);
    if(on){
        for(int u:{x+15,x+w-16}){
            diamond(u,cy,4,silk);diamond(u,cy,2,indigo);dot(u,cy,jade);
        }
        star(x+w-20,y,6,silk);
    }
}
void bubble(int x,int y,const char* label,Color color) {
    int w=width(label,0)+34;
    x=std::clamp(x,w/2+4,476-w/2);
    panel(x-w/2,y-15,w,30,false,31);
    mid(x,y,label,color,0);
}
}
