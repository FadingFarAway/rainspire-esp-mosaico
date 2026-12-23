#include "paint.h"
#include "stage.h"
#include "art/actors_pose.h"
#include "art/lighting.h"
#include <cmath>
namespace spire::draw {
namespace {
Game& g=game;
const char* exitText(){
    return g.input.pad==Desktop?"退出游戏":"返回设备目录";
}
const char* padName(){
    switch(g.input.pad) {
    case Ready:return "摇杆已连接";
    case Keyboard:return "矩阵按键板已连接";
    case Panel:return "互动板已连接";
    case Circle:return "校准摇杆  请沿外圈转动";
    case Center:return "校准摇杆  请松手回中";
    case Desktop:return "键盘与鼠标";
    default:return "触屏操作";
    }
}
void tableau(int zone,int feet,int pan) {
#ifdef ESP_PLATFORM
    backdrop(zone,g.now,pan,0,feet);
#else
    sky(zone,g.now,pan,0,feet);
    stage(zone,feet,g.now,pan);
#endif
}
void globe(int x,int y,Color tint){
    ring(x,y,10,10,tint);
    ring(x,y,5,10,tint,27);
    fill(x-10,y,21,1,tint);
    for(int side:{-1,1})fill(x-7,y+side*5,15,1,tint,24);
}
void languageMenu(){
    panel(45,50,390,373,false,32);
    globe(101,91,silk);
    mid(252,91,"语言   /   Language   /   言語",porcelain);
    fill(86,118,308,1,copper);
    const char* codes[]={"ZH","EN","JA"};
    for(int i=0;i<languageCount;++i){
        int y=languageTop+i*languagePitch;
        bool focus=g.choice==i;
        bool current=i==int(g.file.language);
        panel(78,y,324,54,focus,32);
        mid(118,y+27,codes[i],current?jade:slate,0);
        fill(149,y+12,1,30,copper,16);
        mid(250,y+27,languageNames[i],focus?porcelain:silk,2);
        if(current){
            for(int j=0;j<3;++j){
                stroke(352,y+26+j,358,y+32+j,jade);
                stroke(358,y+32+j,370,y+19+j,jade);
            }
        }
    }
    mid(240,340,"配音为日语",slate,0);
    button(154,365,172,40,"取消");
}
void title(){
    int pan=int(sinf(float(g.now%30000)*.00020944f)*18);
    tableau(0,418,pan);
    weather(g.weather());
    int x=347-pan/2;
    light(x,344,116,97,gold,7);
    shade(x,416,92,18);
    int* w=g.bag().worn;
    {
        actors::Illuminate lit({hex(0xffb637),10,false});
        actors::dressed(screen,x,415,actors::Dir::Left,actors::Pose::Idle,g.now,4,w[0],w[1],w[2]);
    }
    light(x-31,238,48,39,gold,8);
    // The numerals and moving hands are drawn behind the title typesetting.
    constexpr int cx=145,cy=126;
    for(int r=105;r>0;--r){
        int q=int(sqrtf(float(111*111-(r-1)*(r-1))));
        fill(cx-q,cy-r,2*q,1,ink,21);
        fill(cx-q,cy+r,2*q,1,ink,21);
    }
    fill(cx-111,cy,222,1,ink,21);
    ring(cx,cy,103,103,copper);ring(cx,cy,100,100,gold);ring(cx,cy,90,90,copper,21);
    for(int i=0;i<60;i++){
        float angle=i*.10472f;
        int u=int(95*sinf(angle)),v=int(95*cosf(angle));
        diamond(cx+u,cy+v,i%5?1:3,i%5?copper:gold);
    }
    light(cx,cy,100,99,copper,5);
    float angle=(g.now%60000)*.00010472f;
    stroke(cx,cy,cx+int(85*sinf(angle)),cy-int(85*cosf(angle)),gold);
    stroke(cx,cy,cx-24,cy-62,copper);stroke(cx+1,cy,cx-23,cy-62,copper);
    titleText(cx,cy,"雨钟塔");
    for(int i=0;i<3;i++){
        int t=(g.now+1197*i)%4210;
        if(t<630)star(61+77*i,99,11,gold,31-abs(t-315)/10);
    }
    mid(cx,181,"时 雨 邮 局",gold,0);
    diamond(cx-68,180,3,copper);diamond(cx+68,180,3,copper);
    int count=g.file.active?4:3;
    panel(286,16,178,44,g.choice==count,31);
    globe(310,38,jade);
    mid(382,38,languageNames[int(g.file.language)],porcelain,1);
    stroke(438,36,443,41,silk);
    stroke(443,41,448,36,silk);
    const char* options[]={fmt("继续   %02d 层",g.s().floor+1),"开始旅程","操作手册",exitText()};
    for(int i=0;i<count;i++){
        int k=i+4-count;
        button(15,285+i*43,212,38,options[k],g.choice==i);
    }
    if(g.file.endings){
        for(int i=0;i<3;++i){
            int x=81+i*38;
            diamond(x,267,8,black);diamond(x,267,6,copper);
            diamond(x,267,4,g.file.endings&(1u<<i)?gold:ink);
        }
    }
    text(22,465,g.input.pad==Desktop?"方向键选择   回车确认":padName(),snow,0);
}
constexpr Color keyColors[]={hex(0xffd376),hex(0x78caff),hex(0xff8386)};
void keyIcon(int x,int y,int k){
    // Distinct bows keep key types legible without relying on hue.
    Color enamel=keyColors[k],edge=blend(enamel,black,13);
    for(int u=-2;u<=2;++u)
        stroke(x-10,y+9+u,x+5,y-6+u,u==-2?porcelain:u>0?edge:enamel);
    for(int i:{0,4})for(int j=0;j<4;++j)
        fill(x-10+i+j,y+9-i+j,4,1,j==3?edge:enamel);
    x+=6;y-=6;
    if(k==0){
        for(int i=-8;i<=8;++i){
            int w=std::min(7,11-abs(i));
            fill(x-w,y+i,w*2+1,1,i>6?edge:enamel);
        }
        diamond(x,y,5,porcelain);diamond(x,y,4,indigo);
    }else if(k==1){
        diamond(x,y,9,edge);diamond(x,y,8,enamel);diamond(x,y,5,porcelain);
        diamond(x,y,4,indigo);
    }else{
        for(int i:{-1,1}){
            diamond(x+i*4,y,5,edge);diamond(x,y+i*4,5,edge);
            diamond(x+i*4,y,4,enamel);diamond(x,y+i*4,4,enamel);
        }
        diamond(x,y,4,porcelain);diamond(x,y,3,indigo);
    }
    star(x-3,y-5,4,porcelain);
}
void coin(int x,int y){
    for(int i=-10;i<=10;++i){
        int w=std::min(10,14-abs(i));
        fill(x-w,y+i,2*w+1,1,i>6?copper:gold);
    }
    ring(x,y,8,8,copper);ring(x,y,9,9,porcelain);
    diamond(x,y,6,copper);diamond(x,y,4,gold);diamond(x,y,2,indigo);
    star(x-5,y-7,5,porcelain);
}
void stat(int x,char id,int val){
    int y=21;
    if(id=='h'){
        for(int u=-9;u<=9;u++){
            int top=std::max(abs(abs(u)-5)-2,0)*2;
            fill(x+u,y-7+top,1,17-abs(u)-top,hex(0xe94a58));
        }
        fill(x-6,y-4,4,2,hex(0xffc4b2));
    }else if(id=='a'){
        for(int i=-2;i<=2;i++)stroke(x-4+i,y+5,x+8+i,y-7,i<0?porcelain:slate);
        stroke(x-8,y+9,x-3,y+4,copper);
        for(int i=0;i<3;i++)stroke(x-9,y+i,x,y+9+i,gold);
        diamond(x-9,y+9,2,jade);
    }else if(id=='d'){
        for(int i=-8;i<=8;i++){
            int ht=17-abs(i)*2/3;
            fill(x+i,y-7,1,ht,silk);
            if(abs(i)<7)fill(x+i,y-5,1,ht-4,i<0?jade:hex(0x288792));
        }
        diamond(x,y,3,indigo);diamond(x,y,1,porcelain);
    }else coin(x,y);
    numeral(x+15,y,val);
}
void letterCount(int x,int y,int count){
    actors::item(screen,x,y+13,'?');
    numeral(x+20,y,count);
    stroke(x+36,y+9,x+44,y-9,slate);
    numeral(x+48,y,rain::Letters,silk);
}
void hud(){
    const auto& s=g.s();
    fill(0,0,480,42,indigo,31);
    fill(0,41,480,1,copper);
    fill(0,0,136,41,hex(0x103f4a));
    for(int i=0;i<7;++i)fill(136+i,i,1,41-2*i,hex(0x103f4a));
    fill(142,6,1,29,silk,20);
    for(int y:{6,34})diamond(142,y,2,silk);
    mid(25,21,fmt("%02d",s.floor+1),silk,2);
    fit(90,21,rain::floorName(s.floor),92,porcelain,1,1);
    stat(161,'h',s.hp);stat(248,'a',s.atk);stat(321,'d',s.def);stat(395,'$',s.gold);
    fill(0,433,480,47,indigo,31);
    fill(0,433,480,1,copper);
    for(int i=0;i<3;++i){
        int x=16+i*62;
        keyIcon(x,457,i);
        numeral(x+17,457,s.keys[i],keyColors[i]);
    }
    fill(188,443,1,28,slate,14);
    letterCount(212,457,s.letters);
    button(299,438,82,37,"撤销");
    button(387,438,87,37,"菜单");
    if(g.expires)bubble(240,s.y>=5?68:404,g.text);
    else if(g.arrival){
        const char* mood=g.bg()==0?"骤雨":g.bg()==1?"焰尘":"风雪";
        bubble(240,s.y>=5?69:402,fmt("第 %d 层   %s   ·   %s",s.floor+1,tr(rain::floorName(s.floor)),tr(mood)));
    }
}
// Landmarks in the original 50-pixel poses. Keep the lips attached to
// the breathing frame even while the camera tracks between the two faces.
void expression(int x,int who,bool profile,int energy,uint32_t clock){
    if(energy<2)return;
    int n=actors::detail::idle(clock);
    int y=268+3*((n>=2 && n<=4)+(who==0?-27:-25));
    int ox=who==2?1:profile?10:0;
    int xx=x+3*ox;
    int width=profile?6:9;
    int depth=energy>9?6:3;
    fill(xx-3,y,width,depth,hex(0x562238));
    if(energy>9)fill(xx,y+3,profile?3:6,3,hex(0xef6b54));
    if(who==1 && energy>6) {
        fill(xx-6,y+3,3,3,hex(0x93889c));fill(xx+6,y+3,3,3,hex(0x93889c));
    }
}
void dialogue() {
    int id=g.line();
    const auto& l=lines[id];
    int who=l.speaker[0]-'a';
    int zone=g.scenery();
    int pan=(who?1:-1)*std::min(17,g.age()/44);
    tableau(zone,269,pan);
    bool merchant=who==2||id==25||id==38||id==32||id==33;
    bool alone=id==5||id==7||id==8||id==12||id==17||id==19||id==29||id==39||id==42;
    int x=alone?240:120-pan;
    int rx=alone?240:353-pan;
    if(!alone||who==0) {
        actors::Illuminate lit({zone==2?aqua:hex(0xffb138),who?7:11,true});
        shade(x,269,76,12);
        if(!who)light(x,201,92,90,gold,8);
        const int* w=g.bag().worn;
        actors::dressed(screen,x,268,alone?actors::Dir::Down:actors::Dir::Right,
                        actors::Pose::Idle,g.now,3,w[0],w[1],w[2]);
        if(!who)light(x-28,137,40,33,gold,7);
    }
    if(!alone||who!=0) {
        actors::Illuminate lit({zone==2?aqua:hex(0xffb138),who?11:7,false});
        shade(rx,269,70,12);
        if(who)light(rx,191,93,94,merchant?aqua:gold,9);
        actors::npc(screen,rx,268,merchant,g.now,3);
    }
    if(id==0||id==1||id==4||id==5||id==8||id==12||id==20||id==22||id==23){
        int mx=alone?x+100:240;
        int my=205+int(sinf(g.now*.004f)*4);
        light(mx,my-15,57,51,gold,16);
        actors::item(screen,mx,my,'?',2);star(mx+28,my-32,7,snow);
    }
    int sx=who?rx:x;
    const int energy=speechLevel(id);
    expression(sx,who,!alone && !who,energy,g.now);
    weather(g.weather());
    diamond(sx,92,6,ink);
    diamond(sx,92,4,gold);
    if(energy>1){
        light(sx,92,19+energy,14+energy,gold,energy);
        star(sx,92,4+energy/2,snow);
    }
    panel(14,299,452,166,false,31);
    panel(31,276,139,44,true);
    const char* speaker=who==1?"钟匠":who==2?"渡船人":id==10?"旧日的声音":"阿澄";
    mid(100,298,speaker,gold,1);
    para(36,346,caption(id),409,snow,1,29,415);
    text(36,440,"重听",gold,0);
    text(449,440,g.idx+1==g.count?"继续  >":"下一句  >",snow,0,2);
    bubble(426,28,"跳过");
    int length=std::max(1,bytes(voiceAsset(id))/12);
    int n=std::clamp(g.age(),0,length)*179/length;
    fill(147,440,179,2,hex(0x485164));fill(147,440,n,2,copper);
    diamond(147+n,440,3,gold);
}
void market() {
    auto& s=g.s();
    panel(28,39,424,355);
    portrait(2,52,67,114);
    heading(303,86,"渡口小铺");
    fit(190,126,fmt("金币  %d    单价  %d",s.gold,rain::price(s)),251,snow);
    text(195,164,"每次交易后涨价 5 枚",mist,0);
    fill(55,201,370,1,copper);
    const char* goods[]={"暖汤","磨剑","加固"};
    const char* statNames[]={"体力","攻击","防御"};
    int vals[]={s.hp,s.atk,s.def};
    for(int i=0;i<3;i++){
        int y=239+54*i;
        panel(58,y-23,364,47,i==g.choice);
        actors::item(screen,88,y+12,"Pst"[i]);
        text(114,y,goods[i],i==g.choice?porcelain:mist);
        text(183,y,statNames[i],slate,0);
        text(280,y,fmt("%d",vals[i]),snow,1,2);
        mid(305,y,">",silk);
        text(398,y,fmt("%d",vals[i]+rain::gain(i)),jade,2,2);
    }
    bubble(240,436,g.expires?g.text:"返回旅途");
}
void decision(){
    panel(35,69,410,326);
    heading(240,111,"十一点五十九分");
    fit(240,160,"怀表嵌入钟心。邮筒的锁开了。",384,snow,1,1);
    for(int i=0;i<3;i++){
        const char* label=i==0?"敲响大钟":i==1?"卸下发条":g.s().letters==3?"寄出回信":fmt("寄出回信   %d / 3",g.s().letters);
        button(80,203+56*i,320,48,label,g.choice==i);
    }
    bubble(240,429,g.expires?g.text:"返回旅途");
}
void journal(){
    const auto& r=g.file.run;
    panel(24,44,432,364);
    heading(240,83,r.watch==2?"回邮怀表":"逆时邮袋");
    mid(240,119,r.watch==2?"确认重听残信，向右拨表回访。":"蓝锁藏信，钥匙在更高处。",mist,0);
    for(int i=0;i<3;++i){
        bool found=rain::hasLetter(g.s(),i+1);
        int dest=rain::LetterFloors[i];
        bool open=r.watch==2&&dest<=g.s().highest;
        panel(50,144+55*i,380,46,i==g.choice);
        text(65,167+55*i,fmt("%02d   %s",dest+1,tr(rain::floorName(dest))),snow);
        mid(251,167+55*i,found?"重听":"未收",found?gold:mist,0);
        fill(300,152+55*i,1,30,copper);
        mid(365,167+55*i,open?"回访 >":"未解锁",open?aqua:mist,0);
    }
    button(50,309,380,46,r.anchor>=0?fmt("返回来处   %02d 层",r.anchor+1):"暂无回程标记",g.choice==3);
    mid(240,378,fmt("步数 %d    抵达 %d 层    交易 %d 次",g.s().steps,g.s().highest+1,g.s().buys),gold,0);
    bubble(240,437,g.expires?g.text:"返回旅途");
}
void inventory(){
    const auto& s=g.s();
    fill(0,0,480,62,indigo);
    fill(0,61,480,1,copper);
    for(int i=0;i<3;++i){
        int x=46+90*i;
        int offset=s.keys[i]>9?-6:0;
        keyIcon(x-16+offset,19,i);
        numeral(x+6+offset,19,s.keys[i],keyColors[i]);
        mid(x,46,rain::name("ybr"[i]),keyColors[i],0);
    }
    letterCount(296,19,s.letters);
    mid(320,46,"残信",silk,0);
    int goldX=419-7*(s.gold>=1000?4:s.gold>=100?3:s.gold>=10?2:1);
    coin(goldX,19);
    numeral(goldX+16,19,s.gold);
    mid(425,46,"金币",silk,0);
    for(int x:{91,181,271,371}){
        fill(x,12,1,36,slate,9);diamond(x,30,2,silk);
    }
    const auto& w=g.bag();
    fill(0,430,480,50,indigo);
    fill(0,430,480,1,copper);
    for(int i=0;i<5;++i){
        int x=10+88*i+(i==4?16:0);
        int count=i<3?w.mat[i]:w.stock[i-3];
        if(i)fill(x-10,446,1,20,slate,10);
        text(x,455,i<3?rain::material(i):rain::recipe(i+3).name,slate,0);
        text(x+(i<3?39:55),455,fmt("%d",count),i<3?silk:jade);
    }
}
// Two-tone, 2× pixel stamps. The final icon is shared by both layouts.
void menuIcon(int item,int x,int y,bool selected){
    static constexpr const char* stamps[]={
        "   ###   "
        " ##   ## "
        " # +   # "
        "#  ++   #"
        "#  +++  #"
        "#  ++   #"
        " # +   # "
        " ##   ## "
        "   ###   ",
        "   ###   "
        "  #   #  "
        " ####### "
        "#       #"
        "##     ##"
        "# ##### #"
        "#   +   #"
        "#       #"
        " ####### ",
        "         "
        "#########"
        "##     ##"
        "# #   # #"
        "#  #+#  #"
        "# #   # #"
        "##     ##"
        "#########"
        "         ",
        "  ##     "
        " #  # ++ "
        " #  #+  +"
        "  ## +  +"
        "      ++ "
        " ####    "
        "#    #++ "
        "#    #  +"
        "######  +",
        " ##   ## "
        "#  # #  #"
        "#   #   #"
        "#   # + #"
        "#   # + #"
        "#   #   #"
        "#   #   #"
        " ### ### "
        "    #    ",
        "    #    "
        "   ##  + "
        "  # #   +"
        "##  # + +"
        "#   # + +"
        "##  # + +"
        "  # #   +"
        "   ##  + "
        "    #    ",
        "       ##"
        "      # #"
        "     # # "
        "    # #  "
        " + # #   "
        "  +#+    "
        "  #+     "
        " #  +    "
        "+        ",
        "    +    "
        " +     + "
        "   ###   "
        "  #   #  "
        "+ #   # +"
        "  #   #  "
        "   ###   "
        " +     + "
        "    +    ",
        "  #####  "
        "  #   #  "
        "+ #   # +"
        " +#   #+ "
        "+ #   # +"
        " +#   #+ "
        "+ #   # +"
        "  # + #  "
        "  #####  ",
        " ######  "
        " #    #  "
        " #   +   "
        " #    +  "
        " # +++++ "
        " #    +  "
        " #   +   "
        " #    #  "
        " ######  "
    };
    if(item==languageRow){globe(x,y,selected?jade:silk);return;}
    const char* st=stamps[item==pauseRows-1?9:item-(item>languageRow)];
    for(int v=0;v<9;++v)for(int u=0;u<9;++u){
        char c=st[v*9+u];
        if(c!=' ')fill(x+u*2-9,y+v*2-9,2,2,c=='+'?jade:selected?porcelain:item<5?silk:slate);
    }
}
void pause(){
    inventory();
    const auto& f=g.file;
    const auto& s=g.s();
    const auto& w=g.bag();
    const char* options[]={"继续旅程","装备与合成",f.run.watch==2?"回邮怀表":"信件与行迹",
        "故人委托","操作手册","语言","声音","战斗","光效",touchBuild?"振动":"存档并返回标题","存档并返回标题"};
    const char* save=g.badSave?"存档失败，请勿退出":g.input.pad==Desktop?"已自动保存":padName();
    const char* state[]={
        fmt("%02d 层   %s",s.floor+1,tr(rain::floorName(s.floor))),
        fmt("体 %d   攻 %d   防 %d",s.hp,s.atk,s.def),
        fmt("步数   %d",s.steps),fmt("已回礼   %d / 2",(w.jobs[0]==2)+(w.jobs[1]==2)),
        "红色标记   暂时打不赢",languageNames[int(f.language)],
        f.mode==0?"全部":f.mode==1?"人声与音效":"静音",
        f.fast?"快速":"完整",f.gentle?"柔和":"完整",touchBuild?(f.muteHaptics?"关":"开"):save,save};
    panel(24,pauseTop-4,432,pausePitch*pauseRows+6,false,31);
    for(int i=0;i<pauseRows;i++){
        int top=pauseTop+pausePitch*i,y=top+pausePitch/2;
        bool selected=g.choice==i,setting=i>=5&&i<pauseRows-1;
        if(i==5||i==pauseRows-1)fill(46,top-1,388,1,silk,13);
        if(selected){
            panel(36,top,408,pausePitch-2,true,32);
            star(414,top,8,silk);
        }
        menuIcon(i,57,y,selected);
        int room=408-78-width(state[i],0)-(i==4?38:setting?29:9);
        fit(78,y,options[i],room,selected?porcelain:i<5?snow:mist,i<5?2:1);
        if(i==4)warning(391-width(state[i],0),y);
        Color c=i==pauseRows-1&&g.badSave?red:setting?jade:selected?silk:slate;
        text(408,y,state[i],c,0,2);
        if(setting)text(408-width(state[i],0)-11,y,"<",jade,0,2);
        if(i<pauseRows-1)mid(424,y,">",setting?jade:silk,0);
    }
}
void lesson(){
    panel(14,24,452,433);
    heading(240,62,"渡船人的针线包");
    mid(240,100,"线轴与齿片各两份，够做一把剑或一条披肩。",mist,0);
    for(int i=0;i<2;i++){
        int x=i?340:139;
        light(x,192,93,84,i?aqua:gold,6);
        shade(x,255,68,13);
        actors::dressed(screen,x,254,i?actors::Dir::Down:actors::Dir::Right,
                        actors::Pose::Idle,g.now,  2,i?0:1,i?1:0,g.bag().worn[2]);
    }
    mid(240,275,"选好后当场穿戴，之后可在工坊换下。",gold,0);
    button(47,295,386,43,"合成霁雨剑    攻击 +1",g.choice==0);
    button(47,344,386,43,"合成苔风披肩    防御 +1",g.choice==1);
    button(47,393,386,43,"收好材料，先赶路",g.choice==2);
}
void repair(){
    panel(34,31,412,416);
    heading(240,74,"停在昨天的怀表");
    light(240,199,151,121,gold,8);
    for(int j=-88;j<=88;++j){
        int w=int(sqrtf(float(88*88-j*j)));
        fill(240-w,200+j,2*w,1,blend(hex(0x345079),ink,(j+88)*32/176));
    }
    for(int r:{88,85,81,65,39})ring(240,200,r,r,r==85?copper:gold,27);
    for(int i=0;i<60;++i){
        float a=i*.10472f;
        int x=240+int(sinf(a)*74),y=200-int(cosf(a)*74);
        diamond(x,y,i%5?1:3,i%5?copper:gold);
    }
    float angle=6.18f+.11f*sinf(g.now*.006f);
    int x=240+int(sinf(angle)*64),y=200-int(cosf(angle)*64);
    for(int i=-1;i<=1;++i){
        stroke(240+i,200,240+i,161,gold);
        stroke(240+i,200,x+i,y,aqua);
    }
    diamond(240,200,7,copper);diamond(240,200,4,snow);
    star(x,y,11,snow);
    mid(240,319,"旧表壳  +  摆锤骑士的分针",snow);
    mid(240,350,"拨动怀表，可以重返信件所在的楼层。",mist,0);
    button(88,378,304,49,"修好回邮怀表",true);
}
void commissions(){
    panel(21,28,438,376);
    heading(240,65,"故人委托");
    for(int i=0;i<2;i++){
        auto& w=g.bag();auto& req=rain::commission(i);int y=99+146*i;
        int count=std::min(req.goal,rain::progress(w,i));
        bool done=w.jobs[i]==2,ready=w.jobs[i]&&count>=req.goal;
        panel(39,y,402,132,g.choice==i);
        portrait(i+1,54,y+19,94);
        fit(166,y+27,i?"渡船人":"钟匠",89,gold);
        fit(262,y+27,req.name,167,snow);
        text(166,y+63,i?fmt("拾取物品   %d / %d",count,req.goal):fmt("击败敌人   %d / %d",count,req.goal),snow,0);
        text(418,y+63,done?"已回礼":!w.jobs[i]?"未相遇":ready?"领回礼":"听留言",aqua,0,2);
        text(166,y+100,i?"回礼   线轴 5   星砂 1":"回礼   齿片 5   星砂 1",gold,0);
    }
    bubble(240,436,g.expires?g.text:"返回旅途");
}
void kit(){
    auto& w=g.bag();
    int id=g.choice;
    const auto& r=rain::recipe(id);
    bool gear=id<rain::Gear;
    bool have=rain::owned(w,id),on=rain::equipped(w,id);
    panel(7,7,466,466);
    fit(82,34,"行囊工坊",138,silk,2,1);
    mid(265,34,fmt("体 %d    攻 %d    防 %d",g.s().hp,g.s().atk,g.s().def),mist,0);
    button(378,16,83,36,"返回");
    int kit[]={w.worn[0],w.worn[1],w.worn[2]};
    if(gear)kit[id/2]=1+id%2;
    const actors::Dir faces[]={actors::Dir::Down,actors::Dir::Right,actors::Dir::Up,actors::Dir::Left};
    light(119,174,107,132,g.bg()==1?gold:aqua,7);
    ring(120,286,90,21,copper);ring(120,286,82,17,gold,20);shade(120,283,80,14);
    actors::dressed(screen,120,282,faces[g.angle],actors::Pose::Idle,g.now,4,kit[0],kit[1],kit[2]);
    mid(121,65,fmt("%s  ·  %s",tr(gear&&!on?"试穿":"实装"),tr(g.input.pad==Desktop?"U 键转身":"点人物转身")),mist,0);
    for(int i=0;i<8;i++){
        const auto& item=rain::recipe(i);
        bool owns=rain::owned(w,i),wearing=rain::equipped(w,i);
        int y=64+i*35;
        if(i==id)panel(235,y,222,34,true);
        else fill(239,y+33,212,1,copper,11);
        fit(248,y+17,item.name,131,i==id?snow:mist,1);
        text(443,y+17,i>=6?fmt("×%d",w.stock[i-6]):wearing?"穿戴中":owns?"已合成":
          rain::canCraft(w,i)?"可合成":"待制作",wearing?aqua:gold,0,2);
    }
    mid(122,326,gear?(r.atk&&r.def?"攻击 +1  防御 +1":r.atk?fmt("攻击 +%d",r.atk):fmt("防御 +%d",r.def)):fmt("体力 +%d",r.hp),gold);
    if(g.expires)mid(240,378,g.text,gold,0);
    else if(gear&&have)mid(240,378,on?"已穿戴。卸下后保留在行囊中。":"确认替换同类装备，原装备会留在行囊。",mist,0);
    else{
        for(int k=0;k<3;++k){
            mid(86+153*k,377,fmt("%s  %d/%d",tr(rain::material(k)),w.mat[k],r.cost[k]),w.mat[k]<r.cost[k]?red:gold,0);
        }
    }
    if(gear)button(66,411,348,45,have?(on?"卸 下":"穿 戴"):"合 成",have||rain::canCraft(w,id));
    else{
        button(25,411,209,45,"合 成",!have);
        button(247,411,208,45,"使 用",have);
    }
}
void guide(){
    panel(24,31,432,418);
    heading(240,74,fmt("旅途手册    %d / 3",g.choice+1));
    fill(54,104,372,1,copper);
    const char* a[]={"踏上石阶，一路向上",
                     touchBuild?"遇敌自动交锋":"先确认代价，再挥剑",
                     "留下退路，带信回家"};
    mid(240,137,a[g.choice],aqua);
    const char* p=nullptr;
    if(g.choice==0){
        if(touchBuild && g.input.pad==Missing)
            p="点击主角身旁的地面移动。向上下左右滑动，一次走一格。\n\n走向人物交谈，走向楼梯换层。点钥匙进工坊，点信封查线索。";
        else if(g.input.pad==Desktop)
            p="方向键或 WASD 移动。回车确认。\nEsc 返回，U 撤销，M 打开菜单。\n\n点人物身旁的地面也能移动。走向人物可交谈，走向楼梯可换层。";
        else if(g.input.pad==Keyboard)
            p="使用左上九键，每行从左到右依次是\n撤销　上　菜单\n左　　确认　右\n返回　下　确认\n\n触屏点按移动，滑动一次走一格。";
        else if(g.input.pad==Panel)
            p="左键返回，右键确认。点击主角身旁的地面移动，滑动一次走一格。\n\n走向人物交谈，走向楼梯换层。点钥匙进工坊，点信封查线索。";
        else
            p="摇杆移动，按 1 或压杆确认。2 返回，3 撤销，4 打开菜单。\n\n触屏点按移动，滑动一次走一格。靠近人物可交谈，走向楼梯可换层。";
    }else if(g.choice==1)
        p=touchBuild?
          "走向能打赢的敌人会立即开战。无法破防或体力不足时，原地提示还差多少。\n\n你先出手。敌人倒下的回合不会反击。热茶补体力，磨刀石加攻击，铜扣加防御。":
          "你先出手。每击伤害等于攻击减去对方防御。敌人倒下的那一回合不会反击。\n\n遇敌先看预计损失，可直接撤退。热茶补体力，磨刀石加攻击，铜扣加防御。";
    else
        p="钥匙开同色门。黄色通往上层，红色换装备，蓝色能找到被藏起的信。\n\n路走错了可撤销。换层、打开菜单时会存档。结局后继续，能重新选择。";
    para(53,185,p,376,snow,1,27,g.choice==1?340:389);
    if(g.choice==1){
        warning(83,365);
        text(106,365,"标红的敌人暂时打不赢，先强化或补体力。",silk,0);
    }
    mid(240,416,g.choice==2?"读完返回":"下一页   >",gold);
}
void reset(){
    panel(36,114,408,263);
    heading(240,160,"重新出发");
    fit(240,204,"这会覆盖当前旅程，保留已见结局。",388,snow,1,1);
    button(87,245,306,46,"开始新旅程",!g.choice);
    button(87,301,306,46,"保留进度",g.choice==1);
}
void ending(){
    int n=g.trial;
    tableau(n-1,224,0);
    if(n!=3)actors::npc(screen,240,215,false,g.now,3);
    else {
        const int* w=g.bag().worn;
        actors::dressed(screen,240,212,actors::Dir::Up,actors::Pose::Idle,g.now,3,w[0],w[1],w[2]);
    }
    if(n!=3)weather(g.weather());else light(265,108,180,175,gold,8);
    const char* title=n==1?"空 椅 子":n==2?"第 四 十 八 次": "六 月 十 八";
    const char* ending=n==1?"整座城向前走了一分钟。餐桌旁，那个老人等到汤凉了，才把筷子收起来。":
        n==2?"第二天，钟匠在门口捡到一封信。他有了女儿的名字，而全城的钟都慢了一秒。":
        "渡船上，一位头发雪白的邮差取下护目镜。南桥已经修好了。河里，终于只剩她自己的倒影。";
    panel(23,223,434,230);
    mid(240,258,fmt("终章   %02d",n),mist,0);
    heading(240,299,title);
    para(48,342,ending,384,snow,1,27,406);
    mid(240,430,"返回标题",gold,0);
}
}
void mapUI(){hud();}
}
namespace spire {
void Game::render(uint16_t* fb){
    using namespace draw;
    screen=fb;
    switch(page){
    case Page::Title:title();break;
    case Page::Map:world();mapUI();break;
    case Page::Duel:case Page::Clash:duel();break;
    case Page::Script:dialogue();break;
    case Page::Epilogue:ending();break;
    default:
        tableau(scenery(),369,0);
        draw::weather(weather());
        fill(0,0,480,480,black,12);
        switch(page){
        case Page::Market:market();break;
        case Page::Kit:kit();break;
        case Page::Lesson:lesson();break;
        case Page::Commissions:commissions();break;
        case Page::Repair:repair();break;
        case Page::Decision:decision();break;
        case Page::Pause:pause();break;
        case Page::Guide:guide();break;
        case Page::Languages:languageMenu();break;
        case Page::Journal:journal();break;
        case Page::Reset:reset();break;
        default:break;
        }
    }
    const bool calibrating=input.pad==Circle||input.pad==Center;
    const bool plugged=note && input.pad!=Desktop && input.pad!=Missing;
    // The title and pause menu already show the connected controller.
    // Give encounter warnings and dialogue priority over the plug-in toast.
    if((calibrating && (page==Page::Map||page==Page::Title) && !expires) ||
       (plugged && page==Page::Map && !expires && !arrival))bubble(240,78,padName());
    if(badSave&&page==Page::Map)bubble(240,110,"存档未写入",red);
}
}
