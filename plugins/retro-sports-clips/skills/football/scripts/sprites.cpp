#include <cstring>
#include <iostream>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <algorithm>
using namespace std;
struct RGB{unsigned char r,g,b;};
const int W=180,H=320;
RGB out[H][W];
RGB rgb(int c){return {(unsigned char)(c>>16),(unsigned char)(c>>8),(unsigned char)c};}
#include <string>
#include <map>
#include <array>
#include <vector>
using namespace std;
const int ink=0x0c1026,blue=0x202b50,shine=0xefffff,gold=0xffdf36,amber=0xff9326,red=0xf62d43,sky=0x5acbff;
int finish=999999, strike=999999, scored=999999, first, second, elapsed, half, side, frames, endTick;
int meterY=270,goalY=185,boardY=45,storyY=45; // Reels covers the top 14%
int band=0,low=0; // rows above and below a wide picture
int kit0,kit1,bike=-1,bikeId=-1,headTick=-1,headId=-1;
double fps;
bool showBoard,showPower;
int again=999999,replayA,replayB; // slow replay: tick it starts, and the play it repeats
struct Story{int from,to,a,b;string big,top,low;};
struct Callout{int at,y;string top,low;};
vector<Story> stories;vector<Callout> callouts;
string home,away,caption;
map<char,array<int,7>> font={
{'B',{30,27,27,30,27,27,30}},{'F',{31,24,24,30,24,24,24}},{'J',{7,3,3,3,3,27,14}},
{'K',{27,27,30,28,30,27,27}},{'Q',{14,27,27,27,31,14,3}},{'S',{15,24,24,14,3,3,30}},
{'V',{17,17,17,27,27,14,4}},{'X',{17,27,14,4,14,27,17}},{'Z',{31,3,6,12,24,24,31}},{'D',{30,27,27,27,27,27,30}},
{'0',{14,27,27,27,27,27,14}},{'1',{4,12,28,12,12,12,30}},{'2',{30,3,3,14,24,24,31}},
{'3',{30,3,3,14,3,3,30}},{'4',{6,14,30,22,31,6,6}},{'5',{31,24,24,30,3,3,30}},
{'6',{14,24,24,30,27,27,14}},{'7',{31,3,6,6,12,12,12}},{'8',{14,27,27,14,27,27,14}},{'9',{14,27,27,15,3,3,14}},
{'M',{17,27,31,31,21,17,17}},{'U',{27,27,27,27,27,27,14}},{'N',{17,25,29,31,23,19,17}},
{'C',{15,24,24,24,24,24,15}},{'I',{31,4,4,4,4,4,31}},{'T',{31,31,4,4,4,4,4}},
{'G',{15,24,24,23,19,27,15}},{'O',{14,27,27,27,27,27,14}},{'A',{14,27,27,31,27,27,27}},
{'L',{24,24,24,24,24,24,31}},{'!',{12,12,12,12,12,0,12}},{'R',{30,27,27,30,28,30,27}},
{'E',{31,24,24,30,24,24,31}},{'Y',{17,27,14,4,4,4,4}},{'P',{30,27,27,30,24,24,24}},
{'W',{17,17,21,21,31,27,17}},{'H',{27,27,27,31,27,27,27}},{':',{0,4,4,0,4,4,0}},{'-',{0,0,0,31,0,0,0}},
{'#',{10,10,31,10,31,10,10}},{'?',{14,27,3,6,12,0,12}},{'.',{0,0,0,0,0,12,12}},{',',{0,0,0,0,12,12,8}},
{'%',{25,26,2,4,8,11,19}},{'+',{0,4,4,31,4,4,0}},{'\'',{12,12,8,0,0,0,0}},{' ',{}}};
void dot(int x,int y,int col){if(x>=0&&x<W&&y>=0&&y<H)out[y][x]=rgb(col);}
void box(int x,int y,int w,int h,int c){for(int j=0;j<h;j++)for(int i=0;i<w;i++)dot(x+i,y+j,c);}
void panel(int x,int y,int w,int h,int c,int r=2){
 for(int i=0;i<h;i++){int off=max(0,r-min(i,h-1-i));box(x+off,y+i,w-2*off,1,c);}
}
void label(int x,int y,string s,int col,int sx=1,int sy=1){
 for(auto c:s){
  auto &glyph=font[c];for(int j=0;j<7;j++)for(int i=0;i<5;i++)if(glyph[j]&(16>>i))box(x+i*sx,y+j*sy,sx,sy,col);
  x+=6*sx;
 }
}
void kit(int x,int y,bool home){
 const char *sprite[]={"..++...++..",".++wwwww++.","++rr+++rr++","+rrrrrrrrr+","wwrrrrrrrww","..rrrwrrd..","..rrrrrrd..","..rrrrrrd..","..rrrrrrd..","..ddddddd.."};
 for(int j=0;j<10;j++)for(int i=0;i<11;i++){
  char ch=sprite[j][i];if(ch!='.')dot(x+i,y+j,ch=='w'?shine:ch=='r'?(home?kit0:kit1):ch=='+'?(home?kit0:kit1):(home?0xb41238:0x2476d5));
 }
}
void scoreboard(int n){
 if(!showBoard)return;
 int y=boardY;
 panel(17,y+2,148,23,ink,4);
 panel(16,y,148,23,ink,4);panel(17,y+1,146,21,shine,3);panel(18,y+2,144,19,blue);
 panel(18,y+2,144,9,0x303f6a);
 box(21,y+18,49,3,0xab183c);box(21,y+18,49,2,kit0);
 box(110,y+18,49,3,0x2174cc);box(110,y+18,49,2,kit1);
 kit(21,y+5,true);kit(148,y+5,false);
 label(34,y+4,home,ink,2,2);label(34,y+3,home,shine,2,2);
 label(112,y+4,away,ink,2,2);label(112,y+3,away,shine,2,2);
 panel(69,y,42,23,ink,3);
 box(72,y+1,36,1,0x93accd);
 auto digit=[&](int x,int goals,bool ours){
   if(goals<0){label(x,y+5,"-",gold,2,2);return;}
   bool changed=ours&&n>=scored;
   label(x,y+5,to_string(goals+int(changed)),changed&&n<scored+8?shine:gold,2,2);
 };
 digit(74,first,side==0);digit(96,second,side==1);box(87,y+11,6,2,shine);
 if(elapsed==999999)return; // no known match time
 panel(62,y+21,56,13,ink,3);box(65,y+32,50,1,0x627aab);
 label(67,y+24,half?to_string(half)+"H":"--",sky);box(80,y+24,1,7,0x485986);
 int tm=elapsed+n/25;
 char clock[16];snprintf(clock,sizeof clock,"%02d:%02d",(tm/60)%100,tm%60);
 // A negative value is a known match minute without seconds.
 if(elapsed<0)snprintf(clock,sizeof clock,"%d'",-elapsed);
 label(elapsed<0?99-3*(int)strlen(clock):84,y+24,clock,shine);
}
// One idea told in words or a counter, on the spot the scoreboard would use.
void story(int n){
 const Story*s=nullptr;
 for(auto&a:stories)if(n>=a.from&&n<=a.to)s=&a;
 if(!s)return;
 if(band&&!showBoard&&n>=scored&&n<scored+54)return; // the GOAL! banner has this space
 string big=s->big;int digits=big.size();
 if(s->a>=0){
  // Arrive a little early, so the last value is seen.
  big=to_string(s->a+int(round((s->b-s->a)*min(1.,double(n-s->from)/max(1,s->to-s->from-6)))));
  digits=to_string(max(s->a,s->b)).size(); // keeps the panel still while it counts
 }
 int words=6*max(s->top.size(),s->low.size()),w=12*digits+(digits?6:0)+words+11,x=90-w/2,y=showBoard?boardY+38:storyY;
 panel(x,y,w,25,ink,3);panel(x+1,y+1,w-2,23,n<s->from+4?gold:shine,2);panel(x+2,y+2,w-4,21,blue,1);
 x+=6;
 label(x+12*(digits-(int)big.size()),y+6,big,ink,2,2);label(x+12*(digits-(int)big.size()),y+5,big,gold,2,2);
 x+=12*digits+(digits?6:0);
 bool two=!s->low.empty();
 label(x,y+(two?4:9),s->top,shine);label(x,y+14,s->low,shine);
}
// Short words on the key moment.
void callout(int n){
 const Callout*c=nullptr;
 for(auto&a:callouts)if(n>=a.at&&n<a.at+40)c=&a;
 if(!c)return;
 if(band&&n>=scored&&n<scored+54)return;
 int y=c->y>=0?c->y:band?(showBoard?band+6:storyY+27):97;
 int f=n-c->at;y+=(f<4?(4-f)*3:0);
 for(auto&s:{c->top,c->low}){
  int x=91-6*(int)s.size();
  for(int j=-1;j<=3;j++)for(int i=-1;i<=1;i++)label(x+i,y+j,s,ink,2,2);
  label(x,y+1,s,amber,2,2);label(x,y,s,f<4?shine:gold,2,2);
  y+=19;
 }
}
struct Pt{int n,x,y;};
Pt interp(const vector<Pt>&p,int n){
 if(n<p.front().n||n>p.back().n)return {n,-100,-100};
 for(int i=1;i<(int)p.size();i++)if(n<=p[i].n){
 auto a=p[i-1],b=p[i];double t=(n-a.n)/double(b.n-a.n);
 return {n,int(round(a.x+(b.x-a.x)*t)),int(round(a.y+(b.y-a.y)*t))};
 }return p.back();
}
vector<Pt> charges;
void meter(int n){
 if(!showPower)return;
 int x=13,y=meterY;
 panel(x,y,72,16,ink,3);panel(x+1,y+1,70,14,0x849abd,2);panel(x+2,y+2,68,12,ink,1);
 box(x+2,y+2,16,12,0xc21a35);box(x+2,y+2,16,5,red);label(x+4,y+4,"1P",shine);
 int amt=0;
 for(auto a:charges){
 if(n>=a.n-a.x&&n<=a.n+8)amt=max(amt,int(round(a.y*(n<=a.n?double(n-a.n+a.x)/a.x:1-(n-a.n)/8.))));
 }
 for(int k=0;k<12;k++){
  int c=k<amt?(k<6?0x2dfa95:k<9?gold:k<11?amber:red):0x344569;
  box(x+21+k*4,y+5,3,6,c);box(x+21+k*4,y+5,3,1,k<amt?shine:0x56678a);
 }
}
void flash(int x,int y,int r){
 box(x-r,y,r*2+1,1,gold);box(x,y-r,1,r*2+1,gold);
 panel(x-1,y-1,3,3,shine,1);
}
void goal(int n){
 int f=n-scored;if(f<0||f>=54)return;
 for(int k=0;k<54;k++){
  int x=(k%2?179:0)+(k%2?-1:1)*int((f+0.5)*(0.31+(k*17%43)*.064));
  int y=181+(k*79%43)+int(.075*f*f-(1.5+(k*13%31)*.10)*f);
  if(y<116)continue;
  int colors[]={red,shine,gold,sky,0x42ffb4};
  box(x,y,(f+k)%7<4?2:1,(f+k)%7<4?1:3,colors[k%5]);
 }
 int cy=goalY+(f<6?(6-f)*(6-f)/2:0);
 int x=35;
 panel(25,cy-7,130,44,ink,6);panel(26,cy-6,128,41,gold,5);
 panel(28,cy-4,124,37,ink,4);
 box(29,cy+2,122,24,0x312048);
 for(int i=0;i<4;i++){
  int w=11-i*2;box(28-w,cy+5+i*5,w,3,i<2?gold:amber);
  box(152,cy+5+i*5,w,3,i<2?gold:amber);
 }
 string msg="GOAL!";
 for(int i=0;i<5;i++){
  int leap=int(round(1.25*sin(f*.35-i*1.1)));
  int xx=x+i*24,yy=cy+leap;
  label(xx+2,yy+3,msg.substr(i,1),0xb8233c,4,4);
  label(xx,yy+1,msg.substr(i,1),amber,4,4);
  label(xx,yy,msg.substr(i,1),gold,4,4);
  for(int j=0;j<3;j++)for(int k=0;k<5;k++)if(font[msg[i]][j]&(16>>k))box(xx+4*k,yy+4*j,4,4,j==0?shine:0xfff5a0);
 }
 if(caption!="_"){
  int width=int(caption.size())*6+10;
  panel(90-width/2,cy+34,width,15,ink,3);panel(92-width/2,cy+35,width-4,12,side?kit1:kit0,2);
  bool light=(((side?kit1:kit0)>>8)&255)>168; // same light-kit test as shirt numbers
  if(!light)label(95-width/2,cy+39,caption,ink);
  label(95-width/2,cy+38,caption,light?ink:shine);
  if(!light&&caption[0]=='#')label(95-width/2,cy+38,caption.substr(0,caption.find(' ')),gold);
 }
 flash(30,cy-4,2+(f/4)%3);flash(149,cy+30,2+(f/3)%3);
}
int N,cam;
bool airborne=false;
int rnd(int i){unsigned u=i*2654435761u; u^=u>>16;u*=0x7feb352du;return (u^(u>>15))&0xffff;}
int R(double a){return int(round(a));}
void line(int x,int y,int a,int b,int c,int w=1){
 int d=max(1,max(abs(a-x),abs(b-y)));
 for(int i=0;i<=d;i++)box(x+R((a-x)*i/double(d))-w/2,y+R((b-y)*i/double(d))-w/2,w,w,c);
}
void oval(int x,int y,int w,int h,int c){
 for(int i=-h;i<=h;i++){
 int k=R(w*sqrt(1.-i*i/((h+.25)*(h+.25))));box(x-k,y+i,k*2+1,1,c);
 }
}
void stadium(){
 box(0,0,180,100,ink);
 for(int y=0;y<45;y++)box(0,y,180,1,y<6?0x171943:y<17?0x282958:0x474471);
 for(int s=-5;s<12;s++){
 int x=s*60-cam/4;
 line(x-10,0,x+15,23,0x697da1,2);line(x+40,0,x+15,23,0x697da1,2);
 box(x,2,31,10,ink);
 for(int i=0;i<7;i++)for(int j=0;j<2;j++){
 box(x+2+i*4,3+4*j,3,3,0x8ce6ff);box(x+2+i*4,3+4*j,3,2,0xffffec);}
 }
 for(int row=0;row<8;row++){
 int base=20+row*8; int off=cam*(5+row)/16;
 box(0,base+3,W,3,0x49244a);
 for(int a=-2;a<32;a++){
 int id=a+off/8, h=rnd(541*row+id+400);
 int x=a*8-off%8+row%2*4;
 if(id%16==0){box(x-3,base-2,7,8,0x46527a);box(x-3,base+2,7,2,0x8796bb);continue;}
 int v=(N/4+h)%8;
 int y=base-((v==0||v==1)?1:0)-(N>=scored?(v%4):0);
 int shirts[]={0xd71d41,0xfd3e47,0xf4ecda,0x425483,0x991d41,0xeb2246,0x273365,0xf74d43};
 int faces[]={0xf0ab79,0x9d5544,0xffce94,0xc3755d};
 int t=shirts[h%8],skin=faces[(h/10)%4];
 box(x-3,y,7,5,ink);box(x-2,y,5,4,t);box(x-1,y,2,1,0xffdec3);
 box(x-2,y-4,5,4,ink);box(x-1,y-3,3,3,skin);
 if(h%3==1){box(x-2,y-4,5,2,t);box(x-2,y-3,5,1,shine);}
 else box(x-1,y-5,3,1,ink);
 if(h%7==1||N>=scored||v<2){
  for(int s:{-1,1}){box(x+3*s,y-2,1,4,t);dot(x+3*s,y-3,skin);}
  if(h%7==1){box(x-4,y-6,9,2,red);for(int k=-3;k<=3;k+=3)box(x+k,y-6,1,2,shine);}
 }
 }
 }
 for(int i=-1;i<9;i++){
 int x=i*79+8-cam*3/5;int y=54+(i&1)*10;
 line(x,y+13,x,y-8,ink,2);line(x,y+13,x,y-8,0xadb6d5);
 for(int j=0;j<20;j++){
 int yy=y-9+R(1.7*sin(j*.33-N*.37));
 box(x+j,yy,1,12,0xa2173e);box(x+j,yy,1,10,red);box(x+j,yy+4,1,2,shine);
 if(j>=5&&j<=7)box(x+j,yy,1,10,shine);
 }
 }
 for(int k=0;k<4;k++){int t=N/(N>=scored?4:11)+k*112;if((N+k*5)%11<2||N>=scored&&N%4==1)flash(rnd(t)%180,49+rnd(t+3)%27,2+k%2);}
 box(0,77,180,3,ink);box(0,78,180,1,0x97a5ca);box(0,80,180,14,0x202646);
 for(int i=-1;i<10;i++){
 int x=i*83-cam;
 int c=i%2?0xb8193a:0x243264;
 box(x,80,82,13,c);box(x,80,82,1,i%2?red:0x5368a7);
 for(int s=0;s<3;s++){line(x+3+4*s,89,x+6+4*s,83,i%2?gold:sky,2);}
 label(x+18,83,i%2?home+" FC":"ARCADE",shine);
 for(int s=0;s<3;s++)line(x+66+4*s,89,x+69+4*s,83,i%2?gold:sky,2);
 }
 box(0,93,W,3,ink);
}
int px(int x,int y){return x-cam+R((y-168)*.78);}
const int chalk=0xe1ffda;
void pitch(){
 for(int y=96;y<320;y++)for(int x=0;x<180;x++){
 int i=x+cam-R((y-168)*.78)+500;
 bool odd=(i/44)%2;
 int c=odd?0x199c57:0x20af59;
 if(y<102)c=odd?0x117549:0x12844b;
 if(y%4==0 && (x+cam+((y/4)%2)*2)%4==0)c=odd?0x25a659:0x2eb85c;
 dot(x,y,c);
 }
 for(int i=0;i<460;i++){
 int x=rnd(i+76)%800-cam-56,y=103+rnd(i+902)%216;
 if(x<0||x>180)continue;
 dot(x,y,0x147f4e);dot(x+1,y-1,0x59c862);dot(x+2,y,0x39b95d);
 }
 box(0,105,W,2,chalk);
 auto mark=[](int x,int y,int u,int v){line(px(x,y),y,px(u,v),v,chalk,2);};
 mark(-18,105,-18,291);mark(540,105,540,291);
 for(int a=0;a<360;a++){
 double t=a*M_PI/180;int v=194+R(42*sin(t));box(px(-18+R(59*cos(t)),v),v,2,2,chalk);
 if(a>111&&a<249){int y=166+R(32*sin(t));box(px(426+R(44*cos(t)),y),y,2,2,chalk);}
 }
 mark(410,113,540,113);mark(410,113,410,232);mark(410,232,540,232);
 mark(496,122,540,122);mark(496,122,496,207);mark(496,207,540,207);
 oval(px(427,166),166,2,1,shine);
 int flag=px(540,105);line(flag,105,flag,86,ink,2);line(flag,105,flag,86,shine);
 box(flag,85,10,6,red);box(flag,85,10,2,gold);
}
void net(bool front){
 int x=px(540,129),z=px(540,191), t=88, b=150;
 int bulge=N>=scored?R(6*exp(-(N-scored)/11.)*sin((N-scored)*.51)):0;
 int a=x+26+bulge,d=z+26+bulge;
 if(!front){
 for(int i=0;i<62;i++){
 int u=x+R((z-x)*i/62.);
 box(u,129+i,30,1,0x107448);
 for(int j=0;j<30;j+=4)dot(u+j,129+i,0x1b9457);
 }
 
 for(int i=0;i<=62;i++){
 int u=x+R((z-x)*i/62.),v=u+26+bulge;
 box(u,t+i,27+bulge,1,0x1f8058);
 box(v,t+i,1,41,0x197358);
 }
 for(int i=0;i<=41;i+=5)line(a,t+i,d,b+i,0xa3cdc9);
 for(int i=0;i<=62;i+=5){int q=a+R((d-a)*i/62.);line(q,t+i,q,t+41+i,0xcfe4e8);}
 for(int i=0;i<=41;i+=5)line(x,t+i,a,t+i,0x98c6c5);
 for(int i=x;i<=a;i+=5)line(i,t,i,t+41,0xcfe4e8);
 for(int i=0;i<=62;i+=5){
 int u=x+R((z-x)*i/62.);
 line(u,t+i+2,u+16,t+i+22,0x77aba6);
}
line(x,t,x,129,ink,4);line(x,t,x,129,shine,2);
 line(a,t,a,129,shine,2);line(a,129,d,191,shine,2);
 }else{
 for(int i=0;i<=62;i++){
 int u=x+R((z-x)*i/62.);
 box(u,t+i,27+bulge,1,0x497898);
 if(i%5!=0)for(int j=0;j<=26+bulge;j+=5)dot(u+j,t+i,0xaccde3);
 else box(u,t+i,27+bulge,1,0xd5eaf4);
 }
 for(int i=0;i<=41;i+=5)line(z,b+i,d,b+i,0xbce5e4);
 for(int i=z;i<=d;i+=5)line(i,b,i,191,0xbce5e4);
 line(z,191,d,191,shine,2);line(d,191,d,b,shine,2);line(z,b,d,b,shine,2);
 line(z,191,z,b,ink,4);line(z,191,z,b,shine,3);
 line(x,t,z,b,ink,5);line(x,t,z,b,shine,3);
 line(a,t,d,b,shine,2);
 }
}
struct V{int x,y;};
V operator+(V a,V b){return {a.x+b.x,a.y+b.y};}
V operator-(V a,V b){return {a.x-b.x,a.y-b.y};}
void stick(V a,V b,int c,int w){line(a.x,a.y,b.x,b.y,c,w);}
struct Player{
 int type,id,skin,hair,dir;
 vector<Pt> path;
 vector<int> kick;
};
vector<Player> team;
int colorBody[4]={0xf22a42,0x61cfff,0x41316c,0x292745},darkBody[4]={0x9b1536,0x2867bf,0x231e47,0x17172c},litBody[4]={0xff7561,0xc0f2ff,0x8876b3,0x595977};
int skinC[]={0xffbf82,0xe79961,0xa95539},skinD[]={0xc16a47,0x984331,0x662d2b},hairC[]={0x261832,0x71341a,0xf2b33c,0xa2572c};
void head(V h,int dir,int complexion,int hair,int tilt=0){
 int skin=skinC[complexion],shade=skinD[complexion];
 const char *shape[]={
 "...#######...",
 "..#llllhhh#..",
 ".#lhhhhhhhd#.",
 ".#hhhdhhhhh#.",
 ".#hhdsssddd#.",
 ".#hhsssssss#.",
 ".#hsds#sss###",
 ".#dssw#sss#s#",
 "..#dssssssss#",
 "..#dsssssdd#.",
 "...#ddsssss#.",
 "....#######.."};
 int hh=hairC[hair],hl=hair==0?0x50304a:hair==2?0xffed93:hair==3?0xde9155:0xab5731;
 for(int j=0;j<12;j++)for(int i=0;i<13;i++){
  char k=shape[j][i];if(k=='.')continue;
  int u=(i-6)*dir,v=j-6;
  int x=h.x+R(u*cos(tilt*.785)-v*sin(tilt*.785)),y=h.y+R(u*sin(tilt*.785)+v*cos(tilt*.785));
  dot(x,y,k=='#'?ink:k=='s'?skin:k=='w'?shine:k=='h'?hh:k=='l'?hl:shade);
 }
 if(hair==0&&tilt==0){for(int i=-3;i<4;i+=2)box(h.x+i,h.y-6,2,2,hh);}
}
void shirtNumber(int x,int y,int id,int c){
 int nums[10][5]={{7,5,5,5,7},{2,6,2,2,7},{7,1,7,4,7},{7,1,7,1,7},{5,5,7,1,1},{7,4,7,1,7},{7,4,7,5,7},{7,1,2,2,2},{7,5,7,5,7},{7,5,7,1,7}};
 if(!id)return;
 string s=to_string(id);int dx=x-(s.size()==2?3:1);
 for(char b:s){for(int j=0;j<5;j++)for(int i=0;i<3;i++)if(nums[b-48][j]&(4>>i))dot(dx+i,y+j,c);dx+=4;}
}
void boot(V foot,int d,int c){
 panel(foot.x-2+(d<0?-2:0),foot.y-1,7,4,ink,1);
 box(foot.x-1+(d<0?-2:0),foot.y,5,1,c);dot(foot.x+d,foot.y+1,shine);
}
void leg(V p,V k,V f,int teamid,int d,int complexion,bool far=false){
 int sock=teamid==0?0x182345:teamid==1?0x63bdff:0x342c52;
 int shorts=teamid>=2?0x373150:far?0xbfcbe7:shine;
 stick(p,k,ink,6);stick(k,f,ink,5);
 stick(p,k,skinC[complexion],4);stick(p,{(p.x+k.x*2)/3,(p.y+k.y*2)/3},shorts,4);
 V a={(k.x*2+f.x)/3,(k.y*2+f.y)/3};
 stick(a,f,sock,3);box(a.x-1,a.y-1,3,1,teamid==0?red:shine);
 boot(f,d,teamid==1?0x1a396e:amber);
}
void arm(V s,V e,V hand,int t,int complexion){
 stick(s,e,ink,5);stick(e,hand,ink,4);
 stick(s,e,colorBody[t],3);stick(e,hand,skinC[complexion],2);
 box(e.x-1,e.y-1,3,1,shine);
 panel(hand.x-2,hand.y-2,4,4,ink,1);box(hand.x-1,hand.y-1,2,2,t==2?gold:skinC[complexion]);
}
void upright(const Player &a,int x,int y,int d,bool moving,int k){
 int t=a.type;
 int phase=airborne?2:((N+a.id*7)/2)%8;
 int stride=moving?array<int,8>{0,3,5,3,0,-3,-5,-3}[phase]:0;
 int hop=moving&&(phase%4==2||phase%4==1);
 int crouch=t==2&&N>strike-30&&N<strike?2:0;
 int lift=t==2&&strike<999999&&N>=finish-12&&N<=finish+7?R(4*sin((N-finish+12)*M_PI/19)):0;
 y-=lift;
 V p{x,y-13-hop+crouch},s=p+V{moving?d:0,-8},h=s+V{d,-6};
 bool kicking=k>=-4&&k<=5;
 if(kicking){s.x-=d*2;h.x-=d*3;}
 for(int i:{-1,1}){
 int z=stride*i;
 V knee=p+V{i*2*d+d*(2+z/2),6-max(0,z/2)},f{x+d*(i*3+z),y-2};
 if(moving){
  f={x+d*(z*3/2),y-2-(z<0?abs(z)/2:0)};
  if((phase>=3&&phase<=5&&i==1)||((phase>=7||phase==0||phase==1)&&i<0)){f.x-=d*4;f.y-=4;}
 }
 if(kicking){
  f={x-3*d,y-2};knee={x,y-7};
  if(i==1){int l=9-abs(k)*3;
   knee={x+d*(4+max(l,0)/3),y-9}; f={x+d*l,y-3-max(0,4-abs(k)*2)};}
 }
 if(t==2){knee={x+i*6,y-8};f={x+i*6,y-2};}
 leg(p+V{i*d*2,1},knee,f,t,d,a.skin,i<0);
 }
 for(int i:{-1,1}){
 V start=s+V{i*4,1};
 V elbow=s+V{i*7,5},hand=s+V{i*6,8};
 if(moving){elbow.x+=stride*d/3;hand.x+=stride*d/2;hand.y-=abs(stride);}
 if(kicking){elbow=s+V{i*7,2};hand=s+V{i*10,1};}
 if(t==2){elbow=s+V{i*7,2-lift};hand=s+V{i*9,4-lift*2};}
 arm(start,elbow,hand,t,a.skin);
 }
 panel(p.x-5,p.y-2,11,6,ink,1);box(p.x-4,p.y,9,3,t<2?shine:0x564e80);
 panel(s.x-6,s.y-1,13,11,ink,2);panel(s.x-5,s.y,11,9,darkBody[t],1);
 box(s.x-4,s.y,9,8,colorBody[t]);box(s.x-4,s.y,8,1,litBody[t]);
 box(s.x-2,s.y,5,1,shine);box(s.x-1,s.y+1,3,1,shine);
 shirtNumber(s.x,s.y+2,a.id,(t<2&&((colorBody[t]>>8)&255)>168)?0x173773:shine);
 head(h,d,a.skin,a.hair);
}
V key(vector<Pt> p){auto v=interp(p,N-bike+277);return {v.x,v.y};}
void bicycle(int x,int y,const Player &a){
 V origin{x,y};
 V hip=origin+key({{267,0,-13},{270,0,-10},{273,0,-17},{277,0,-21},{280,0,-17},{284,-1,-7},{287,0,-4},{293,0,-5},{298,0,-8},{303,0,-13}});
 V torso=key({{267,0,-8},{270,2,-8},{273,5,-7},{275,8,-4},{277,9,1},{279,8,4},{282,7,5},{286,9,0},{290,8,-2},{295,5,-7},{299,2,-8},{303,0,-8}});
 V s=hip+torso,h=s+V{R(torso.x*.8),R(torso.y*.8)};
 V farK=origin+key({{267,-3,-7},{270,-6,-9},{273,-8,-20},{275,-9,-25},{277,-8,-23},{280,-6,-12},{284,-7,-6},{290,-6,-5},{296,-5,-8},{303,-3,-7}});
 V farF=origin+key({{267,-4,-2},{270,-10,-4},{273,-15,-25},{275,-16,-30},{277,-16,-19},{280,-14,-12},{284,-14,-4},{290,-13,-2},{296,-9,-2},{303,-5,-2}});
 V nearK=origin+key({{267,3,-6},{270,3,-6},{273,4,-9},{275,-2,-25},{277,-5,-30},{280,-9,-21},{284,-6,-9},{290,-5,-8},{296,3,-10},{303,3,-6}});
 V nearF=origin+key({{267,4,-2},{270,5,-2},{273,9,-3},{275,2,-32},{277,-11,-38},{280,-18,-20},{284,-13,-10},{290,-11,-3},{296,5,-2},{303,4,-2}});
 leg(hip,farK,farF,a.type,-1,a.skin,true);
 for(int i:{-1,1}){
 V elbow=s+V{-i*torso.y*3/4,i*torso.x*3/4+2};
 V hand=elbow+V{-3,i*3+1};
 elbow.y=min(y-2,elbow.y);hand.y=min(y-2,hand.y);
 arm(s,elbow,hand,a.type,a.skin);
 }
 stick(hip,s,ink,12);stick(hip,s,colorBody[a.type],10);stick(hip+V{0,-3},s+V{0,-3},litBody[a.type],2);
 leg(hip,nearK,nearF,a.type,-1,a.skin);
 shirtNumber((s.x+hip.x)/2,(s.y+hip.y)/2-2,a.id,shine);
 head(h,-1,a.skin,a.hair,torso.x>=6?2:0);
}
vector<Pt> cameras,control;
struct Pass{int t,x,y,z,arc;};
vector<Pass> plays;
V ballPos(int n,int &yy){
 for(int i=1;i<int(plays.size());i++)if(n<=plays[i].t){
 auto a=plays[i-1],b=plays[i];double t=(n-a.t)/double(b.t-a.t);
 yy=R(a.y*(1-t)+b.y*t);
 return {R(a.x*(1-t)+b.x*t)-cam,yy-R(a.z*(1-t)+b.z*t+4*a.arc*t*(1-t))};
 }return{0,0};
}
void matchball(){
 int ground;V q=ballPos(N,ground);
 int x=q.x,y=q.y;
 if(N>=strike && N<=strike+3){
 int tmp;auto impact=ballPos(strike,tmp);
 int len=4+(N-strike)*3;
 for(int a=0;a<8;a++){
 double t=a*.7854;
 line(impact.x+R(cos(t)*len),impact.y+R(sin(t)*len),impact.x+R(cos(t)*(len+3)),impact.y+R(sin(t)*(len+3)),a%2?shine:gold);
 }}
 if(N>strike&&N<min(strike+20,finish)){
 for(int i=0;i<3;i++){
 int g=0;V z=ballPos(N-1,g);
 line(x-4,y+2*i-2,x-13-(i==1?7:0),y+2*i-2+2*(z.y-y),i==1?shine:gold);
 }}
 panel(x-4,y-4,9,9,ink,3);panel(x-3,y-3,7,7,amber,2);
 panel(x-3,y-3,6,6,gold,2);
 box(x-2,y-2,2,1,shine);dot(x-2,y-1,shine);
 for(int i=0;i<3;i++){double t=N*.48+i*2.094;dot(x+R(2.7*cos(t)),y+R(2.7*sin(t)),ink);}
 box(x-1,y,2,2,0x603630);
}
void foreground(){
 box(0,291,W,2,chalk);box(0,300,W,4,ink);box(0,301,W,1,0x99aad3);
 box(0,304,W,16,0x28304b);
 for(int row=0;row<2;row++){
 int off=cam*(10+row)/8;
 for(int i=-2;i<20;i++){
 int h=rnd(i+off/11+row*52);int x=i*11-off%11+row*5,y=312+9*row-((h+N/5)%4==0?2:0);
 int c=h%4==0?shine:h%5==0?0x425e9e:0xe72246;
 if(N>=scored||h%4==2){
 int height=6+(N>=scored?3:0)+(N/3+h)%3;
 for(int j:{1,-1}){box(x+5*j-1,y-height,3,height+1,ink);box(x+5*j,y-height+1,1,height-2,0xffbf81);}
 if(h%2==0){
 box(x-6,y-height-2,13,3,ink);box(x-6,y-height-2,13,2,red);for(int k=-5;k<=5;k+=5)box(x+k,y-height-2,2,2,shine);
 }}
 panel(x-5,y,11,8,ink,2);box(x-4,y+1,9,6,c);
 panel(x-4,y-7,9,9,ink,2);panel(x-3,y-6,7,5,hairC[h%4],1);
 if(h%3==0){box(x-4,y-5,9,2,red);box(x-4,y-4,9,1,shine);}
 }}
}
void play(int n){
 // Text keeps video time n. Everything on the pitch uses N, which runs at a third of the speed in a replay.
 int slow=3*(replayB-replayA);
 N=n<again?n:n<again+slow?replayA+(n-again)/3:replayB+n-again-slow;
 cam=interp(cameras,N).x;
 stadium();pitch();net(false);
 int g;auto ballxy=ballPos(n,g);oval(ballxy.x,g,4,1,0x0d623e);
 vector<pair<int,int>> depth;
 for(int i=0;i<int(team.size());i++){
 auto p=interp(team[i].path,N);
 if(p.x<cam-30||p.x>cam+210)continue;
 depth.emplace_back(p.y,i);oval(p.x-cam,p.y+1,10,3,0x107548);oval(p.x-cam,p.y+1,7,2,0x0e553f);
 }
 sort(depth.begin(),depth.end());
 int active=-1;
 for(auto p:control)if(p.n<=N)active=p.x;
 for(auto [y,i]:depth){
 auto &a=team[i];
 auto p=interp(a.path,N),l=interp(a.path,max(0,N-3)),u=interp(a.path,min(endTick,N+3));
 int x=p.x-cam,d=a.dir;
 if(i==bikeId&&N>=bike-10&&N<=bike+26){bicycle(x,y,a);continue;}
 int k=99;
 for(int t:a.kick)if(abs(N-t)<abs(k))k=N-t;
 if(abs(u.x-l.x)>2)d=u.x>l.x?1:-1;
 if(abs(k)<=5){int gy;auto target=ballPos(min(endTick,N-k+3),gy);d=target.x<x?-1:1;}
 airborne=i==headId&&abs(N-headTick)<11;
 if(airborne)y-=R(16*cos((N-headTick)*M_PI/22));
 if(a.type==side&&N>scored+8)y-=R(abs(5*sin((N+a.id*3)*.3))); // celebrate
 if(a.type==2)d=N>=finish?1:-1;
 upright(a,x,y,d,airborne||abs(l.x-u.x)+abs(l.y-u.y)>3&&a.type!=2,k);
 if(i==active&&N<min(strike+2,finish)&&!(i==headId&&abs(N-headTick)<9)){
 int v=y-44+R(sin(N*.3));
 for(int j=0;j<7;j++)box(x-6+j,v+j,13-2*j,1,ink);
 for(int j=1;j<5;j++)box(x-5+j,v+j,11-2*j,1,j==1?shine:j<4?gold:amber);
 }
 }
 net(true);matchball();
 foreground();if(n<scored)meter(n);goal(n);scoreboard(n);story(n);callout(n);
}
// Read numeric tracks and validated single-token labels from the Python planner.
void readPoints(vector<Pt>&v){
 int m;cin>>m;for(int j=0;j<m&&cin;j++){Pt p;cin>>p.n>>p.x>>p.y;v.push_back(p);}
}
// An underscore stands for a space, and a lone one for no text.
string words(){string s;cin>>s;if(s=="_")return "";replace(s.begin(),s.end(),'_',' ');return s;}
bool load(){
 int count;
 if(!(cin>>frames>>fps>>endTick>>home>>away>>first>>second>>side>>half>>elapsed
     >>kit0>>kit1>>strike>>finish>>scored>>bike>>bikeId>>headTick>>headId>>caption))return false;
 replace(caption.begin(),caption.end(),'_',' ');
 if(caption==" ")caption="_";
 cin>>showBoard>>showPower>>again>>replayA>>replayB>>count;
 for(int j=0;j<count&&cin;j++){Story a;cin>>a.from>>a.to>>a.a>>a.b;a.big=words();a.top=words();a.low=words();stories.push_back(a);}
 cin>>count;
 for(int j=0;j<count&&cin;j++){Callout a;cin>>a.at>>a.y;a.top=words();a.low=words();callouts.push_back(a);}
 colorBody[0]=kit0;colorBody[1]=kit1;
 for(int i=0;i<2;i++){
  darkBody[i]=(colorBody[i]&0xfefefe)>>1;
  litBody[i]=darkBody[i]+0x7f7f7f;
 }
 readPoints(cameras);readPoints(control);readPoints(charges);
 cin>>count;
 for(int j=0;j<count&&cin;j++){Pass a;cin>>a.t>>a.x>>a.y>>a.z>>a.arc;plays.push_back(a);}
 cin>>count;
 for(int j=0;j<count&&cin;j++){
  Player a;int k;
  cin>>a.type>>a.id>>a.skin>>a.hair>>a.dir;readPoints(a.path);
  cin>>k;for(int z=0;z<k&&cin;z++){int tick;cin>>tick;a.kick.push_back(tick);}
  team.push_back(a);
 }
 if(replayA<0||replayB<replayA||replayB>endTick||again<replayB)return false;
 return cin&&plays.size()>=2&&cameras.size()>=2;
}
#ifndef ARCADE
int main(){
 if(!load())return 2;
 for(int i=0;i<frames;i++){
  play(min(endTick,R(i*25/fps)));
  if(fwrite(out,sizeof(out),1,stdout)!=1)return 3;
 }
}
#endif
