// GPL-3.0. ONE SCREEN's battle band and X menu panel, laid out as FullDex's one-screen view lays them out
// (github.com/mamesj/fulldex, GPL-3.0-or-later: frontend/main.cpp, gen5strip.h and bw1.h; the cuts and places below
// are its measurements of the games' touch screens).
//
// HeartGold / SoulSilver / Platinum / Diamond: the message box's rows are two halves, the game's message box at the
// left and its touch buttons at the right (FIGHT over BAG, RUN and POKeMON; the moves two by two). Black / White and
// their sequels: the buttons stand on the message box's band, right of its words. The Gen 5 X menu is a panel of the
// game's own buttons at the right edge, over the world.
//
// Pure (no SDL), so test_band.cpp checks it on every window shape: a layout is a list of faces (pixels made from the
// touch screen, and where each goes in the window) and the boxes a press lands in (a DsPieceLayout).
#pragma once
#include "touch_pieces.h"

struct DsBandFace {
  int piece=-1;                 // the piece it shows (-1: only a picture)
  DsBox box;                    // where it goes, in output pixels
  int w=0,h=0;                  // its picture's size
  std::vector<uint32_t> art;    // ARGB, w x h
  bool shaded=false;            // not the chosen one: darkened
  uint32_t ring=0;              // outlined (ARGB; 0: not)
  bool brackets=false;          // the outline is only its four corners, as Gen 5's cursor
};
struct DsBand {
  DsPieceLayout lay;            // where a press lands
  std::vector<DsBandFace> faces;
  DsBox panel;                  // filled with panelColor under the faces (empty: nothing)
  uint32_t panelColor=0;
  bool panelBorder=false;
  DsBox message;                // the message box's left part (the top screen's columns 0.., rows DS_BAND_Y..), if any
  DsBox messageEdge;            // closing it: its own left edge, mirrored
  bool shown()const{return lay.shown();}
};
constexpr int DS_BAND_Y=144,DS_BAND_H=48,DS_BAND_EDGE=10;

// ---- Gen 5's buttons, as pieces: what a press on each presses. Its screens are told by the battle's memory (Gen 5's
// buttons have no outline to look for), so these have no checks. ----
inline bool ds_band_no_edge(uint32_t){return false;}
namespace ds_band_black {
inline constexpr DsPiece COMMAND[]={
  {70,70,116,36,0,0,nullptr,false,0,0,0},{12,145,56,40,0,1,nullptr,false,0,0,0},
  {100,158,56,30,0,1,nullptr,false,0,0,0},{188,145,56,40,0,1,nullptr,false,0,0,0},
};
inline constexpr DsPiece MOVES[]={
  {0,32,128,48,0,0,nullptr,false,0,0,0},{128,32,128,48,0,0,nullptr,false,0,0,0},
  {0,80,128,48,0,1,nullptr,false,0,0,0},{128,80,128,48,0,1,nullptr,false,0,0,0},
  {190,145,56,40,0,2,nullptr,false,0,0,0},
};
inline constexpr DsPieceScreen SCREENS[]={{"COMMAND",COMMAND,4,nullptr,0},{"MOVES",MOVES,5,nullptr,0}};
inline constexpr DsPieceGame GAME={SCREENS,2,ds_band_no_edge};
}
namespace ds_band_black2 {
inline constexpr DsPiece COMMAND[]={
  {100,60,56,60,0,0,nullptr,false,0,0,0},{8,150,60,36,0,1,nullptr,false,0,0,0},
  {100,158,56,30,0,1,nullptr,false,0,0,0},{188,150,60,36,0,1,nullptr,false,0,0,0},
};
inline constexpr DsPiece MOVES[]={
  {0,32,128,48,0,0,nullptr,false,0,0,0},{128,32,128,48,0,0,nullptr,false,0,0,0},
  {0,80,128,48,0,1,nullptr,false,0,0,0},{128,80,128,48,0,1,nullptr,false,0,0,0},
  {186,150,60,36,0,2,nullptr,false,0,0,0},
};
inline constexpr DsPieceScreen SCREENS[]={{"COMMAND",COMMAND,4,nullptr,0},{"MOVES",MOVES,5,nullptr,0}};
inline constexpr DsPieceGame GAME={SCREENS,2,ds_band_no_edge};
}
// The X menu's six slots, two to a row.
namespace ds_band_xmenu {
inline constexpr DsPiece BLACK[]={
  {3,24,123,41,1,0,nullptr,false,0,0,0},{131,24,123,41,1,0,nullptr,false,0,0,0},
  {3,72,123,41,1,1,nullptr,false,0,0,0},{131,72,123,41,1,1,nullptr,false,0,0,0},
  {3,120,123,41,1,2,nullptr,false,0,0,0},{131,120,123,41,1,2,nullptr,false,0,0,0},
};
inline constexpr DsPiece BLACK2[]={
  {2,22,126,44,1,0,nullptr,false,0,0,0},{130,22,126,44,1,0,nullptr,false,0,0,0},
  {2,70,126,44,1,1,nullptr,false,0,0,0},{130,70,126,44,1,1,nullptr,false,0,0,0},
  {2,118,126,44,1,2,nullptr,false,0,0,0},{130,118,126,44,1,2,nullptr,false,0,0,0},
};
inline constexpr DsPieceScreen BLACK_SCREENS[]={{"XMENU",BLACK,6,nullptr,0}};
inline constexpr DsPieceScreen BLACK2_SCREENS[]={{"XMENU",BLACK2,6,nullptr,0}};
inline constexpr DsPieceGame BLACK_GAME={BLACK_SCREENS,1,ds_band_no_edge};
inline constexpr DsPieceGame BLACK2_GAME={BLACK2_SCREENS,1,ds_band_no_edge};
}

namespace ds_band_detail {
inline uint32_t at(const uint32_t* px,int x,int y){return px[std::clamp(y,0,191)*256+std::clamp(x,0,255)]&0xffffff;}
inline int lum(uint32_t c){return int((c>>16&255)+(c>>8&255)+(c&255))/3;}
inline int apart(uint32_t a,uint32_t b){
  int d=0;for(int sh=0;sh<24;sh+=8)d=std::max(d,std::abs(int(a>>sh&255)-int(b>>sh&255)));return d;
}
// A box in DS pixels of a view whose top left is (ox, oy) at u output pixels each; edges rounded, so neighbours meet.
inline DsBox box(double ox,double oy,double u,double x,double y,double w,double h){
  const int x0=int(std::lround(ox+x*u)),y0=int(std::lround(oy+y*u));
  return {x0,y0,int(std::lround(ox+(x+w)*u))-x0,int(std::lround(oy+(y+h)*u))-y0};
}

// A Gen 4 button's inside on the touch screen: its label is lx0..lx1, its plain columns (one colour a row) tileX..
struct Cut { int sx,sy,sw,sh,lx0,lx1,tileX,tileW; };

// The button as wide as `shape` asks (width over height): its plain colours across it, its own ends, and its label in
// the middle (squeezed only if it's wider than the button).
inline void widen(const uint32_t* px,Cut c,double shape,bool centre,DsBandFace& out){
  out.h=c.sh;out.w=std::clamp(int(std::lround(c.sh*shape)),8,1024);
  out.art.assign(size_t(out.w)*out.h,0);
  auto rowColour=[&](int y){
    uint32_t best=0;int most=0;
    for(int x=c.tileX;x<c.tileX+c.tileW;x++){
      int n=0;const uint32_t col=at(px,x,y);
      for(int k=c.tileX;k<c.tileX+c.tileW;k++)n+=at(px,k,y)==col;
      if(n>most){most=n;best=col;}
    }
    return best;
  };
  std::vector<uint32_t> flat(c.sh);
  for(int y=0;y<c.sh;y++)flat[y]=rowColour(c.sy+y);
  // The label as drawn, in any language: from the first column that isn't plain to the last before the right end's.
  auto plain=[&](int x){for(int y=0;y<c.sh;y++)if(at(px,x,c.sy+y)!=flat[y])return false;return true;};
  if(!centre){
    const int end=c.sx+c.sw;int a=c.tileX+c.tileW;while(a<end && plain(a))a++;
    int r=end-1;while(r>a && !plain(r))r--;
    int e=r;while(e>a && plain(e))e--;
    if(a<end && r>a && e<r){c.lx0=std::min(c.lx0,a);c.lx1=std::max(c.lx1,e+1);}
  }
  auto put=[&](int x,int y,uint32_t v){if(x>=0 && x<out.w)out.art[size_t(y)*out.w+x]=0xff000000u|v;};
  const int lw=c.lx1-c.lx0,shownW=std::min(lw,out.w),lx=(out.w-shownW)/2;
  const bool ends=!centre && out.w>=c.sw;
  for(int y=0;y<c.sh;y++){
    for(int x=0;x<out.w;x++)put(x,y,flat[y]);
    if(ends){
      for(int x=c.sx;x<c.lx0;x++)put(x-c.sx,y,at(px,x,c.sy+y));
      for(int x=c.lx1;x<c.sx+c.sw;x++)put(out.w-(c.sx+c.sw-x),y,at(px,x,c.sy+y));
    }
    for(int x=0;x<shownW;x++)put(lx+x,y,at(px,c.lx0+x*lw/std::max(1,shownW),c.sy+y));
  }
}

// Clears what's joined to the picture's border and near one of its colours (its background), stopping at outlines.
// Nothing is cleared when that would take most of the picture: the background isn't what it looked like.
inline void clear_ground(DsBandFace& f,uint32_t ground,int tolerance,double most){
  std::vector<uint8_t> gone(f.art.size(),0);std::vector<int> stack;size_t n=0;
  auto take=[&](int x,int y){
    if(x<0 || y<0 || x>=f.w || y>=f.h)return;
    const int i=y*f.w+x;if(gone[i] || apart(f.art[i],ground)>tolerance)return;
    gone[i]=1;n++;stack.push_back(i);
  };
  for(int x=0;x<f.w;x++){take(x,0);take(x,f.h-1);}
  for(int y=0;y<f.h;y++){take(0,y);take(f.w-1,y);}
  while(!stack.empty()){
    const int i=stack.back(),x=i%f.w,y=i/f.w;stack.pop_back();
    take(x-1,y);take(x+1,y);take(x,y-1);take(x,y+1);
  }
  if(n>f.art.size()*most)return;
  for(size_t i=0;i<gone.size();i++)if(gone[i])f.art[i]=0;
}
inline void crop(const uint32_t* px,int x,int y,int w,int h,DsBandFace& out){
  out.w=w;out.h=h;out.art.resize(size_t(w)*h);
  for(int j=0;j<h;j++)for(int i=0;i<w;i++)out.art[size_t(j)*w+i]=0xff000000u|at(px,x+i,y+j);
}

// The game's row of party balls (six, 19 pixels apart), three over three, without the background and dark outlines.
inline void party(const uint32_t* px,DsBandFace& out){
  constexpr int BALL=17,GAP=4;
  out.w=3*BALL+2*GAP;out.h=2*BALL+GAP;out.art.assign(size_t(out.w)*out.h,0);
  for(int i=0;i<6;i++){
    DsBandFace one;crop(px,4+19*i,5,BALL,BALL,one);
    clear_ground(one,at(px,4+19*i,5),24,0.6);
    for(uint32_t& p:one.art)if((p&0xffffff)==0x383030 || (p&0xffffff)==0x414141)p=0;
    for(int y=0;y<BALL;y++)for(int x=0;x<BALL;x++)
      out.art[size_t((i/3)*(BALL+GAP)+y)*out.w+(i%3)*(BALL+GAP)+x]=one.art[size_t(y)*BALL+x];
  }
}
// CANCEL for a player with only a mouse or a finger: a small key with a back arrow (B does the same).
inline void back_key(DsBandFace& out,double shape){
  out.h=40;out.w=std::clamp(int(std::lround(40*shape)),8,200);out.art.assign(size_t(out.w)*out.h,0xff3a4258u);
  const int cx=out.w/2,cy=out.h/2,r=std::max(3,std::min(out.w,out.h)/3);
  for(int y=-r;y<=r;y++)for(int x=-r;x<=r;x++){
    const bool head=x<=0 && std::abs(y)<=x+r,shaft=x>0 && std::abs(y)<=std::max(1,r/4);
    const int px=cx+x,py=cy+y;
    if((head || shaft) && px>=0 && py>=0 && px<out.w && py<out.h)out.art[size_t(py)*out.w+px]=0xfff8f8f8u;
  }
}

// A Gen 5 rounded button: the game's own inside and outline colours, its label lifted onto it. GRID pixels of picture
// per pixel of the moves' grid.
struct Round { short lx,ly,lw,lh,fx,fy,ox,oy;double scale;bool plain; };
constexpr int GRID=3;
inline void round_button(const uint32_t* px,const Round& b,int cw,int ch,DsBandFace& out){
  out.w=cw*GRID;out.h=ch*GRID;out.art.assign(size_t(out.w)*out.h,0);
  unsigned r=0,g=0,bl=0;
  for(int j=0;j<4;j++)for(int i=0;i<4;i++){const uint32_t c=at(px,b.fx+i,b.fy+j);r+=c>>16&255;g+=c>>8&255;bl+=c&255;}
  r/=16;g/=16;bl/=16;
  const uint32_t fill=0xff000000u|r<<16|g<<8|bl,edge=0xff000000u|at(px,b.ox,b.oy);
  const double R=6*GRID,T=2.3*GRID;
  for(int y=0;y<out.h;y++)for(int x=0;x<out.w;x++){
    // How far inside the rounded outline the pixel is.
    const double dx=std::max({R-x-0.5,x+0.5-(out.w-R),0.0}),dy=std::max({R-y-0.5,y+0.5-(out.h-R),0.0});
    const double in=dx>0 && dy>0?R-std::sqrt(dx*dx+dy*dy):std::min({x+0.5,out.w-x-0.5,y+0.5,out.h-y-0.5});
    if(in>0)out.art[size_t(y)*out.w+x]=in<T?edge:fill;
  }
  const int dark=int(std::max({r,g,bl}))+40;
  const double s=std::min({b.scale*GRID,(cw-6.0)*GRID/b.lw,(ch-6.0)*GRID/b.lh});
  const int w=int(b.lw*s),h=int(b.lh*s),x0=(out.w-w)/2,y0=(out.h-h)/2;
  for(int y=0;y<h;y++)for(int x=0;x<w;x++){
    const uint32_t c=at(px,b.lx+int(x/s),b.ly+int(y/s));
    const int hi=std::max({int(c>>16&255),int(c>>8&255),int(c&255)}),lo=std::min({int(c>>16&255),int(c>>8&255),int(c&255)});
    if(!b.plain && hi-lo<=16 && hi<=dark)continue;   // the dark round the label
    out.art[size_t(y0+y)*out.w+x0+x]=0xff000000u|c;
  }
}
// The box round Gen 5's cursor on the touch screen: its brackets' colour, which nothing else there has.
inline bool cursor(const uint32_t* px,uint32_t colour,DsBox& out){
  int x0=256,y0=192,x1=-1,y1=-1;
  for(int y=16;y<192;y++)for(int x=0;x<256;x++)if((px[y*256+x]&0xffffff)==colour){
    x0=std::min(x0,x);y0=std::min(y0,y);x1=std::max(x1,x);y1=std::max(y1,y);}
  if(x1<0)return false;
  out={x0,y0,x1-x0+1,y1-y0+1};return true;
}
// Where the battle's message ends: the last column of its white letters on the top screen's band.
inline int message_end(const uint32_t* top){
  for(int x=255;x>=0;x--){
    int n=0;for(int y=150;y<187;y++){const uint32_t c=at(top,x,y);n+=(c>>16&255)>220 && (c>>8&255)>220 && (c&255)>220;}
    if(n>=2)return x+1;
  }
  return 0;
}
}

// Gen 4's battle band. game and screen: TOUCH PIECES' (its COMMAND or MOVES), px: the touch screen, top: where the top
// screen is, ow: the window's width; chosen: the piece the controller is on. Platinum's cuts are Diamond's too.
inline DsBand ds_band_gen4(const DsPieceGame& game,int screen,const uint32_t* px,const DsBox& top,int ow,int chosen){
  using namespace ds_band_detail;
  DsBand out;
  if(!ds_pieces_strip_screen(game,screen) || !top.shown() || ow<=0 || !px)return out;
  const DsPieceScreen& sc=game.screens[screen];
  const bool moves=!std::strcmp(sc.name,"MOVES"),pt=&game!=&ds_pieces_hgss::GAME;
  const double u=double(top.h)/192,view=ow/u,oy=top.y+DS_BAND_Y*u;
  auto place=[&](double x,double y,double w,double h){return box(0,oy,u,x,y,w,h);};
  // A narrow window has no room for the message: the buttons take the whole band.
  const bool narrow=view<300;
  // Half each, but on 16:10 the message keeps the room it has on 16:9 (a ten-letter name's "do?" lost its end).
  const int boxW=narrow?0:std::min(246,std::max(int(view/2)-DS_BAND_EDGE,std::min(160,int(view)-DS_BAND_EDGE-130)));
  if(!narrow){out.message=place(0,0,boxW,DS_BAND_H);out.messageEdge=place(boxW,0,DS_BAND_EDGE,DS_BAND_H);}
  const double panelX=narrow?0:boxW+DS_BAND_EDGE,pad=3,gap=4,rowH=(DS_BAND_H-2*pad-gap)/2.0;
  out.panel=place(panelX,0,view-panelX,DS_BAND_H);out.panelColor=0x202020;
  out.lay.screen=screen;out.lay.scale=u;out.lay.placed.resize(sc.count);
  const double innerX=panelX+pad,innerW=view-panelX-2*pad,row2=pad+rowH+gap;
  auto button=[&](int piece,const Cut& c,bool centre,double x,double y,double w){
    DsBandFace f;f.piece=piece;f.box=place(x,y,w,rowH);
    widen(px,c,w/rowH,centre,f);
    f.shaded=chosen>=0 && piece!=chosen;f.ring=piece==chosen?0xffffffffu:0xff101218u;
    out.lay.placed[piece].art=out.lay.placed[piece].card=f.box;
    out.faces.push_back(std::move(f));
  };
  if(!moves){
    static constexpr Cut HG[]={{30,60,196,34,80,147,33,4},{6,152,66,34,30,51,9,4},{182,151,68,34,192,241,185,4},{94,158,68,34,118,139,97,4}};
    static constexpr Cut PT[]={{39,64,178,34,54,202,50,4},{12,154,56,33,18,62,14,4},{188,154,56,33,192,240,188,4},{100,162,56,30,106,150,102,4}};
    const Cut* cut=pt?PT:HG;
    const double cell=(innerW-2*gap)/3;
    // HeartGold's FIGHT: the icon and the word, wherever the game put them, in the middle of the cut.
    Cut fight=cut[0];
    if(!pt){
      int x0=256,x1=-1,y0=192,y1=-1;
      for(int y=48;y<121;y++)for(int x=41;x<216;x++)if(at(px,x,y)!=at(px,40,y)){x0=std::min(x0,x);x1=std::max(x1,x);y0=std::min(y0,y);y1=std::max(y1,y);}
      if(x1>=x0 && x1-x0<140 && y1-y0<fight.sh-2){
        fight.lx0=x0-2;fight.lx1=x1+3;fight.sy=std::clamp((y0+y1+1)/2-fight.sh/2,45,124-fight.sh);
      }
    }
    button(0,fight,!pt,innerX,pad,2*cell+gap);
    button(1,cut[1],false,innerX,row2,cell);
    button(2,cut[2],false,innerX+2*(cell+gap),row2,cell);
    button(3,cut[3],false,innerX+cell+gap,row2,cell);
    DsBandFace balls;party(px,balls);
    const double ps=std::min(cell/balls.w,(rowH-1)/balls.h),bw=balls.w*ps,bh=balls.h*ps;
    balls.box=place(innerX+2*(cell+gap)+(cell-bw)/2,pad+(rowH-bh)/2,bw,bh);
    out.faces.push_back(std::move(balls));
  }else{
    const double back=12,cell=(innerW-back-2*gap)/2;
    for(int i=0;i<4;i++){
      const DsPiece& p=sc.pieces[i];const int sx=p.x-1,sy=i<2?25:89;
      const Cut c=pt?Cut{sx+2,sy+10,122,40,sx+14,sx+112,sx+5,4}:Cut{sx,sy+9,126,38,sx+15,sx+109,sx+12,3};
      button(i,c,false,innerX+(i&1)*(cell+gap),i>>1?row2:pad,cell);
    }
    DsBandFace f;f.piece=4;f.box=place(innerX+innerW-back,pad,back,2*rowH+gap);
    back_key(f,double(f.box.w)/std::max(1,f.box.h));
    out.lay.placed[4].art=out.lay.placed[4].card=f.box;
    out.faces.push_back(std::move(f));
  }
  return out;
}

// Gen 5's buttons on the message box's band, right of its words. black2: the sequels; right: the picture's right edge
// in the window (the window's own with EXPAND). The game's cursor stays the game's: the button it's on has its corners.
inline DsBand ds_band_gen5(bool black2,int screen,const uint32_t* px,const uint32_t* topPx,const DsBox& top,int right){
  using namespace ds_band_detail;
  DsBand out;
  const DsPieceGame& game=black2?ds_band_black2::GAME:ds_band_black::GAME;
  if(screen<0 || screen>=game.count || !top.shown() || !px || !topPx)return out;
  const double u=double(top.h)/192,edge=(right-top.x)/u-2;
  const double room=edge-(message_end(topPx)+4);
  const uint32_t cursorColour=black2?0xc31028:0xfb0092;
  DsBox cur;const bool on=cursor(px,cursorColour,cur);
  const int middle=cur.x+cur.w/2;
  out.lay.screen=screen;out.lay.placed.resize(game.screens[screen].count);
  auto grid=[&](double s,double x,double y,double w,double h){
    const double left=edge-256*s,topY=black2?148+(40-96*s)/2-32*s:147+(42-96*s)/2-32*s;
    return box(top.x,top.y,u,left+x*s,topY+y*s,w*s,h*s);
  };
  auto add=[&](int piece,DsBandFace f,const DsBox& b,bool chosen){
    f.piece=piece;f.box=b;if(chosen){f.ring=0xff000000u|cursorColour;f.brackets=true;}
    if(piece>=0)out.lay.placed[piece].art=out.lay.placed[piece].card=b;
    out.faces.push_back(std::move(f));
  };
  if(screen==0){
    const double s=std::clamp(room/256,0.36,0.44);
    static constexpr short BW[4][4]={{2,34,252,44},{2,82,80,44},{88,82,80,44},{174,82,80,44}};
    static constexpr short B2[4][4]={{2,35,252,42},{2,83,80,42},{88,83,80,42},{174,83,80,42}};
    static constexpr Round BWR[4]={{100,81,56,13,73,84,40,135,1.2,true},{29,163,22,10,38,148,40,135,1.2,false},
                                   {116,173,23,10,126,160,128,151,1.2,false},{195,160,52,13,214,148,216,135,1.2,false}};
    static constexpr Round B2R[4]={{84,87,88,18,126,66,128,53,1.2,false},{23,163,32,10,38,148,60,160,1.2,false},
                                   {112,175,32,10,126,160,128,173,1.2,false},{190,161,57,11,214,148,185,160,1.2,false}};
    const int sel=!on?-1:cur.h>=90?0:cur.y<120?-1:middle<85?1:middle>171?3:2;
    for(int i=0;i<4;i++){
      const short* c=black2?B2[i]:BW[i];DsBandFace f;
      round_button(px,black2?B2R[i]:BWR[i],c[2],c[3],f);
      add(i,std::move(f),grid(s,c[0],c[1],c[2],c[3]),sel==i);
    }
    out.lay.scale=u*s;
    return out;
  }
  // The moves, two by two as the game has them, without the field behind them; back left of them where there's room.
  const int backW=56,gap=3;
  const bool back=(room-gap)/(256+backW)>=0.36;
  const double s=std::clamp(back?(room-gap)/(256+backW):room/256,0.36,0.44);
  DsBandFace all;crop(px,0,32,256,96,all);
  clear_ground(all,at(px,128,80),24,0.5);
  add(-1,std::move(all),grid(s,0,32,256,96),false);
  for(int i=0;i<4;i++){
    const DsPiece& p=game.screens[1].pieces[i];
    out.lay.placed[i].art=out.lay.placed[i].card=grid(s,p.x,p.y,p.w,p.h);
  }
  if(back){
    static constexpr Round BWB={202,153,25,22,214,148,216,135,1.5,false},B2B={209,161,13,14,228,149,230,160,2.0,false};
    DsBandFace f;round_button(px,black2?B2B:BWB,backW,90,f);
    add(4,std::move(f),grid(s,-gap/s-backW,35,backW,90),on && cur.y>=132);
  }
  out.lay.scale=u*s;
  return out;
}

// Gen 5's X menu: its buttons, in the game's own two columns, in a panel at the window's right edge over the world. A
// slot counts once its button is drawn, so the panel isn't there (empty) while the menu slides in or out.
inline DsBand ds_band_xmenu_gen5(bool black2,const uint32_t* px,const DsBox& top,int right){
  using namespace ds_band_detail;
  DsBand out;
  if(!px || !top.shown())return out;
  const DsPieceGame& game=black2?ds_band_xmenu::BLACK2_GAME:ds_band_xmenu::BLACK_GAME;
  const DsPieceScreen& sc=game.screens[0];
  bool used[6]={};int rows=0;
  for(int i=0;i<6;i++){
    const DsPiece& p=sc.pieces[i];
    if(black2)used[i]=lum(at(px,p.x+2,p.y+20))>100;
    else{
      int dark=0,light=0;
      for(int x=p.x;x<p.x+p.w;x++)dark+=lum(at(px,x,p.y+20))<=150;
      for(int y=p.y+8;y<p.y+35;y+=2)for(int x=p.x+8;x<p.x+115;x+=2)light+=lum(at(px,x,y))>200;
      used[i]=dark*10>=p.w*3 && light>=8;
    }
    if(used[i])rows=i/2+1;
  }
  if(!rows)return out;
  const bool wide=right-top.x-top.w>=int(40.0*top.h/192);
  const double u=double(top.h)/192,s=black2?(wide?0.45:0.4):(wide?0.46:0.41),gap=2,pad=3;
  const double bw=sc.pieces[0].w*s,bh=sc.pieces[0].h*s,w=2*bw+gap,h=rows*bh+(rows-1)*gap;
  const double x=(right-top.x)/u-w-pad-2,y=(192-h)/2;
  out.panel=box(top.x,top.y,u,x-pad,y-pad,w+2*pad,h+2*pad);out.panelColor=0x14141c;out.panelBorder=true;
  out.lay.screen=0;out.lay.scale=u*s;out.lay.placed.resize(6);
  for(int i=0;i<6;i++){
    if(!used[i])continue;
    const DsPiece& p=sc.pieces[i];DsBandFace f;crop(px,p.x,p.y,p.w,p.h,f);
    // Black's light grid shows round each button's tab: not drawn, near the piece's edge.
    if(!black2)for(int j=0;j<p.h;j++)for(int k=0;k<p.w;k++){
      const uint32_t c=f.art[size_t(j)*p.w+k]&0xffffff;
      if((c==0xfbfbfb || c==0xd3d3d3) && std::min({k,j,p.w-1-k,p.h-1-j})<7)f.art[size_t(j)*p.w+k]=0;
    }
    f.piece=i;f.box=box(top.x,top.y,u,x+(i&1)*(bw+gap),y+(i/2)*(bh+gap),bw,bh);
    out.lay.placed[i].art=out.lay.placed[i].card=f.box;
    out.faces.push_back(std::move(f));
  }
  return out;
}

// The controller on Gen 4's commands: FIGHT over BAG, RUN and POKeMON, as drawn. from: the piece it's on (FIGHT 0,
// BAG 1, POKeMON 2, RUN 3); run: whether RUN can be picked.
inline int ds_band_step(int from,int dx,int dy,bool run){
  static constexpr int ROW[3]={1,3,2};   // BAG, RUN, POKeMON
  if(from<0 || from>3)return 0;
  if(from==0)return dy>0?ROW[run?1:0]:dx<0?1:dx>0?2:0;
  if(dy<0)return 0;
  int col=from==1?0:from==3?1:2;
  if(dx){int to=col+dx;if(to==1 && !run)to+=dx;if(to>=0 && to<=2)col=to;}
  return ROW[col];
}
