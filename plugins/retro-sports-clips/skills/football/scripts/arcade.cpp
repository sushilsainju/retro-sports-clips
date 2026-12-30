// Pixel-art filter over the real footage plus the game overlay from sprites.cpp.
// Usage: arcade scene.dat WIDTH < rgb24 frames of WIDTH x 640 > rgb24 frames of 540 x 960
#define ARCADE
#include "sprites.cpp"
#include <fstream>
struct Pixel{int r,g,b,y;bool turf,ball;};
const int IH=H*2,IW=W*2;
Pixel grid[H][W];
vector<RGB> input;
int inW,turfShift=0;
bool turfKnown=false;
int sq(int v){return v*v;}
// Greenish shorts, seats and jackets are not grass. Keep areas reaching the bottom edge, and side areas that are large or low.
void keepPitch(){
 static bool seen[H][W];fill(&seen[0][0],&seen[0][0]+H*W,false);
 vector<pair<int,int>> area;
 for(int y=0;y<H;y++)for(int x=0;x<W;x++)if(grid[y][x].turf&&!seen[y][x]){
  area.assign(1,{x,y});seen[y][x]=true;bool low=false,open=false;int deepest=0;
  for(size_t k=0;k<area.size();k++)for(auto [dx,dy]:{pair<int,int>{1,0},{-1,0},{0,1},{0,-1}}){
   int u=area[k].first+dx,v=area[k].second+dy;
   if(v>=H)low=true;
   deepest=max(deepest,v);
   if(u<0||u>=W)open=true;
   if(u>=0&&u<W&&v>=0&&v<H&&grid[v][u].turf&&!seen[v][u]){seen[v][u]=true;area.push_back({u,v});}
  }
  if(!(low&&area.size()>=60)&&!(open&&area.size()>=(deepest>H*3/4?60:1500)))for(auto [u,v]:area)grid[v][u].turf=false;
 }
}
void sample(int left){
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){
  int r=0,g=0,b=0,yel=0;
  for(int dy=0;dy<2;dy++)for(int dx=0;dx<2;dx++){
   RGB a=input[(y*2+dy)*inW+left+x*2+dx];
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
 if(turfs>H*W/20){
  int med=0;for(int seen=0;med<255&&(seen+=hist[med])<turfs/2;)med++;
  int want=137-med;
  turfShift=!turfKnown||abs(want-turfShift)>20?want:turfShift+(want-turfShift)/6;
  turfKnown=true;
 }
}
// Retro look: 135 x 240 blocks, a 14-colour console palette, flat shapes and dark outlines.
const int CW=135,CH=240,ZOOM=3,BLOCK=W*ZOOM/CW,CELL=2;
// The overlay keeps its own 180 x 320 grid. Untouched overlay pixels show the picture below.
RGB view[H*ZOOM][W*ZOOM];
const RGB CLEAR={1,2,3};
bool same(RGB a,RGB b){return a.r==b.r&&a.g==b.g&&a.b==b.b;}
const int retroPal[]={0x0c1026,0x232a52,0x565d8a,0xaab4dc,0xf4f7ff,0x7a1230,0xe0283c,0xffd23a,
0x3a1f33,0x8c4a34,0xe09a66,0xffcfa0,0x2346b8,0x5aa8ff};
const int turfDark=0x175443,turfMid=0x2ba750,turfLight=0x3bb852;
int retroColor(Pixel p,bool onPitch){
 // Dark kits would sink to black. Brighten small figures that have grass on both sides.
 int peak=max({p.r,p.g,p.b});
 if(onPitch&&peak>34&&peak<100){double k=min(1.9,125./peak);p.r*=k;p.g*=k;p.b*=k;p.y*=k;}
 int v=max(1,p.y),top=max({p.r,p.g,p.b}),chroma=top-min({p.r,p.g,p.b});
 // Push the dim crowd back and lift lit players. Greys lose their tint, colours gain strength.
 double lift=top<78?.5+top*.0075:min(1.3,1.085+(top-78)*.004),sat=chroma<34&&v>85?.35:top<78?1.05:1.6;
 auto f=[&](int c){return max(0,min(255,int((v+(c-v)*sat)*lift)));};
 int r=f(p.r),g=f(p.g),b=f(p.b),d=1<<30,best=0;
 for(int c:retroPal){
  RGB a=rgb(c);int dr=r-a.r,dg=g-a.g,db=b-a.b,l=(3*dr+6*dg+db)/10;
  int e=2*sq(dr-l)+sq(dg-l)+2*sq(db-l)+3*sq(l);
  if(e<d){d=e;best=c;}
 }
 return best;
}
// Chalk lines are thin. A sunlit stripe of grass is as bright as its surroundings.
bool thin(int x,int y){
 auto rise=[&](int dx,int dy){return 2*grid[y][x].g-grid[max(0,y-dy)][max(0,x-dx)].g-grid[min(H-1,y+dy)][min(W-1,x+dx)].g;};
 return max(rise(5,0),rise(0,5))>22;
}
int vivid(int c){RGB a=rgb(c);return max({a.r,a.g,a.b})-min({a.r,a.g,a.b});}
void retro(){
 const int all=CELL*CELL;
 static int cell[H][W],flat[H][W];static bool pitch[H][W];
 const int reach=22;
 static int left[H][W],right[H][W];
 for(int y=0;y<H;y++){
  for(int x=0;x<W;x++)left[y][x]=grid[y][x].turf?0:x?left[y][x-1]+1:W;
  for(int x=W-1;x>=0;x--)right[y][x]=grid[y][x].turf?0:x<W-1?right[y][x+1]+1:W;
 }
 for(int y=0;y<CH;y++)for(int x=0;x<CW;x++){
  int t=0,shade=0,chalk=0;map<int,int> votes;
  const int gx=x*W/CW,gy=y*H/CH;
  for(int j=0;j<CELL;j++)for(int i=0;i<CELL;i++){
   auto&q=grid[gy+j][gx+i];
   if(q.turf){int g=q.g+turfShift;t++;shade+=g;chalk+=g>164&&q.b+turfShift>95&&thin(gx+i,gy+j);}
   else{int u=gx+i,v=gy+j;votes[retroColor(q,left[v][u]+right[v][u]<reach)]++;chalk+=q.y>150&&abs(q.r-q.g)<20&&q.g-q.b>4;}
  }
  pitch[y][x]=t*2>=all;
  if(pitch[y][x]){cell[y][x]=chalk&&t+chalk>=all?0xf4f7ff:shade/t>144?turfLight:turfMid;continue;}
  int best=-1;
  for(auto [c,n]:votes){int s=n*1000+vivid(c);if(s>best){best=s;cell[y][x]=c;}}
 }
 // Replace lone blocks with the most common neighbour so shapes stay flat.
 auto figure=[&](int u,int v){return u>=0&&v>=0&&u<CW&&v<CH&&!pitch[v][u];};
 for(int y=0;y<CH;y++)for(int x=0;x<CW;x++){
  flat[y][x]=cell[y][x];
  map<int,int> near;
  for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++)if((i||j)&&x+i>=0&&y+j>=0&&x+i<CW&&y+j<CH&&pitch[y+j][x+i]==pitch[y][x])near[cell[y+j][x+i]]++;
  if(near[cell[y][x]]>=(pitch[y][x]?1:2))continue;
  int most=0;for(auto [c,n]:near)if(n>most){most=n;flat[y][x]=c;}
 }
 for(int y=0;y<CH;y++)for(int x=0;x<CW;x++){
  int c=flat[y][x];
  if(pitch[y][x]&&c!=0xf4f7ff&&(figure(x-1,y)||figure(x+1,y)||figure(x,y-1)||figure(x,y+1)))c=turfDark;
  for(int j=0;j<BLOCK;j++)fill_n(&view[y*BLOCK+j][x*BLOCK],BLOCK,rgb(c));
 }
 fill_n(&out[0][0],W*H,CLEAR);
}
// Overlay tracks use milliseconds and 0..10000 of the full source frame.
typedef vector<vector<Pt>> Tracks;
bool locate(const Tracks&tracks,int ms,int left,V&at){
 for(auto&t:tracks)if(ms>=t.front().n&&ms<=t.back().n){
  auto p=interp(t,ms);
  at={R((p.x*inW/10000.-left)/2),R(p.y*H/10000.)};
  return at.x>=0&&at.x<W&&at.y>=0&&at.y<H;
 }
 return false;
}
// Pull an approximate ball position onto a small bright blob surrounded by grass.
V snap(V p){
 int best=82;V hit=p;
 for(int y=max(4,p.y-8);y<=min(H-5,p.y+8);y++)for(int x=max(4,p.x-8);x<=min(W-5,p.x+8);x++){
  if(grid[y][x].turf&&grid[y][x].y<150)continue;
  int d=sq(x-p.x)+sq(y-p.y);if(d>=best||grid[y][x].y<130)continue;
  int ring=0;
  for(int i=-4;i<=4;i++)ring+=grid[y-4][x+i].turf+grid[y+4][x+i].turf+grid[y+i][x-4].turf+grid[y+i][x+4].turf;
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
int main(int argc,char**argv){
 if(argc!=3)return 2;
 ifstream scene(argv[1]);inW=atoi(argv[2]);
 if(!scene||inW<IW||inW>IH*4)return 2;
 cin.rdbuf(scene.rdbuf());
 if(!load())return 2;
 vector<Pt> focus;Tracks balls,cursors;
 readPoints(focus);
 for(Tracks*t:{&balls,&cursors}){int m=0;cin>>m;for(int i=0;i<m&&cin;i++){t->emplace_back();readPoints(t->back());}}
 if(!cin)return 2;
 meterY=244;goalY=163;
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
  sample(left);retro();
  V p;
  if(locate(cursors,ms,left,p))cursor(p,n);
  if(locate(balls,ms,left,p))football(snap(p),n);
  if(n<scored)meter(n);
  goal(n);scoreboard(n);
  for(int y=0;y<H*ZOOM;y++)for(int x=0;x<W*ZOOM;x++)if(!same(out[y/ZOOM][x/ZOOM],CLEAR))view[y][x]=out[y/ZOOM][x/ZOOM];
  if(fwrite(view,sizeof(view),1,stdout)!=1)return 3;
 }
}
