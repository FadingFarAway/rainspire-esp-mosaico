#include "paint.h"
#include <cmath>
#include "terrace.h"
#include "stage.h"
namespace spire::draw {
namespace {
using actors::Pose;
using actors::Dir;
Game& g=game;
uint32_t noise(uint32_t n){
    n=n*747796405u+2891336453u;
    unsigned v=((n>>((n>>28)+4))^n)*277803737u;
    return (v>>22)^v;
}
int wave(uint32_t t,int period,int size){
    int a=t%period;
    return size-abs(period/2-a)*size*4/period;
}
constexpr Color amber=hex(0xffac3c),ice=hex(0x67f8ff);
void beams(bool small) {
    int delta=wave(g.now,13300,28),w=small?39:66;
    Color ray=g.scenery()==1?gold:hex(0xc2f5ff);
    for(int j=small?34:0;j<(small?414:403);++j) {
        int x=372+delta-(j*7)/10;
        int a=(small?4:6)*(430-j)/400;
        if(a<1)continue;
        int d=w+j/18;
#ifdef ESP_PLATFORM
        // A shaft has only a few constant-opacity bands on each side.
        int end=d;
        for(int b=1;b<=a;++b){
            int start=d-(d*b+a)/(a+1);
            if(b>1){
                fill(x-end,j,end-start,1,ray,b-1);
                fill(x+start+1,j,end-start,1,ray,b-1);
            }
            end=start;
        }
        fill(x-end,j,end,1,ray,a);
        fill(x+1,j,end,1,ray,a);
        dot(x,j,ray,a+1);
#else
        for(int i=-d;i<d;i++){
            int b=(a+1)*(d-abs(i))/d;
            if(b>0)dot(x+i,j,ray,b);
        }
#endif
        fill(x+d+6,j,6+j/64,1,ray,a/2);
        fill(x-d-14,j,2+j/106,1,ray,a/2);
    }
}
void courier(int x,int y,Dir d,Pose p,uint32_t ms,int zoom=1) {
    const int* w=g.bag().worn;
    actors::dressed(screen,x,y,d,p,ms,zoom,w[0],w[1],w[2]);
}
void player(int x,int y,bool moving,uint32_t clock) {
    int a=wave(g.now,1850,3);
    actors::Illuminate lit(terrace::cast(x,y,20));
    shade(x-3,y+2,24,7);
    ring(x,y,19+a,6,hex(0xffb237),29);
    ring(x,y,17+a,5,snow,24);
    light(x-6,y-10,40,28,amber,9);
    bool stride=moving && (g.change<2 || g.moveAge()>=63);
    courier(x,y,g.facing,stride?Pose::Walk:Pose::Idle,clock);
    int pulse=wave(g.now,1270,2);
    // Sunlit brass, with a companion reflection on the wet stone.
    light(x-10,y-39,21,11,g.bg()==2?ice:gold,5+pulse);
    for(int h=2;h<=8;h++){
        for(int i=-11;i<=11;i++){
            int src=(y-3*h-1)*480+x+i;
            dot(x+i+wave(g.now+h*101,611,1),y+h,screen[src],9-h);
        }
    }
    if(g.moved&&g.change&&g.moveAge()<502){
        int t=g.moveAge();
        for(int n=0;n<11;n++){
            int xx=x+int(cosf(n*3.6f)*(8+t*.047f)),yy=y-14+int(sinf(n*3.6f)*18)-t/19;
            star(xx,yy,2+(n%4),g.change==1?gold:aqua,31-t*31/502);
        }
    }
}
void actorCell(char c,int x,int y,int k) {
    uint32_t t=g.now+uint32_t(k)*237;
    if(rain::isEnemy(c)){
        actors::Illuminate lit(terrace::cast(x,y,16));
        shade(x-2,y+1,c>='8'?25:21,7);
        if(c=='5'||c>='8')light(x,y-15,31,27,c=='9'?red:gold,8);
        actors::enemy(screen,x,y,c-'0',Dir::Down,Pose::Idle,t);
        if(c>='8')star(x+16,y-44,6,red);
    }else if(c=='!'||c=='@'){
        actors::Illuminate lit(terrace::cast(x,y,16));
        shade(x,y,20,7);
        actors::npc(screen,x,y,c=='@',t);
        int px=x+14,py=y-45+wave(t,1470,2);
        diamond(px,py,9,black);diamond(px,py,8,c=='!'?gold:aqua);
        mid(px,py,c=='!'?"!":"$",black,0);
    }else if(c=='['||c==']')return;
    else if(c!=' '&&c!='.'&&c!='#'){
        bool door=c=='*';
        Color glow=c=='r'||c=='R'||c=='a'||c=='P'?red:c=='d'||c=='b'||c=='B'||c=='p'?ice:gold;
        int offset=door?0:3+wave(t,1674,2);
        shade(x-2,y+2,door?24:17,6);
        light(x,y-16,door?30:23,24,glow,13);
        actors::item(screen,x,y-offset,c);
        if(!door&&t%1940<610)star(x+9,y-offset-23,6,glow,31-abs(int(t%1940)-305)/10);
    }
}
}
void weather(int type,bool stage){
    const auto climate=g.climate();
    const int power=climate.strength,wind=climate.wind;
    const bool gentle=g.file.gentle;
    const uint32_t t=gentle?g.now/2:g.now;
    if(!gentle)beams(stage);
    if(type==1){
        if(climate.lightning&&!gentle){
            int flash=6-abs(int(t%15600u)-10764)/37;
            if(flash>0)fill(0,0,480,480,hex(0xd0e4ff),flash);
        }
        if(stage){
            int impacts=power/(gentle?9:3);
            for(int k=1;k<=impacts;k++){
                auto z=noise(k+40);
                int u=(t+z)%1037;
                if(u>424)continue;
                int x=(z>>15)%9,y=(z>>6)%9;
                char c=rain::tile(g.s(),x,y);
                if(c!='.'&&c!='#')continue;
                auto pt=terrace::project(x,y,c=='#'?.50f:0.f);
                int px=pt.x+int(z%27)-13,py=pt.y+int(z%15)-7;
                ring(px,py,u/34+1,u/96+1,ice,17-u/26);
                if(power>62&&u<150){
                    int h=wave(u,150,3)+3;
                    dot(px-u/30,py-h,snow,17);
                    dot(px+u/24,py-h/2,mist,19);
                }
            }
        }
    }
    // Integrate three depth planes in thousandths of a pixel. Multiplying
    // absolute uptime by a changing wind speed would teleport the particles.
    static uint32_t last=0;
    static int dx[3]{},dy[3]{};
    int dt=int(std::min<uint32_t>(100,g.now-last));
    last=g.now;
    for(int i=0;i<3;++i){
        int vx=wind*(type==1?4+i:type==4?3+2*i:1+i);
        int vy=type==1?260+110*i+power*2:type==3?24+14*i+power/3:
               type==4?6+i*3:-(20+10*i);
        dx[i]=(dx[i]+544000+dt*vx/(gentle?2:1))%544000;
        dy[i]=(dy[i]+544000+dt*vy/(gentle?2:1))%544000;
    }
    int count=type==1?power*2:type==3?power*3/2:type==4?power*3/4:
              type==2?power:37;
    if(gentle)count/=3;
    for(int k=0;k<count;k++){
        uint32_t z=noise(k+137);
        int plane=k%3;
        int x=int(z%544)+dx[plane]/1000,y=int((z>>12)%544)+dy[plane]/1000;
        if(type!=1)x+=wave(t+z,3630,14);
        if(type==4)y+=wave(t+z,2400,10);
        x=(x+544)%544-32;
        y=(y+544)%544-32;
        int a=stage?5:8;
        if(type==1){
            int n=4+plane*3+power/14;
            int slant=wind*(4+plane)*n/(260+110*plane+power*2);
            stroke(x,y,x+slant,y+n,mist,a+plane*2);
            if(plane==2)dot(x+slant,y+n,snow,18);
        }else if(type==4){
            // Tapered streamlines with occasional tumbling leaves.
            int d=wind<0?-1:1;
            int len=3+plane*2+power/16,bend=wave(t+z,2400,2);
            stroke(x-d*len,y-bend,x,y,mist,a-2);
            stroke(x,y,x+d*len,y+bend,mist,a+plane*2);
            if(k%5==0){
                int tilt=wave(t+z,850,2);
                stroke(x-2,y-tilt,x+2,y+tilt,gold,22);
                dot(x,y+1,copper,26);
            }
        }else{
            int alpha=15+wave(t+z,2430,10);
            Color c=type==2?amber:type==3?snow:gold;
            if(type==3&&plane==2){
                stroke(x-1,y,x+1,y,mist,alpha);
                stroke(x,y-1,x,y+1,snow,alpha);
            }else{
                if(plane==2)light(x,y,5,5,c,alpha/2);
                dot(x,y,c,alpha);
            }
            if(k%14==0)star(x,y,type==3?3:5,c,alpha);
        }
    }
}
void world(){
    State& s=g.s();
    bool moving=g.moved && g.moveAge()<171;
    float fx=s.x,fy=s.y;
    if(moving){
        int delay=g.change>=2?63:0;
        float u=std::max(0,g.moveAge()-delay)/float(171-delay);
        u=u*u*(3-2*u);fx+=(g.prevX-s.x)*(1-u);fy+=(g.prevY-s.y)*(1-u);
    }
    terrace::begin(fx,fy);
#ifdef ESP_PLATFORM
    backdrop(g.bg(),g.now,terrace::parallaxX(),terrace::parallaxY(),0);
#else
    sky(g.bg(),g.now,terrace::parallaxX(),terrace::parallaxY());
    fill(0,41,480,392,black,11);
#endif
    terrace::deck();
    auto here=terrace::project(fx,fy);
    g.footX=here.x;g.footY=here.y;
    int row=std::clamp(int(fy+.5f),0,8);
    for(int j=0;j<9;j++){
        for(int i=0;i<9;i++){
            char c=rain::tile(s,i,j);
            if(c=='Y'||c=='B'||c=='R'){
                terrace::gate(i,j,rain::keyIndex(c),0);continue;
            }
            if(i==s.x && j==s.y && g.moved && g.change>=2 && g.moveAge()<260)
                terrace::gate(i,j,g.change-2,g.moveAge());
            if(c==' '||c=='.')continue;
            if(i==s.x && j==s.y && (c=='['||c==']'))continue;
            if(c=='#'||c=='['||c==']'){terrace::object(i,j);continue;}
            auto pt=terrace::project(i,j);
            bool close=j<8 && rain::tile(s,i,j+1)=='#';
            actorCell(c,pt.x,pt.y+(close?4:10),9*j+i);
        }
        if(j==row)player(here.x,here.y+6,moving,moving?g.moveAge()*2:g.now);
    }
    terrace::radiance();
    weather(g.weather(),true);
}
namespace {
// Accelerate into the hit, hold the contact position through the first
// recoil frames and return to guard. A missed frame never changes damage.
int lunge(int ms,int range){
    if(ms<0||ms>=320)return 0;
    if(ms<52)return -(ms*11/52);
    if(ms<145){
        float u=float(ms-52)/93;
        return int((range+11)*u*u*(3.f-2.f*u))-11;
    }
    if(ms<=177)return range;
    float u=float(320-ms)/143;
    return int(range*u*u*(3.f-2.f*u));
}
void bladeTrail(int x,int y,int dt,bool riposte,Color color) {
    if(dt<0||dt>=147)return;
    int sign=riposte?-1:1;
    int alpha=30-dt/5;
    int half=22+dt/2;
    for(int k=-4;k<=4;++k){
        int a=alpha*(5-abs(k))/5;
        stroke(x-half,y-sign*half/2+k,x+half,y+sign*half/2+k,k?color:snow,a);
    }
    star(x,y,31-dt/5,snow,alpha);
}
}
void duel(){
    bool fight=g.page==Page::Clash;
    auto& s=g.s();auto& e=rain::enemy(g.foe);
    auto f=rain::preview(s,g.foe);
    int t=fight?g.age():-1;
    bool combo=f.rounds>1&&!g.file.fast;
    int a=combo&&t>=670? t-670:t, b=combo?t-340:-1;
    int impact=combo?(t>=815?815:t>=485?485:145):145;
    int dt=t-impact;
    int left=100,right=377,feet=366;
    int cam=wave(g.now,13700,9)+(fight?wave(t,650,7):0);
#ifdef ESP_PLATFORM
    backdrop(g.bg(),g.now,cam,0,feet);
#else
    sky(g.bg(),g.now,cam,0,feet);
    stage(g.bg(),feet,g.now,cam);
#endif
    weather(g.weather());
    left+=lunge(a,139);right-=lunge(b,159);
    if(dt>=0&&dt<159){
        int kick=(159-dt)*std::min(dt,40)/265;
        if(impact==485)left-=kick;else right+=kick;
    }
    int shake=dt>=0&&dt<110&&!g.file.gentle?wave(dt,39,5):0;
    left+=shake;right+=shake;
    const bool visible=!fight||t<(combo?973:366);
    shade(left,feet+1,74,15);
    if(visible)shade(right,feet+1,76,16);
    Pose h=Pose::Idle,m=Pose::Idle;
    unsigned ht=g.now,mt=g.now;
    if(t>=0){
        if(a<320){h=t>=670?Pose::Riposte:Pose::Slash;ht=a;}
        if(b>=0 && b<320){m=Pose::Slash;mt=b;}
        if(dt>=0&&dt<175){
            if(impact==485 && f.damage>0){h=Pose::Hit;ht=dt;}
            if(impact!=485){m=Pose::Hit;mt=dt;}
        }
        if(combo&&t>=990)h=Pose::Cheer;
    }
    light(left-16,feet-87,87,113,amber,9);
    light(right+23,feet-69,90,105,ice,10);
    Color key=g.bg()==2?ice:amber;
    int edgePower=9+wave(g.now,1132,2);
    if(visible){
        actors::Illuminate lit({key,edgePower,false});
        actors::enemy(screen,right,feet,g.foe-'0',Dir::Left,m,mt,3);
    }
    {
        actors::Illuminate lit({key,edgePower,true});
        courier(left,feet,Dir::Right,h,ht,3);
    }
    // Stretched, gently broken reflections in the shallow water or polished brass.
    for(int j=1;j<=35;++j){
        int offset=wave(g.now+113*j,772,3);
        for(int x=10;x<470;++x){
            dot(x+offset,feet+j,screen[(feet-j*3)*480+x],12-j/3);
        }
    }
    if(dt>=0 && dt<293){
        bool counter=impact==485;
        int hx=counter?left+51:right-43;
        if(!g.file.gentle){
            light(hx,274,92,91,counter?red:gold,std::max(0,42-dt/4));
            if(dt<67)fill(0,0,480,480,snow,10-dt/7);
            bladeTrail(hx,280,dt,counter||impact==815,counter?red:g.bag().worn[0]==2?ice:gold);
        }
        for(int k=0;k<28;k++){
            float angle=k*3.51f;
            int v=11+dt*(k%4+1)/8;
            int x=hx+int(cosf(angle)*v),y=268+int(sinf(angle)*v)+dt*dt/1600;
            star(x,y,3+k%6,k%2?gold:snow,29-dt/11);
        }
        const int first=(s.atk-e.def)*(f.rounds/2);
        int cost=counter?f.damage:!combo?e.hp:impact==145?first:e.hp-first;
        bubble(counter?left:right,202-dt/6,cost?fmt("-%d",cost):"格挡",counter?red:gold);
    }
    panel(12,12,456,84);
    text(30,39,"阿澄",gold,2);
    text(450,39,e.name,red,2,2);
    mid(240,37,"交 锋",mist,0);
    text(31,72,fmt("体 %d   攻 %d   防 %d",s.hp,s.atk,s.def),snow,0);
    text(449,72,fmt("体 %d   攻 %d   防 %d",e.hp,e.atk,e.def),snow,0,2);
    if(!fight){
        bubble(240,127,f.damage<0?"攻击不足，无法破防":fmt("%d 回合    损失 %d 体力    +%d 金币",f.rounds,f.damage,e.gold),f.win?gold:red);
        button(18,409,175,53,"撤 退",g.choice==1);
        button(210,409,251,53,f.win?"迎 战":"返回整备",g.choice==0);
    }else bubble(240,434,combo?"连 击":"破 阵");
}
}
