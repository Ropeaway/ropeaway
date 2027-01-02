// GPL-3.0. ONE SCREEN from the title on: what a DS game puts on its touch screen before the overworld (the intro's choices,
// the name keyboard) lifted into the picture, and a column of the game's own menu buttons at the window's right edge while
// the player walks.
//
// The intro's choices stand where FullDex's one-screen view stands them (github.com/mamesj/fulldex, GPL-3.0-or-later,
// frontend/main.cpp's intro scenes: beside the professor, at the right edge, the question over the keyboard). The column
// is this fork's.
//
// Pure (no SDL), as ds_band.h, whose layouts it makes: test_start.cpp checks it, and both apps draw the same.
#pragma once
#include "ds_band.h"

// ---- The intro's choices: overlay screens (touch_pieces.h), told by their own colours. ----
namespace ds_start_hgss {
// What to hear about first: a row along the foot, under the question.
inline constexpr DsPiece TOPICS[]={
  {50,26,164,28,0,0,nullptr,false,0,0,0},{50,82,164,28,0,0,nullptr,false,0,0,0},{50,138,164,28,0,0,nullptr,false,0,0,0},
};
inline constexpr DsPieceDot TOPICS_DOTS[]={{60,40,0x18bac3},{60,96,0x18bac3},{60,152,0x18bac3},{200,96,0x18bac3},{20,96,0xc38230},{60,68,0xc38230}};
inline constexpr DsPiecePlace TOPICS_AT[]={{2,158,0.5f,false},{87,158,0.5f,false},{172,158,0.5f,false}};
// A boy or a girl: one card either side of the professor. (Told by their frames: the card under the cursor pulses.)
inline constexpr DsPiece GENDER[]={{16,34,96,140,0,0,nullptr,false,0,0,0},{144,34,96,140,1,0,nullptr,false,0,0,0}};
inline constexpr DsPieceDot GENDER_DOTS[]={{16,90,0x383838},{111,90,0x383838},{144,90,0x383838},{239,90,0x383838},{16,130,0x383838},{239,130,0x383838},{128,100,0xc38230}};
inline constexpr DsPiecePlace GENDER_AT[]={{8,22,0.8f,false},{171,22,0.8f,false}};
// Sure? The card picked stays, YES and NO where the other was.
inline constexpr DsPiece BOY[]={{16,34,96,140,0,0,nullptr,false,0,0,0},{129,33,118,54,1,0,nullptr,false,0,0,0},{129,113,118,54,1,1,nullptr,false,0,0,0}};
inline constexpr DsPieceDot BOY_DOTS[]={{23,45,0xdba241},{105,45,0xdba241},{140,45,0x30dbe3},{238,125,0x30dbe3},{140,75,0x089aa2},{238,155,0x089aa2},{120,100,0xc38230}};
inline constexpr DsPiecePlace BOY_AT[]={{8,22,0.8f,false},{166,38,0.7f,false},{166,82,0.7f,false}};
inline constexpr DsPiece GIRL[]={{144,34,96,140,1,0,nullptr,false,0,0,0},{9,33,118,54,0,0,nullptr,false,0,0,0},{9,113,118,54,0,1,nullptr,false,0,0,0}};
inline constexpr DsPieceDot GIRL_DOTS[]={{151,45,0xdba241},{233,45,0xdba241},{20,45,0x30dbe3},{118,125,0x30dbe3},{20,75,0x089aa2},{118,155,0x089aa2},{135,100,0xc38230}};
inline constexpr DsPiecePlace GIRL_AT[]={{171,22,0.8f,false},{7,38,0.7f,false},{7,82,0.7f,false}};
// "Do you understand everything so far?": Yes and No side by side, over the question's box.
inline constexpr DsPiece ANSWER[]={{2,50,252,44,0,0,nullptr,false,0,0,0},{2,98,252,44,1,0,nullptr,false,0,0,0}};
inline constexpr DsPieceDot ANSWER_DOTS[]={{30,58,0xfbfbfb},{230,58,0xfbfbfb},{30,82,0xaaaaaa},{230,82,0xaaaaaa},{30,106,0xfbfbfb},{230,106,0xfbfbfb},{30,130,0xaaaaaa},{230,130,0xaaaaaa}};
inline constexpr DsPiecePlace ANSWER_AT[]={{1,118,0.5f,false},{129,118,0.5f,false}};
// The panel that turns the page (as A does), at the right edge over the message box. Last: it's there when nothing else is.
inline constexpr DsPiece NEXT[]={{168,147,88,41,1,0,nullptr,false,0,0,0}};
inline constexpr DsPieceDot NEXT_DOTS[]={{168,160,0x494949},{171,155,0xeb7192},{171,185,0xba4159},{248,155,0xfbfbfb},{160,160,0xc38230}};
inline constexpr DsPiecePlace NEXT_AT[]={{0,116,0.6f,true}};
inline constexpr DsPieceScreen SCREENS[]={
  {"TOPICS",TOPICS,3,nullptr,0,TOPICS_DOTS,6,TOPICS_AT},{"GENDER",GENDER,2,nullptr,0,GENDER_DOTS,7,GENDER_AT},
  {"BOY",BOY,3,nullptr,0,BOY_DOTS,7,BOY_AT},{"GIRL",GIRL,3,nullptr,0,GIRL_DOTS,7,GIRL_AT},
  {"ANSWER",ANSWER,2,nullptr,0,ANSWER_DOTS,8,ANSWER_AT},{"NEXT",NEXT,1,nullptr,0,NEXT_DOTS,5,NEXT_AT},
};
inline constexpr DsPieceGame GAME={SCREENS,6,ds_band_no_edge};
}
namespace ds_start_platinum {
// Both of Platinum's choices take a touch and nothing else, so the controller's A and B press them (ds_start_keys).
inline constexpr DsPiece YESNO[]={{96,65,48,30,1,0,nullptr,false,0,0,0},{96,105,48,30,1,1,nullptr,false,0,0,0}};
inline constexpr DsPieceDot YESNO_DOTS[]={{103,71,0xfb9a9a},{103,120,0x499adb},{120,66,0xd3d3d3},{120,106,0xd3d3d3},{120,100,0x7982fb},{60,80,0x7982fb},{200,120,0x7982fb}};
inline constexpr DsPiecePlace YESNO_AT[]={{10,58,1.3f,true},{10,100,1.3f,true}};
inline constexpr DsPiece BALL[]={{47,15,162,162,1,0,nullptr,false,0,0,0}};
inline constexpr DsPieceDot BALL_DOTS[]={{128,60,0xdb6161},{80,80,0xdb6161},{128,140,0xfbfbfb},{80,120,0xfbfbfb},{128,96,0xd3e3fb},{65,96,0x696159}};
inline constexpr DsPiecePlace BALL_AT[]={{2,44,0.54f,true}};
inline constexpr DsPieceScreen SCREENS[]={{"YESNO",YESNO,2,nullptr,0,YESNO_DOTS,7,YESNO_AT},{"BALL",BALL,1,nullptr,0,BALL_DOTS,6,BALL_AT}};
inline constexpr DsPieceGame GAME={SCREENS,2,ds_band_no_edge};
}
// The intro's screens by the game's header code, else none.
inline const DsPieceGame* ds_start_game(const char* code){
  if(code && (!std::strncmp(code,"IPK",3) || !std::strncmp(code,"IPG",3)))return &ds_start_hgss::GAME;
  if(code && !std::strncmp(code,"CPU",3))return &ds_start_platinum::GAME;
  return nullptr;
}
// Gen 4's own mark in the message box: the touch screen has buttons to press (two little screens, the lower one pink). In
// an intro whose buttons aren't known (a hack's), it says the touch screen is needed.
inline bool ds_start_mark(const uint32_t* top){
  using namespace ds_band_detail;
  return apart(at(top,214,173),0xfbbac3)<=12 && apart(at(top,224,177),0xfbbac3)<=12 && apart(at(top,219,161),0xfbfbfb)<=12;
}
// Before the overworld, the touch screen is all there is to see (the main menu): the top screen black, the touch screen not.
// (Black, not any one colour: a page of the intro is plain too while its words fade in.)
inline bool ds_start_touch_only(const uint32_t* top,const uint32_t* px){
  for(int y=8;y<192;y+=16)for(int x=8;x<256;x+=16)if(top[y*256+x]&0xffffff)return false;
  for(int y=8;y<192;y+=16)for(int x=8;x<256;x+=16)if((px[y*256+x]^px[8*256+8])&0xffffff)return true;
  return false;
}
// The choices over the top screen: the game's own buttons, with what was behind them cut away.
inline DsBand ds_start_band(const DsPieceGame& game,int screen,const uint32_t* px,const DsBox& top,int ow){
  using namespace ds_band_detail;
  DsBand out;
  if(!px)return out;
  out.lay=ds_pieces_overlay(game,screen,top,ow);if(!out.lay.shown())return out;
  const DsPieceScreen& sc=game.screens[screen];
  const bool ball=!std::strcmp(sc.name,"BALL");
  for(int i=0;i<sc.count;i++){
    const DsPiece& p=sc.pieces[i];DsBandFace f;crop(px,p.x,p.y,p.w,p.h,f);
    if(ball){
      for(int y=0;y<p.h;y++)for(int x=0;x<p.w;x++)
        if(std::hypot(x+p.x+0.5-128,y+p.y+0.5-96.5)>79.5)f.art[size_t(y)*p.w+x]=0;
    }else clear_ground(f,at(px,p.x-3,p.y+p.h/2),8,0.5);
    f.piece=i;f.box=out.lay.placed[i].card=out.lay.placed[i].art;
    out.faces.push_back(std::move(f));
  }
  return out;
}
// The controller on a choice the game only takes by touch (Platinum's; HeartGold's take the D-pad and A themselves): A and B
// press the buttons. One held since before the choice came up (the professor's last line) doesn't count.
struct DsStartKeys {
  int on=-1;uint32_t block=0;
  // A frame, screen -1 while no choice is up. held: the game's keys (A 1, B 2), less those the choice takes. True: touch (x, y).
  bool tick(const DsPieceGame* game,int screen,uint32_t& held,int& x,int& y){
    if(game!=&ds_start_platinum::GAME || screen<0 || screen>=game->count){on=-1;return false;}
    if(on!=screen){on=screen;block=held&3;}
    block&=held;
    const DsPieceScreen& sc=game->screens[screen];const bool yesno=!std::strcmp(sc.name,"YESNO");
    const uint32_t now=held&~block;const int i=now&1?0:yesno && (now&2)?1:-1;
    if(yesno)held&=~3u;   // (the ball keeps A: it turns the professor's pages too)
    if(i<0)return false;
    x=sc.pieces[i].x+sc.pieces[i].w/2;y=sc.pieces[i].y+sc.pieces[i].h/2;return true;
  }
};

// ---- The name keyboard: one page, the question's box over the keyboard (touch_pieces.h's BAND page). ----
namespace ds_start_name {
inline constexpr DsPageDot GEN4[]={{1,4,10,0xd3e349},{1,70,70,0x797979},{1,140,60,0x798aba},{1,20,100,0xf38271},{1,200,74,0xe3bafb},{0,200,150,0xfbfbfb}};
inline constexpr DsPageDot GEN5[]={{1,5,100,0x081828},{1,40,178,0x616979},{1,110,186,0x081828},{1,20,110,0x081828},{0,200,150,0xfbfbfb},{0,128,180,0xfbfbfb},{0,20,60,0x081828}};
inline constexpr DsPage GEN4_PAGES[]={{"NAME",GEN4,6,DS_PAGE_BAND,{0,144,256,48}}};
inline constexpr DsPage GEN5_PAGES[]={{"NAME",GEN5,7,DS_PAGE_BAND,{0,144,256,48}}};
inline constexpr DsPages GEN4_GAME={GEN4_PAGES,1},GEN5_GAME={GEN5_PAGES,1};
}
inline const DsPages* ds_start_name_pages(bool gen5){return gen5?&ds_start_name::GEN5_GAME:&ds_start_name::GEN4_GAME;}
// The same page as a band, for a host with no pages of its own (Android): the whole window, and one piece, the keyboard.
namespace ds_start_name {
inline constexpr DsPiece KEYS[]={{0,0,256,192,0,0,nullptr,false,0,0,0}};
inline constexpr DsPieceScreen SCREENS[]={{"NAME",KEYS,1,nullptr,0}};
inline constexpr DsPieceGame GAME={SCREENS,1,ds_band_no_edge};
}
inline DsBand ds_start_name_band(bool gen5,const uint32_t* topPx,const uint32_t* px,int ow,int oh){
  using namespace ds_band_detail;
  DsBand out;
  const DsPages& pages=*ds_start_name_pages(gen5);
  if(!topPx || !px || ds_page_detect(pages,topPx,px)<0)return out;
  const DsPage& pg=pages.pages[0];DsBox strip,keys;ds_page_band(pg,ow,oh,strip,keys);if(!keys.shown())return out;
  out.panel={0,0,ow,oh};out.panelColor=0x000000;
  DsBandFace q;crop(topPx,pg.band.x,pg.band.y,pg.band.w,pg.band.h,q);q.box=strip;out.faces.push_back(std::move(q));
  DsBandFace k;crop(px,0,0,256,192,k);k.piece=0;k.box=keys;out.faces.push_back(std::move(k));
  out.lay.screen=0;out.lay.scale=double(keys.w)/256;out.lay.placed.resize(1);out.lay.placed[0].art=out.lay.placed[0].card=keys;
  return out;
}

// ---- MENU AT THE EDGE: the game's own menu buttons, one under the other, at the right edge while the player is free to walk
// (the field on screen, no text, script, menu or battle: the host says when). ----
// The room the column keeps to, in the picture's 192 rows: under the status bar, over the companion's button.
constexpr double DS_EDGE_TOP=28,DS_EDGE_BOTTOM=160,DS_EDGE_GAP=1.5,DS_EDGE_PAD=2,DS_EDGE_RIGHT=2;
inline DsBand ds_edge_column(std::vector<DsBandFace> faces,int screenCount,double most,const DsBox& top,int ow,uint32_t colour){
  using namespace ds_band_detail;
  DsBand out;
  const int n=int(faces.size());if(!n || !top.shown() || ow<=0)return out;
  const double u=double(top.h)/192,room=DS_EDGE_BOTTOM-DS_EDGE_TOP-2*DS_EDGE_PAD-(n-1)*DS_EDGE_GAP;
  const double s=std::min(most,room/(n*double(faces[0].h)));
  const double w=faces[0].w*s,h=faces[0].h*s,tall=n*h+(n-1)*DS_EDGE_GAP+2*DS_EDGE_PAD;
  const double x=(ow-top.x)/u-DS_EDGE_RIGHT-DS_EDGE_PAD-w,y=DS_EDGE_TOP+(DS_EDGE_BOTTOM-DS_EDGE_TOP-tall)/2+DS_EDGE_PAD;
  out.panel=box(top.x,top.y,u,x-DS_EDGE_PAD,y-DS_EDGE_PAD,w+2*DS_EDGE_PAD,tall);out.panelColor=colour;out.panelBorder=true;
  out.lay.screen=0;out.lay.scale=u*s;out.lay.placed.resize(screenCount);
  for(int i=0;i<n;i++){
    DsBandFace& f=faces[i];f.box=box(top.x,top.y,u,x,y+i*(h+DS_EDGE_GAP),w,h);
    if(f.piece>=0)out.lay.placed[f.piece].art=out.lay.placed[f.piece].card=f.box;
  }
  out.faces=std::move(faces);
  return out;
}
// HeartGold / SoulSilver keep the menu on the touch screen all along, and a touch on an icon opens it from the field. In the
// menu's own order; an icon the player doesn't have yet isn't there.
namespace ds_edge_hgss {
inline constexpr DsPiece ICONS[]={
  {18,21,52,39,1,0,nullptr,false,0,0,0},{18,61,52,39,1,1,nullptr,false,0,0,0},{18,101,52,39,1,2,nullptr,false,0,0,0},{18,141,52,39,1,3,nullptr,false,0,0,0},
  {98,21,52,39,1,4,nullptr,false,0,0,0},{98,61,52,39,1,5,nullptr,false,0,0,0},{98,101,52,39,1,6,nullptr,false,0,0,0},
};
inline constexpr DsPieceScreen SCREENS[]={{"EDGE",ICONS,7,nullptr,0}};
inline constexpr DsPieceGame GAME={SCREENS,1,ds_band_no_edge};
}
inline DsBand ds_edge_hgss_band(const uint32_t* px,const DsBox& top,int ow){
  using namespace ds_band_detail;
  constexpr uint32_t GROUND=0x18cb71,EDGE=0x187941;
  if(!px || apart(at(px,3,96),0x494949)>20 || apart(at(px,164,96),0x494949)>20 || apart(at(px,130,8),0x188241)>20)return {};
  std::vector<DsBandFace> faces;
  for(int i=0;i<7;i++){
    const DsPiece& p=ds_edge_hgss::ICONS[i];
    int edge=0,ground=0;
    for(int y=p.y;y<p.y+p.h;y++)for(int x=p.x;x<p.x+p.w;x++){const uint32_t c=at(px,x,y);edge+=apart(c,EDGE)<=20;ground+=apart(c,GROUND)<=20;}
    if(edge<30 || ground<p.w*p.h/8)continue;   // no icon there (or the menu greyed out)
    DsBandFace f;crop(px,p.x,p.y,p.w,p.h,f);f.piece=i;faces.push_back(std::move(f));
  }
  return ds_edge_column(std::move(faces),7,0.62,top,ow,GROUND);
}
// Black to White 2 draw their menu only while it's open, so the column shows it as it last was (learn), and a press runs
// the player's own two steps: X, then that button (tick). Before the first look, one button: X MENU.
struct DsEdgeMenu {
  std::vector<DsBandFace> seen;   // the last open menu's buttons
  int slot=-1,step=0,stable=0;    // the button being pressed (6: only X)
  static constexpr int OPEN=6,HOLD=6,WAIT=90;
  bool running()const{return slot>=0;}
  void reset(){*this=DsEdgeMenu{};}
  std::vector<DsBandFace> last;   // the frame before's, and for how many frames the buttons stood still
  int still=0;unsigned lit=0;      // lit: the buttons in seen only known lit by the game's cursor
  // The button under the game's cursor turns blue; the others are plain grey, but for their icon at the left.
  static bool blue(const DsBandFace& f){
    int n=0,all=0;
    for(int y=f.h/3;y<f.h*4/5;y++)for(int x=f.w*4/5;x<f.w*19/20;x++){
      const uint32_t c=f.art[size_t(y)*f.w+x];const int r=c>>16&255,b=c&255;
      all++;n+=b-r>30;
    }
    return n*2>all;
  }
  // The X menu's buttons, while they're drawn: band is ds_band_xmenu_gen5's. Kept once they've stood still, so a menu
  // sliding in or out never leaves half buttons (the lit one may pulse).
  void learn(const DsBand& band){
    if(!band.shown() || band.faces.empty()){last.clear();still=0;return;}
    bool same=last.size()==band.faces.size();
    for(size_t i=0;same && i<last.size();i++){
      const DsBandFace& a=last[i],&b=band.faces[i];
      same=a.piece==b.piece && (blue(a) || blue(b) || a.art==b.art);
    }
    still=same?still+1:0;last=band.faces;
    if(still<4)return;
    // (The game lights the button its cursor is on: the one known from before it was lit stays, where there is one.)
    std::vector<DsBandFace> now=band.faces;unsigned nowLit=0;
    for(auto& f:now){
      if(blue(f)){
        nowLit|=1u<<f.piece;
        for(const auto& o:seen)if(o.piece==f.piece && !(lit>>f.piece&1) && o.w==f.w && o.h==f.h){f.art=o.art;nowLit&=~(1u<<f.piece);}
      }
    }
    seen=std::move(now);lit=nowLit;
  }
  void press(int piece){if(slot<0){slot=piece;step=stable=0;}}
  // A frame: whether the menu's buttons are drawn now; keys: added to the game's (X 1<<10). True: touch (x, y).
  bool tick(bool sequel,bool drawn,uint32_t& keys,int& x,int& y){
    if(slot<0)return false;
    step++;
    if(step<=HOLD){keys|=1u<<10;return false;}
    if(slot==OPEN || step>WAIT+HOLD){slot=-1;return false;}
    if(!drawn){if(stable>=8)slot=-1;return false;}
    if(++stable<8)return false;   // drawn, and settled enough to take a touch
    if(stable>=8+HOLD){slot=-1;return false;}
    const DsPiece& p=(sequel?ds_band_xmenu::BLACK2:ds_band_xmenu::BLACK)[slot];
    x=p.x+p.w/2;y=p.y+p.h/2;return true;
  }
};
namespace ds_edge_unova {
// The X menu's own slots, and the button that only opens it: a press here is a pick (DsEdgeMenu), never a touch.
inline constexpr DsPiece SLOTS[]={
  {0,0,1,1,1,0,nullptr,false,0,0,0},{1,0,1,1,1,0,nullptr,false,0,0,0},{2,0,1,1,1,0,nullptr,false,0,0,0},{3,0,1,1,1,0,nullptr,false,0,0,0},
  {4,0,1,1,1,0,nullptr,false,0,0,0},{5,0,1,1,1,0,nullptr,false,0,0,0},{6,0,1,1,1,0,nullptr,false,0,0,0},
};
inline constexpr DsPieceScreen SCREENS[]={{"EDGE",SLOTS,7,nullptr,0}};
inline constexpr DsPieceGame GAME={SCREENS,1,ds_band_no_edge};
// "X MENU" in a 5 x 7 hand, for a menu not seen yet.
inline DsBandFace open_button(){
  static constexpr const char* GLYPH[6][7]={
    {"#...#","#...#",".#.#.","..#..",".#.#.","#...#","#...#"},{".....",".....",".....",".....",".....",".....","....."},
    {"#...#","##.##","#.#.#","#.#.#","#...#","#...#","#...#"},{"#####","#....","#....","####.","#....","#....","#####"},
    {"#...#","##..#","#.#.#","#.#.#","#..##","#...#","#...#"},{"#...#","#...#","#...#","#...#","#...#","#...#",".###."}};
  DsBandFace f;f.piece=DsEdgeMenu::OPEN;f.w=123;f.h=41;f.art.assign(size_t(f.w)*f.h,0xff303038u);
  constexpr int Z=3;const int x0=(f.w-(6*6-1)*Z)/2,y0=(f.h-7*Z)/2;
  for(int g=0;g<6;g++)for(int y=0;y<7*Z;y++)for(int x=0;x<5*Z;x++)
    if(GLYPH[g][y/Z][x/Z]=='#')f.art[size_t(y0+y)*f.w+x0+g*6*Z+x]=0xfff8f8f8u;
  return f;
}
}
inline DsBand ds_edge_unova_band(const DsEdgeMenu& menu,const DsBox& top,int ow){
  std::vector<DsBandFace> faces=menu.seen;
  if(faces.empty())faces.push_back(ds_edge_unova::open_button());
  for(auto& f:faces)f.shaded=menu.running() && f.piece!=menu.slot;
  return ds_edge_column(std::move(faces),7,0.3,top,ow,0x14141c);
}
