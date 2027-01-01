// Pixel-art filter over the real footage plus the game overlay from sprites.cpp.
// Usage: arcade scene.dat WIDTH < rgb24 frames of WIDTH x 1920 > rgb24 frames of 540 x 960
#define ARCADE
#include "sprites.cpp"
#include <fstream>
struct Pixel{int r,g,b,y;bool turf,ball;};
// The footage is read at twice the size of the drawn pixels.
const int FINER=2;
// The picture has 270 x 480 blocks. Text and markers keep the 180 x 320 grid, so they stay large. BLOCK is samples per text pixel.
const int PW=270,PH=480;
const int GW=PW*FINER,GH=PH*FINER,IH=GH*2,IW=GW*2,BLOCK=GH/H;
Pixel grid[GH][GW];
vector<RGB> input;
int inW,turfShift=0;
bool turfKnown=false;
int sq(int v){return v*v;}
// Greenish shorts, seats and jackets are not grass. Keep areas reaching the bottom edge, and side areas that are large or low.
void keepPitch(){
 static bool seen[GH][GW];fill(&seen[0][0],&seen[0][0]+GH*GW,false);
 vector<pair<int,int>> area;vector<pair<int,vector<pair<int,int>>>> cut;double sum[3]={};long kept=0;
 for(int y=0;y<GH;y++)for(int x=0;x<GW;x++)if(grid[y][x].turf&&!seen[y][x]){
  area.assign(1,{x,y});seen[y][x]=true;bool low=false,open=false;int deepest=0;
  for(size_t k=0;k<area.size();k++)for(auto [dx,dy]:{pair<int,int>{1,0},{-1,0},{0,1},{0,-1}}){
   int u=area[k].first+dx,v=area[k].second+dy;
   if(v>=GH)low=true;
   deepest=max(deepest,v);
   if(u<0||u>=GW)open=true;
   if(u>=0&&u<GW&&v>=0&&v<GH&&grid[v][u].turf&&!seen[v][u]){seen[v][u]=true;area.push_back({u,v});}
  }
  if((low&&area.size()>=60*BLOCK*BLOCK)||(open&&area.size()>=(deepest>GH*3/4?60:1500)*BLOCK*BLOCK)){
   for(auto [u,v]:area){auto&q=grid[v][u];sum[0]+=q.r;sum[1]+=q.g;sum[2]+=q.b;kept++;}
   continue;
  }
  for(auto [u,v]:area)grid[v][u].turf=false;
  if(area.size()>=20)cut.push_back({deepest,area});
 }
 // Grass framed by legs or a ball is cut off from the pitch, but has its colour.
 for(auto&[deepest,a]:cut){
  double own[3]={};for(auto [u,v]:a){auto&q=grid[v][u];own[0]+=q.r;own[1]+=q.g;own[2]+=q.b;}
  double gap=0;for(int c=0;c<3;c++)gap+=kept?abs(own[c]/a.size()-sum[c]/kept):999;
  if(gap<(deepest>GH/2?50:30))for(auto [u,v]:a)grid[v][u].turf=true;
 }
}
void sample(int left){
 for(int y=0;y<GH;y++)for(int x=0;x<GW;x++){
  int r=0,g=0,b=0,yel=0;
  // Beyond a wide picture, repeat its edge so the grass still counts as reaching the bottom.
  const int row=max(band*BLOCK,min((H-low)*BLOCK-1,y));
  for(int dy=0;dy<2;dy++)for(int dx=0;dx<2;dx++){
   RGB a=input[(row*2+dy)*inW+left+x*2+dx];
   r+=a.r;g+=a.g;b+=a.b;
   yel+=(a.r>184&&a.g>165&&a.g-a.b>79&&a.r-a.b>88);
  }
  r/=4;g/=4;b/=4;
  bool ball=yel>=2||(r>178&&g>163&&b<93&&r>=g-1);
  bool turf=g-b>=30&&r<=g+6&&r>=g-60&&!ball&&g<192;
  grid[y][x]={r,g,b,(3*r+6*g+b)/10,turf,ball};
 }
 keepPitch();
 int hist[256]={},turfs=0;
 for(auto&row:grid)for(auto&p:row)if(p.turf){hist[p.g]++;turfs++;}
 // Match any stadium's grass to the same game green. Jump at cuts, otherwise ease to avoid flicker.
 if(turfs>GH*GW/20){
  int med=0;for(int seen=0;med<255&&(seen+=hist[med])<turfs/2;)med++;
  int want=137-med;
  turfShift=!turfKnown||abs(want-turfShift)>20?want:turfShift+(want-turfShift)/6;
  turfKnown=true;
 }
}
const int ZOOM=3,FINE=H*ZOOM/PH,CELL=FINER;
// Untouched overlay pixels show the picture below.
RGB view[H*ZOOM][W*ZOOM];
const RGB CLEAR={1,2,3};
bool same(RGB a,RGB b){return a.r==b.r&&a.g==b.g&&a.b==b.b;}
const int retroPal[]={0x0c1026,0x232a52,0x565d8a,0xaab4dc,0xf4f7ff,0x7a1230,0xe0283c,0xffd23a,
0x3a1f33,0x8c4a34,0xe09a66,0xffcfa0,0x2346b8,0x5aa8ff,
// Close-ups need hair, shaded skin, folds in a kit, neutral greys and a goalkeeper's green.
0x1c1518,0x35211d,0x603a2a,0xb87048,0xf2b584,0x343743,0x7d818f,0xcdd1da,
0x152a78,0x3866dc,0xa81d2c,0xb98a22,0xf28c2c,0x8fd63a,0x55902c
};
const int turfDark=0x1f6b48,turfMid=0x389a48,turfLight=0x4db151,outline=0x0c1026;
int retroColor(Pixel p,bool onPitch){
 // Dark kits would sink to black. Brighten small figures that have grass on both sides.
 int peak=max({p.r,p.g,p.b});
 // Black boots and hair pick up a green cast from the grass.
 if(peak<78&&p.g>=p.r&&p.g>p.b)p.r=p.g=p.b=peak=p.y;
 if(onPitch&&peak>34&&peak<100){double k=min(1.9,125./peak);p.r*=k;p.g*=k;p.b*=k;p.y*=k;}
 int v=max(1,p.y),top=max({p.r,p.g,p.b}),chroma=top-min({p.r,p.g,p.b});
 // Push the dim crowd back and lift lit players. Greys lose their tint, colours gain strength, faces keep their shading.
 double lift=top<78?.5+top*.0075:min(1.12,1.085+(top-78)*.004),sat=chroma<16?.35:top<78?1.05:1.35;
 auto f=[&](int c){return max(0,min(255,int((v+(c-v)*sat)*lift)));};
 int r=f(p.r),g=f(p.g),b=f(p.b),d=1<<30,best=0;
 for(int c:retroPal){
  RGB a=rgb(c);int dr=r-a.r,dg=g-a.g,db=b-a.b,l=(3*dr+6*dg+db)/10;
  int e=2*sq(dr-l)+sq(dg-l)+2*sq(db-l)+3*sq(l);
  if(e<d){d=e;best=c;}
 }
 return best;
}
// Chalk lines are thin, so they are brighter than the grass on both sides. The edge of a shadow, or grass beside a dark head, is not.
bool thin(int x,int y){
 auto rise=[&](int dx,int dy){return grid[y][x].g-max(grid[max(0,y-dy)][max(0,x-dx)].g,grid[min(GH-1,y+dy)][min(GW-1,x+dx)].g);};
 return max(rise(5*BLOCK,0),rise(0,5*BLOCK))>11;
}
int vivid(int c){RGB a=rgb(c);return max({a.r,a.g,a.b})-min({a.r,a.g,a.b});}
// Paint players and crowd as flat areas with firm edges: each point takes the calmest patch beside it.
int grassL[GH][GW],grassR[GH][GW]; // distance to the grass on each side
void flatten(){
 static Pixel from[GH][GW];copy(&grid[0][0],&grid[0][0]+GH*GW,&from[0][0]);
 for(int y=0;y<GH;y++)for(int x=0;x<GW;x++)if(!from[y][x].turf){
  const int r=grassL[y][x]+grassR[y][x]<12*BLOCK?1:3; // distant players keep their detail
  double calm=1e18;
  for(int side=0;side<4;side++){
   int n=0,c[3]={};long y1=0,y2=0;
   for(int j=0;j<=r;j++)for(int i=0;i<=r;i++){
    int u=x+(side&1?i:-i),v=y+(side&2?j:-j);
    if(u<0||v<0||u>=GW||v>=GH||from[v][u].turf)continue;
    auto&q=from[v][u];n++;c[0]+=q.r;c[1]+=q.g;c[2]+=q.b;y1+=q.y;y2+=q.y*q.y;
   }
   double spread=double(y2)/n-sq(y1)/double(n)/n+(r+1)*(r+1)*4./n;
   if(spread<calm){calm=spread;auto&q=grid[y][x];q.r=c[0]/n;q.g=c[1]/n;q.b=c[2]/n;q.y=y1/n;}
  }
 }
}
// Average shade of the grass around each block, so mowing stripes become clean areas.
void grassShade(const int (&shade)[PH][PW],const bool (&pitch)[PH][PW],int (&around)[PH][PW]){
 static long sum[PH+1][PW+1],num[PH+1][PW+1];
 for(int y=0;y<PH;y++)for(int x=0;x<PW;x++){
  sum[y+1][x+1]=(pitch[y][x]?shade[y][x]:0)+sum[y][x+1]+sum[y+1][x]-sum[y][x];
  num[y+1][x+1]=pitch[y][x]+num[y][x+1]+num[y+1][x]-num[y][x];
 }
 for(int y=0;y<PH;y++)for(int x=0;x<PW;x++){
  int a=max(0,x-10),b=min(PW,x+11),c=max(0,y-10),d=min(PH,y+11);
  long n=num[d][b]-num[c][b]-num[d][a]+num[c][a];
  around[y][x]=n?(sum[d][b]-sum[c][b]-sum[d][a]+sum[c][a])/n:0;
 }
}
// Specks of a few blocks inside the grass are noise, unless they are bright like a ball or a sock.
void clearSpecks(int (&cell)[PH][PW],bool (&pitch)[PH][PW]){
 static bool seen[PH][PW];fill(&seen[0][0],&seen[0][0]+PH*PW,false);
 vector<pair<int,int>> area;
 for(int y=0;y<PH;y++)for(int x=0;x<PW;x++)if(!pitch[y][x]&&!seen[y][x]){
  area.assign(1,{x,y});seen[y][x]=true;bool keep=false;
  for(size_t k=0;k<area.size();k++){
   auto [px,py]=area[k];RGB a=rgb(cell[py][px]);keep|=a.r+a.g+a.b>560||a.r>220;
   for(auto [dx,dy]:{pair<int,int>{1,0},{-1,0},{0,1},{0,-1}}){
    int u=px+dx,v=py+dy;
    if(u<0||v<0||u>=PW||v>=PH)keep=true;
    else if(!pitch[v][u]&&!seen[v][u]){seen[v][u]=true;area.push_back({u,v});}
   }
  }
  if(!keep&&area.size()<14)for(auto [u,v]:area){pitch[v][u]=true;cell[v][u]=turfMid;}
 }
}
// Worn grass and compression leave many short white dashes. Pitch markings are few and long.
void clearDashes(bool (&chalky)[PH][PW]){
 static bool seen[PH][PW];fill(&seen[0][0],&seen[0][0]+PH*PW,false);
 vector<vector<pair<int,int>>> small;size_t dashes=0,total=0;
 for(int y=0;y<PH;y++)for(int x=0;x<PW;x++)if(chalky[y][x]&&!seen[y][x]){
  vector<pair<int,int>> area{{x,y}};seen[y][x]=true;
  for(size_t k=0;k<area.size();k++){
   auto [px,py]=area[k];
   for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){
    int u=px+i,v=py+j;
    if(u>=0&&v>=0&&u<PW&&v<PH&&chalky[v][u]&&!seen[v][u]){seen[v][u]=true;area.push_back({u,v});}
   }
  }
  total+=area.size();
  if(area.size()<38){small.push_back(area);dashes+=area.size();}
 }
 for(auto&a:small)if(a.size()<6||(small.size()>40&&dashes*2>total))for(auto [u,v]:a)chalky[v][u]=false;
}
void retro(){
 static int cell[PH][PW],flat[PH][PW],shade[PH][PW],around[PH][PW];static bool pitch[PH][PW];
 const int all=CELL*CELL,reach=22*BLOCK;
 for(int y=0;y<GH;y++){
  for(int x=0;x<GW;x++)grassL[y][x]=grid[y][x].turf?0:x?grassL[y][x-1]+1:GW;
  for(int x=GW-1;x>=0;x--)grassR[y][x]=grid[y][x].turf?0:x<GW-1?grassR[y][x+1]+1:GW;
 }
 static bool chalky[PH][PW];
 for(int y=0;y<PH;y++)for(int x=0;x<PW;x++){
  int t=0,g=0,chalk=0;
  for(int j=0;j<CELL;j++)for(int i=0;i<CELL;i++){
   int u=x*CELL+i,v=y*CELL+j;auto&q=grid[v][u];
   if(q.turf){int s=q.g+turfShift;t++;g+=s;chalk+=s>164&&q.b+turfShift>95&&thin(u,v);}
   else chalk+=q.y>150&&abs(q.r-q.g)<20&&q.g-q.b>4;
  }
  pitch[y][x]=t*2>=all;shade[y][x]=t?g/t:0;chalky[y][x]=pitch[y][x]&&chalk&&t+chalk>=all;
 }
 clearDashes(chalky);flatten();grassShade(shade,pitch,around);
 for(int y=0;y<PH;y++)for(int x=0;x<PW;x++){
  if(pitch[y][x]){
   cell[y][x]=chalky[y][x]?0xf4f7ff:shade[y][x]<around[y][x]-24?turfDark:around[y][x]>140?turfLight:turfMid;
   continue;
  }
  map<int,int> votes;int best=-1;
  for(int j=0;j<CELL;j++)for(int i=0;i<CELL;i++){
   int u=x*CELL+i,v=y*CELL+j;
   if(!grid[v][u].turf)votes[retroColor(grid[v][u],grassL[v][u]+grassR[v][u]<reach)]++;
  }
  for(auto [c,n]:votes){int s=n*1000+vivid(c);if(s>best){best=s;cell[y][x]=c;}}
 }
 clearSpecks(cell,pitch);
 // Replace lone blocks with the most common neighbour so shapes stay flat.
 auto figure=[&](int u,int v){return u>=0&&v>=0&&u<PW&&v<PH&&!pitch[v][u];};
 for(int y=0;y<PH;y++)for(int x=0;x<PW;x++){
  flat[y][x]=cell[y][x];
  map<int,int> near;
  for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++)if((i||j)&&x+i>=0&&y+j>=0&&x+i<PW&&y+j<PH&&pitch[y+j][x+i]==pitch[y][x])near[cell[y+j][x+i]]++;
  if(near[cell[y][x]]>=(cell[y][x]==turfDark?4:pitch[y][x]?1:2))continue;
  int most=0;for(auto [c,n]:near)if(n>most){most=n;flat[y][x]=c;}
 }
 for(int y=0;y<PH;y++)for(int x=0;x<PW;x++){
  int c=flat[y][x];
  if(pitch[y][x]&&c!=0xf4f7ff&&(figure(x-1,y)||figure(x+1,y)||figure(x,y-1)||figure(x,y+1)))c=outline;
  for(int j=0;j<FINE;j++)fill_n(&view[y*FINE+j][x*FINE],FINE,rgb(c));
 }
 fill_n(&out[0][0],W*H,CLEAR);
}
// Quiet panels above and below a wide picture, for the story and callouts.
void bands(){
 for(int y=0;y<H*ZOOM;y++){
  int row=y/ZOOM,edge=row<band?band-1-row:row-(H-low);
  if(row>=band&&row<H-low)continue;
  for(int x=0;x<W*ZOOM;x++)view[y][x]=rgb(edge<1?ink:edge<3?gold:edge<4?ink:(x/16+y/16)%2?0x161c3c:0x1b2247);
 }
}
// Overlay tracks use milliseconds and 0..10000 of the full source frame.
typedef vector<vector<Pt>> Tracks;
bool locate(const Tracks&tracks,int ms,int left,V&at){
 for(auto&t:tracks)if(ms>=t.front().n&&ms<=t.back().n){
  auto p=interp(t,ms);
  at={R((p.x*inW/10000.-left)/2/BLOCK),R(band+p.y*(H-band-low)/10000.)};
  return at.x>=0&&at.x<W&&at.y>=0&&at.y<H;
 }
 return false;
}
// Pull an approximate ball position onto a small bright blob surrounded by grass.
V snap(V p){
 auto at=[](int x,int y)->Pixel&{return grid[y*BLOCK][x*BLOCK];};
 int best=82;V hit=p;
 for(int y=max(4,p.y-8);y<=min(H-5,p.y+8);y++)for(int x=max(4,p.x-8);x<=min(W-5,p.x+8);x++){
  if(at(x,y).turf&&at(x,y).y<150)continue;
  int d=sq(x-p.x)+sq(y-p.y);if(d>=best||at(x,y).y<130)continue;
  int ring=0;
  for(int i=-4;i<=4;i++)ring+=at(x+i,y-4).turf+at(x+i,y+4).turf+at(x-4,y+i).turf+at(x+4,y+i).turf;
  if(ring>=33){best=d;hit={x,y};}
 }
 return hit;
}
void football(V p,int n){
 int x=p.x,y=p.y;
 panel(x-3,y-3,7,7,ink,2);panel(x-2,y-2,5,5,amber,1);
 panel(x-2,y-2,5,4,gold,1);box(x-1,y-2,2,1,shine);box(x-2,y-1,2,1,shine);
 dot(x+1,y+1,0xad511b);dot(x+(n/2%3)-1,y,0x8d501d);
}
void cursor(V p,int n){
 int y=p.y-10+R(sin(n*.32));
 for(int j=0;j<7;j++)box(p.x-6+j,y+j,13-2*j,1,ink);
 for(int j=1;j<5;j++)box(p.x-5+j,y+j,11-2*j,1,j==1?0xffffb0:j<4?gold:amber);
}
// Cover a readable name on a shirt or screen, so viewers can guess.
void secret(V p){
 panel(p.x-35,p.y-21,70,42,ink,4);panel(p.x-34,p.y-20,68,40,gold,3);panel(p.x-32,p.y-18,64,36,blue,2);
 label(p.x-25,p.y-9,"???",ink,3,3);label(p.x-25,p.y-10,"???",gold,3,3);
}
int main(int argc,char**argv){
 if(argc!=3&&argc!=5)return 2;
 if(argc==5){band=atoi(argv[3]);low=atoi(argv[4]);}
 if(band<0||low<0||band+low>H*2/3)return 2;
 ifstream scene(argv[1]);inW=atoi(argv[2]);
 if(!scene||inW<IW||inW>IH*4)return 2;
 cin.rdbuf(scene.rdbuf());
 if(!load())return 2;
 vector<Pt> focus;Tracks balls,cursors,hides;
 readPoints(focus);
 for(Tracks*t:{&balls,&cursors,&hides}){int m=0;cin>>m;for(int i=0;i<m&&cin;i++){t->emplace_back();readPoints(t->back());}}
 if(!cin)return 2;
 meterY=244;goalY=163;
 if(band){meterY=H-low-20;goalY=showBoard?band+20:storyY+7;}
 input.resize(inW*IH);
 int missing=0,hold=max(1,R(fps/15));
 for(int i=0;i<frames;i++){
  // A variable-rate source can end a few frames early. Hold the last picture, but reject a real gap.
  if(missing||fread(input.data(),sizeof(RGB),input.size(),stdin)!=input.size()){
   if(!i||++missing>fps/4+1)return 4;
  }
  // Old games redraw slowly. Repeating a picture also stops blocks from crawling.
  if(i%hold){if(fwrite(view,sizeof(view),1,stdout)!=1)return 3;continue;}
  int ms=R(i*1000/fps),n=min(endTick,R(i*25/fps));
  double centre=focus.empty()?5000:ms<focus.front().n?focus.front().x:ms>focus.back().n?focus.back().x:interp(focus,ms).x;
  int left=max(0,min(inW-IW,R((centre*inW/10000-IW/2)/2)*2));
  sample(left);retro();bands();
  V p;
  if(locate(cursors,ms,left,p))cursor(p,n);
  if(locate(balls,ms,left,p))football(snap(p),n);
  // Keep covering a name whose centre has just left the picture.
  p={-999,-999};locate(hides,ms,left,p);secret(p);
  if(n<scored)meter(n);
  goal(n);scoreboard(n);story(n);callout(n);
  for(int y=0;y<H*ZOOM;y++)for(int x=0;x<W*ZOOM;x++)if(!same(out[y/ZOOM][x/ZOOM],CLEAR))view[y][x]=out[y/ZOOM][x/ZOOM];
  if(fwrite(view,sizeof(view),1,stdout)!=1)return 3;
 }
}
