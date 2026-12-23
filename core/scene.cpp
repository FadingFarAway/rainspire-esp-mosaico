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
        const bool unsafe=!rain::preview(g.s(),c).win;
        actors::Illuminate lit(unsafe?actors::KeyLight{hex(0xff1510),32,true}:terrace::cast(x,y,16));
        shade(x-2,y+1,c>='8'?25:21,7);
        if(unsafe){
            ring(x,y,18,5,ruby);ring(x,y-1,18,5,cinnabar);
        }else if(c=='5'||c>='8')light(x,y-15,31,27,gold,8);
        actors::enemy(screen,x,y,c-'0',Dir::Down,Pose::Idle,t);
        if(unsafe)warning(x+13,y-29);
        else if(c>='8')star(x+16,y-44,6,gold);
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
constexpr int floorY=366;
struct Fighter {
    int x,y;
    Pose pose;
    unsigned ms;

    void draw(bool hero,int scale=3)const{
        if(hero)courier(x,y,Dir::Right,pose,ms,scale);
        else actors::enemy(screen,x,y,g.foe-'0',Dir::Left,pose,ms,scale);
    }
};
// Timings match the three audio/haptic cues. Sample by elapsed time rather
// than stepping animation state, including on slow displays and after a skip.
struct Stroke {
    int ms,dt;
    bool counter,rising,finish,guard;
    Color tint;

    Stroke(int t,bool combo,bool blocked){
        counter=combo&&t>=340&&t<670;
        rising=combo&&t>=670;
        finish=rising||!combo;
        guard=counter&&blocked;
        ms=t-(rising?670:counter?340:0);
        dt=ms-145;
        tint=guard?jade:counter?hex(0xff6244):rising?ice:
             g.bag().worn[0]==2?hex(0x8dabff):amber;
    }
};
int ease(int a,int b,int t,int n){
    if(t<=0)return a;
    if(t>=n)return b;
    float u=float(t)/n;
    return a+int((b-a)*u*u*(3-2*u));
}
int jump(int t,int span,int height){
    return t>0&&t<span?4*height*t*(span-t)/(span*span):0;
}
// A low draw, an explosive step, a held point of contact, then a
// different release for the descending cut, counter and rising cut.
Fighter attack(const Stroke& s,int ms){
    const bool foe=s.counter;
    int home=foe?377:100,draw=foe?391:83;
    int reach=g.foe>='6'?245:222;
    int hit=foe?(s.guard?262:reach):s.rising?224:238;
    int lift=foe?16:s.rising?43:17;
    int x=ease(home,draw,ms,59),y=floorY+jump(ms,86,5);
    int hold=s.finish?194:181;
    int recovery=ms-hold;
    Pose pose=s.rising?Pose::Riposte:Pose::Slash;
    int frame=ms<32?0:ms<91?1:ms<126?2:3;
    if(ms>59){
        x=ease(draw,hit,ms-59,86);
        y-=s.rising?ease(0,lift,ms-70,75):jump(std::min(ms,145)-59,140,lift);
    }
    if(recovery>0){
        frame=4+std::min(3,recovery/33);
        int settle=foe?347:s.finish?225:137;
        if(s.finish){
            x+=ease(0,33,recovery,58)-ease(0,hit+33-settle,recovery-58,123);
            y=ease(y,floorY,recovery,171)-jump(recovery,171,s.rising?44:14);
        }else{
            x=ease(x,settle,recovery,140);
            y=ease(y,floorY,recovery,137)-jump(recovery,137,15);
        }
        if(recovery>=150){pose=Pose::Idle;frame=0;}
    }
    return {x,y,pose,unsigned(frame*40)};
}
Fighter receive(const Stroke& s,int loss){
    int x=s.counter?137:s.rising?347:377;
    int y=floorY;
    int age=s.dt;
    if(age<0)return {x,y,Pose::Idle,g.now};
    int delay=s.finish?47:32,flight=age-delay;
    int push=s.guard?8:s.counter?43:s.rising?52:25;
    int kick=ease(0,push,flight,61);
    x+=s.counter?-kick:kick;
    if(!s.finish){
        int settle=s.counter?100:377;
        x=ease(x,settle,flight-61,80);
    }
    y-=jump(flight,s.finish?212:129,s.guard?0:s.finish?44:14);
    if((!s.finish&&age>=180)||!loss)return {x,y,Pose::Idle,g.now};
    // The palette has two white hit frames. Keep one crisp contact in
    // full effects and always use the ordinary palette in gentle mode.
    int poseTime=age<delay&&!g.file.gentle?0:flight<55?67:flight<97?160:210;
    return {x,y,Pose::Hit,unsigned(poseTime)};
}
// Reuse the space covered by the opaque battle header for a 1x stencil.
// The sprite atlas extends from -62 to +21 rows about the feet. No extra
// framebuffer, persistent history or per-frame allocation is needed.
void imprint(Fighter p,bool hero,Color tint,int alpha,int scatter=0){
    if(alpha<=0)return;
    constexpr int cx=240,cy=75;
    fill(cx-64,cy-63,128,86,0);
    Fighter{cx,cy,p.pose,p.ms}.draw(hero,1);
    for(int v=-63;v<23;++v){
        int y=p.y+3*v;
        const Color* row=screen+(cy+v)*480+cx;
        for(int u=-64;u<64;++u){
            if(!row[u])continue;
            int x=p.x+3*u;
            if(scatter){
                auto z=noise((u+64)/3+((v+63)/3)*49);
                int d=scatter-int(z%72);
                if(d>62)continue;
                if(d>0){
                    int travel=g.file.gentle?d/3:d;
                    x+=travel*int((z>>8)%26)/22;
                    y-=travel*int((z>>16)%46)/27;
                    fill(x,y,3,3,g.file.gentle?row[u]:d<14?porcelain:tint,(62-d)/2);
                    continue;
                }
                fill(x,y,3,3,row[u]);
            }else{
                Color col=blend(row[u],tint,17);
                fill(x,y,3,2,col,alpha);
            }
        }
    }
}
void sweep(const Stroke& s,int x,int y){
    int age=s.dt;
    if(age< -23||age>=139||s.guard)return;
    int flow=s.rising?-1:1;
    int length=s.finish?152:114;
    int origin=s.rising?-length:s.counter?-67:-43;
    int head=ease(origin,0,age+23,23)+ease(0,length,age,51);
    int tail=ease(origin,length,age-38,106);
    int alpha=std::min(32,(139-age)/3);
    if(g.file.gentle)alpha/=2;
    // One tapered, curved blade of light. Its white edge leads the body
    // of the stroke while a broken hairline peels away from the tip.
    for(int i=tail;i<head;++i){
        int a=x+(s.counter?-i:i);
        int b=y+flow*(i*3/5+(i*i)/(length*3));
        int w=1+(s.finish?11:7)*(length*length-i*i)/(length*length);
        int c=alpha*std::min({16,head-i,i-tail})/16;
        fill(a,b-w,1,w*2+1,s.tint,c/3);
        fill(a,b-w/2,1,w+1,s.tint,c);
        fill(a,b+flow*w/4-1,1,w/4+1,porcelain,c);
        if((i+length)%67>12)dot(a,b-flow*(w+6),s.tint,c);
    }
}
void fragments(int x,int y,int t,Color c,bool landing,int count){
    if(t<0||t>=220)return;
    if(g.file.gentle)count/=3;
    int alpha=std::min(31,(220-t)/4);
    for(int i=0;i<count;++i){
        auto z=noise(i+59);
        int dx=(int(z%117)-58),dy=int(z>>8)%85-53;
        if(landing)dy=-8-int(z%28);
        int u=x+dx*(t+9)/93,v=y+dy*(t+9)/91+t*t/688;
        if(v>floorY+6)continue;
        int n=landing?13:23;
        Color col=i%3?c:porcelain;
        stroke(u-dx*n/92,v-dy*n/92,u,v,col,alpha);
        if((i%4)==0)star(u,v,4,col,alpha);
        else fill(u,v,2,2,col,alpha);
    }
}
void impact(const Stroke& s,int x,int y){
    sweep(s,x,y);
    int age=s.dt;
    if(age<0)return;
    if(age<105){
        int power=31-age*3/10;
        if(g.file.gentle)power/=3;
        if(s.guard){
            int r=15+age/5;
            ring(x,y,r,2*r,jade,power);
            ring(x+4,y,r,2*r,porcelain,power);
        }
        if(!g.file.gentle&&!s.guard){
            int reach=ease(23,s.finish?88:54,age,48);
            for(int side:{-1,1})for(int i=0;i<reach;++i){
                int u=x+side*(s.rising||s.counter?-i:i)/2;
                int v=y-side*i;
                int r=4-4*i/reach;
                fill(u-r,v,2*r+1,1,s.tint,power/2);
                dot(u,v,porcelain,power);
            }
        }
        light(x,y,63,58,s.tint,power);
        star(x,y,s.finish?48:28,porcelain,power);
    }
    fragments(x,y,age,s.tint,false,s.finish?26:14);
}
void life(int x,int hp,int before,int total,int age,bool hero){
    constexpr int w=190;
    int current=(hp*w+total-1)/total;
    int old=(before*w+total-1)/total;
    int ghost=ease(old,current,age-32,150);
    Color color=hero?jade:gold;
    fill(x-1,78,w+2,10,black);
    fill(x,79,w,8,hex(0x283648));
    if(ghost>current)fill(x+(hero?current:w-ghost),79,ghost-current,8,cinnabar);
    if(current){
        int u=x+(hero?0:w-current);
        fill(u,79,current,8,blend(color,indigo,10));
        fill(u,79,current,5,color);fill(u,79,current,1,snow);
    }
}
void figure(int x,int age,int loss,Color color){
    if(age<0||age>=273)return;
    int y=183-ease(0,25,age,80)-age/19;
    const char* label=loss?fmt("-%d",loss):"格挡";
    int w=width(label,2);
    x=std::clamp(x,w/2+12,468-w/2);
    for(int i:{-2,0,2})for(int k:{-2,0,2})
        text(x+k,y+i,label,black,2,1,false);
    text(x+1,y,label,color,2,1,false);
    text(x,y,label,age<56&&!g.file.gentle?porcelain:color,2,1,false);
}
}
void duel(){
    const bool fight=g.page==Page::Clash;
    auto& s=g.s();auto& e=rain::enemy(g.foe);
    auto f=rain::preview(s,g.foe);
    int t=fight?g.age():-1;
    bool combo=f.rounds>1&&!g.file.fast;
    Stroke beat(t,combo,!f.damage);
    int first=combo?(s.atk-e.def)*(f.rounds/2):e.hp;
    int cost=beat.counter?f.damage:beat.rising?e.hp-first:first;
    int heroAge=t-(combo?485:145);
    int foeAge=t-(beat.rising?815:145);
    int heroHP=s.hp-(heroAge>=0?f.damage:0);
    int foeHP=e.hp-(t>=145?first:0)-(beat.rising&&foeAge>=0?e.hp-first:0);
    Fighter hero{100,floorY,Pose::Idle,g.now},foe{377,floorY,Pose::Idle,g.now};
    if(fight){
        Fighter attacker=attack(beat,beat.ms),target=receive(beat,cost);
        hero=beat.counter?target:attacker;
        foe=beat.counter?attacker:target;
    }
    int cam=wave(g.now,13700,9);
    int age=beat.dt;
    if(fight&&!g.file.gentle){
        cam+=(beat.counter?-1:1)*jump(beat.ms,320,13);
        int shake=age>=0&&age<70?wave(age,41,3):0;
        hero.x+=shake;foe.x+=shake;
    }
#ifdef ESP_PLATFORM
    backdrop(g.bg(),g.now,cam,0,floorY);
#else
    sky(g.bg(),g.now,cam,0,floorY);
    stage(g.bg(),floorY,g.now,cam);
#endif
    weather(g.weather());
    bool defeated=fight&&beat.finish&&age>=0;
    bool visible=!defeated||age<221;
    int hx=beat.guard?207:beat.counter?177:beat.rising?325:337;
    int hy=beat.counter?294:beat.rising?284:296;
    if(fight&&!g.file.gentle&&age>=-74&&age<126){
        int a=jump(age+74,200,beat.finish?16:11);
        fill(0,104,480,262,black,a);
        for(int i=0;i<18;++i){
            auto z=noise(i+98);
            int y=132+int(z%226),u=int((z>>9)+beat.ms*3)%700-115;
            int x=beat.counter?480-u:u;
            fill(x,y,48+z%100,1,i%2?slate:beat.tint,a);
        }
        if(age<49&&beat.ms>85){
            for(int lag:{57,31}){
                Fighter shadow=attack(beat,beat.ms-lag);
                imprint(shadow,!beat.counter,beat.tint,std::min(49-age,lag==57?10:17));
            }
        }
    }
    if(fight){
        fragments(beat.counter?383:91,floorY-1,beat.ms-62,slate,true,12);
        if(combo){
            fragments(137,floorY-1,t-313,amber,true,14);
            fragments(347,floorY-1,t-653,red,true,14);
        }
        if(beat.finish)fragments(225,floorY-1,beat.ms-358,beat.tint,true,16);
    }
    shade(hero.x,floorY+1,74,15);
    if(visible)shade(foe.x,floorY+1,76,16);
    light(hero.x-16,hero.y-87,87,113,amber,9);
    if(visible)light(foe.x+23,foe.y-69,90,105,ice,10);
    Color key=g.bg()==2?ice:amber;
    int edgePower=9+wave(g.now,1132,2);
    if(visible){
        actors::Illuminate lit({f.win?key:cinnabar,f.win?edgePower:30,false});
        if(defeated&&age>=87)imprint(foe,false,beat.tint,32,age-86);
        else foe.draw(false);
    }
    {
        actors::Illuminate lit({key,edgePower,true});
        hero.draw(true);
    }
    for(int j=1;j<=35;++j){
        int offset=wave(g.now+113*j,772,3);
        for(int x=10;x<470;++x)
            dot(x+offset,floorY+j,screen[(floorY-j*3)*480+x],12-j/3);
    }
    if(fight){
        impact(beat,hx,hy);
        if(beat.counter||(!combo&&f.damage))figure(114,age,f.damage,beat.guard?jade:red);
        if(!beat.counter)figure(373,age,cost,silk);
    }
    panel(12,8,456,94,false,32);
    text(30,31,"阿澄",gold,2);
    text(450,31,e.name,f.win?jade:red,2,2);
    if(!f.win)warning(433-width(e.name,2),31);
    mid(240,31,"交 锋",mist,0);
    text(31,61,fmt("体 %d   攻 %d   防 %d",heroHP,s.atk,s.def),snow,0);
    text(449,61,fmt("体 %d   攻 %d   防 %d",foeHP,e.atk,e.def),snow,0,2);
    life(31,heroHP,s.hp,s.hp,heroAge,true);
    life(259,foeHP,beat.rising?e.hp-first:e.hp,e.hp,foeAge,false);
    if(!fight){
        const char* estimate=f.win?fmt("%d 回合    损失 %d 体力    +%d 金币",f.rounds,f.damage,e.gold):
            f.damage<0?fmt("无法破防，还差 %d 点攻击",e.def+1-s.atk):
            fmt("损失 %d 体力，还差 %d 点体力",f.damage,f.damage+1-s.hp);
        bubble(240,127,estimate,f.win?gold:red);
        button(18,409,175,53,"撤 退",g.choice==1);
        button(210,409,251,53,f.win?"迎 战":"返回整备",g.choice==0);
    }else{
        const char* action=beat.counter?"反 击":beat.finish?"破 阵":"先 手";
        bubble(240,434,defeated&&age>=100?fmt("+%d 金币",e.gold):action,beat.tint);
    }
}
}
