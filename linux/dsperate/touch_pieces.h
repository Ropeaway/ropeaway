// GPL-3.0. TOUCH PIECES for the SDL host: a game's touch screen lifted out button by button and laid out in the two
// wings beside the top screen. Pure (no SDL), so test_pieces.cpp checks every screen on every window shape.
//
// A screen is a list of pieces in DS pixels (each button whole, with its outline) and the wing and row each goes
// in; it's recognised by its buttons' outlines, so nothing is read from game memory. A screen it doesn't know shows
// the touch screen's two halves instead (the old SPLIT TOUCH).
#pragma once
#include "ds_layout.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <vector>

struct DsPiece {
  short x,y,w,h;        // the button on the DS touch screen (art and tap target)
  signed char wing;     // 0 the left wing, 1 the right
  signed char row;      // rows in a wing, top down; pieces in one row sit side by side
  const char* label;    // drawn under the art (art with no words of its own), or the whole face of an own piece
  bool own;             // no art: our own card with the label, sized lw x lh, a tap presses the button's middle
  short lw,lh;          // an own piece's size in the layout (DS pixels)
  unsigned char corners;// rounded corners to clear (1 top left, 2 top right, 4 bottom left, 8 bottom right)
};
struct DsPieceCheck { short x,y,w,h; };   // a button outline that must be there
struct DsPieceDot { short x,y; uint32_t rgb; };   // a touch-screen pixel that must be this colour (give or take)
// Where ONE SCREEN's overlay puts a piece, in the top screen's DS pixels (the window extends them left and right of
// 0..255 on a wide window): x from the window's right edge when right, else from the top screen's left; scale is the
// piece's size in those pixels per touch-screen pixel.
struct DsPiecePlace { float x,y,scale; bool right; };
struct DsPieceScreen {
  const char* name;
  const DsPiece* pieces;int count;
  const DsPieceCheck* checks;int checkCount;
  // ONE SCREEN's overlays (ds_pieces_overlay): recognised by colour dots instead of outlines, each piece placed over the
  // top screen where place says.
  const DsPieceDot* dots=nullptr;int dotCount=0;
  const DsPiecePlace* place=nullptr;
};
struct DsPieceGame {
  const DsPieceScreen* screens;int count;
  bool (*edge)(uint32_t argb);   // a pixel of the buttons' outline
};

// ---- HeartGold / SoulSilver (every language: the buttons sit in the same places) ----
inline bool ds_pieces_hgss_edge(uint32_t p){
  int r=p>>16&255,g=p>>8&255,b=p&255;
  return std::max({r,g,b})<100 && std::max({r,g,b})-std::min({r,g,b})<20;
}
namespace ds_pieces_hgss {
constexpr unsigned char ALL=15,TOP=3;
// The battle's command menu: FIGHT alone in one wing, BAG / POKEMON / RUN in the other.
inline constexpr DsPiece COMMAND[]={
  {24,40,208,88,0,0,nullptr,false,0,0,ALL},
  {1,145,78,46,1,0,nullptr,false,0,0,ALL},
  {177,145,78,46,1,0,nullptr,false,0,0,ALL},
  {89,153,78,39,1,1,nullptr,false,0,0,TOP},
};
inline constexpr DsPieceCheck COMMAND_CHECK[]={{24,40,208,88},{1,145,78,46},{177,145,78,46}};
// Picking a move: two moves in each wing, CANCEL under the right ones (the game's bar is too wide to scale up).
inline constexpr DsPiece MOVES[]={
  {2,25,124,54,0,0,nullptr,false,0,0,ALL},
  {130,25,124,54,1,0,nullptr,false,0,0,ALL},
  {2,89,124,54,0,1,nullptr,false,0,0,ALL},
  {130,89,124,54,1,1,nullptr,false,0,0,ALL},
  {9,153,238,39,1,2,"CANCEL",true,124,24,0},
};
inline constexpr DsPieceCheck MOVES_CHECK[]={{2,25,124,54},{130,25,124,54},{2,89,124,54},{130,89,124,54}};
// The battle bag's pockets.
inline constexpr DsPiece BAG[]={
  {1,9,126,70,0,0,nullptr,false,0,0,ALL},
  {129,9,126,70,1,0,nullptr,false,0,0,ALL},
  {1,81,126,70,0,1,nullptr,false,0,0,ALL},
  {129,81,126,70,1,1,nullptr,false,0,0,ALL},
  {217,153,38,38,1,2,"BACK",true,126,24,0},
};
inline constexpr DsPieceCheck BAG_CHECK[]={{1,9,126,70},{129,9,126,70},{1,81,126,70},{129,81,126,70},{217,153,38,38}};
// The party: the left column's slots in the left wing, the right column's in the right.
inline constexpr DsPiece PARTY[]={
  {1,1,126,46,0,0,nullptr,false,0,0,ALL},
  {129,9,126,46,1,0,nullptr,false,0,0,ALL},
  {1,49,126,46,0,1,nullptr,false,0,0,ALL},
  {129,57,126,46,1,1,nullptr,false,0,0,ALL},
  {1,97,126,46,0,2,nullptr,false,0,0,ALL},
  {129,105,126,46,1,2,nullptr,false,0,0,ALL},
  {217,153,38,38,1,3,"BACK",true,126,24,0},
};
inline constexpr DsPieceCheck PARTY_CHECK[]={{1,1,126,46},{129,9,126,46},{1,49,126,46},{129,57,126,46},{217,153,38,38}};
inline constexpr DsPieceScreen SCREENS[]={
  {"COMMAND",COMMAND,4,COMMAND_CHECK,3},
  {"MOVES",MOVES,5,MOVES_CHECK,4},
  {"BAG",BAG,5,BAG_CHECK,5},
  {"PARTY",PARTY,7,PARTY_CHECK,5},
};
inline constexpr DsPieceGame GAME={SCREENS,4,ds_pieces_hgss_edge};
}

// ---- Platinum: HeartGold's buttons a pixel or so up, with a larger FIGHT and taller moves; the same dark outline ----
namespace ds_pieces_platinum {
constexpr unsigned char ALL=15,TOP=3;
inline constexpr DsPiece COMMAND[]={
  {20,34,216,93,0,0,nullptr,false,0,0,ALL},
  {1,144,78,47,1,0,nullptr,false,0,0,ALL},
  {177,144,78,47,1,0,nullptr,false,0,0,ALL},
  {89,152,78,40,1,1,nullptr,false,0,0,TOP},
};
inline constexpr DsPieceCheck COMMAND_CHECK[]={{20,34,216,93},{1,144,78,47},{177,144,78,47}};
inline constexpr DsPiece MOVES[]={
  {2,24,124,55,0,0,nullptr,false,0,0,ALL},
  {130,24,124,55,1,0,nullptr,false,0,0,ALL},
  {2,88,124,55,0,1,nullptr,false,0,0,ALL},
  {130,88,124,55,1,1,nullptr,false,0,0,ALL},
  {9,152,238,40,1,2,"CANCEL",true,124,24,0},
};
inline constexpr DsPieceCheck MOVES_CHECK[]={{2,24,124,55},{130,24,124,55},{2,88,124,55},{130,88,124,55}};
inline constexpr DsPiece BAG[]={
  {1,8,126,71,0,0,nullptr,false,0,0,ALL},
  {129,8,126,71,1,0,nullptr,false,0,0,ALL},
  {1,80,126,71,0,1,nullptr,false,0,0,ALL},
  {129,80,126,71,1,1,nullptr,false,0,0,ALL},
  {217,152,38,39,1,2,"BACK",true,126,24,0},
};
inline constexpr DsPieceCheck BAG_CHECK[]={{1,8,126,71},{129,8,126,71},{1,80,126,71},{129,80,126,71},{217,152,38,39}};
inline constexpr DsPiece PARTY[]={
  {1,1,126,46,0,0,nullptr,false,0,0,ALL},
  {129,9,126,46,1,0,nullptr,false,0,0,ALL},
  {1,49,126,46,0,1,nullptr,false,0,0,ALL},
  {129,57,126,46,1,1,nullptr,false,0,0,ALL},
  {1,97,126,46,0,2,nullptr,false,0,0,ALL},
  {129,105,126,46,1,2,nullptr,false,0,0,ALL},
  {217,152,38,39,1,3,"BACK",true,126,24,0},
};
inline constexpr DsPieceCheck PARTY_CHECK[]={{1,1,126,46},{129,9,126,46},{1,49,126,46},{129,57,126,46},{217,152,38,39}};
inline constexpr DsPieceScreen SCREENS[]={
  {"COMMAND",COMMAND,4,COMMAND_CHECK,3},
  {"MOVES",MOVES,5,MOVES_CHECK,4},
  {"BAG",BAG,5,BAG_CHECK,5},
  {"PARTY",PARTY,7,PARTY_CHECK,5},
};
inline constexpr DsPieceGame GAME={SCREENS,4,ds_pieces_hgss_edge};
}

// ---- Diamond / Pearl (USA rev 5): Platinum's bag and party; the commands and the moves a pixel lower at the top, as
// HeartGold's are (headless, a wild battle on Route 201: FIGHT's outline 20-235 x 35-126, BAG / POKEMON 145-190, RUN and
// CANCEL from 153, the moves' top cards 25-78, the lower ones 89-142 with four moves filled). Picked by the cart's identity
// (ds_diamond_cart), not its code alone. ----
namespace ds_pieces_diamond {
constexpr unsigned char ALL=15,TOP=3;
inline constexpr DsPiece COMMAND[]={
  {20,35,216,92,0,0,nullptr,false,0,0,ALL},
  {1,145,78,46,1,0,nullptr,false,0,0,ALL},
  {177,145,78,46,1,0,nullptr,false,0,0,ALL},
  {89,153,78,39,1,1,nullptr,false,0,0,TOP},
};
inline constexpr DsPieceCheck COMMAND_CHECK[]={{20,35,216,92},{1,145,78,46},{177,145,78,46}};
inline constexpr DsPiece MOVES[]={
  {2,25,124,54,0,0,nullptr,false,0,0,ALL},
  {130,25,124,54,1,0,nullptr,false,0,0,ALL},
  {2,89,124,54,0,1,nullptr,false,0,0,ALL},
  {130,89,124,54,1,1,nullptr,false,0,0,ALL},
  {9,153,238,39,1,2,"CANCEL",true,124,24,0},
};
inline constexpr DsPieceCheck MOVES_CHECK[]={{2,25,124,54},{130,25,124,54},{2,89,124,54},{130,89,124,54}};
inline constexpr DsPieceScreen SCREENS[]={
  {"COMMAND",COMMAND,4,COMMAND_CHECK,3},
  {"MOVES",MOVES,5,MOVES_CHECK,4},
  {"BAG",ds_pieces_platinum::BAG,5,ds_pieces_platinum::BAG_CHECK,5},
  {"PARTY",ds_pieces_platinum::PARTY,7,ds_pieces_platinum::PARTY_CHECK,5},
};
inline constexpr DsPieceGame GAME={SCREENS,4,ds_pieces_hgss_edge};
}

// The game's pieces by its header's code (IPKx HeartGold, IPGx SoulSilver, CPUx Platinum), else none (halves only).
inline const DsPieceGame* ds_pieces_game(const char* code){
  if(code && (!std::strncmp(code,"IPK",3) || !std::strncmp(code,"IPG",3)))return &ds_pieces_hgss::GAME;
  if(code && !std::strncmp(code,"CPU",3))return &ds_pieces_platinum::GAME;
  return nullptr;
}

// The screen showing on a 256 x 192 touch screen (ARGB), or -1: every check box's outline is there at the middle
// of its top, left and right sides.
inline int ds_pieces_detect(const DsPieceGame& game,const uint32_t* px){
  auto at=[&](int x,int y){return game.edge(px[std::clamp(y,0,191)*256+std::clamp(x,0,255)]);};
  auto near=[&](const DsPieceDot& d){
    const uint32_t p=px[std::clamp<int>(d.y,0,191)*256+std::clamp<int>(d.x,0,255)];
    for(int sh=0;sh<24;sh+=8)if(std::abs(int(p>>sh&255)-int(d.rgb>>sh&255))>20)return false;
    return true;
  };
  for(int s=0;s<game.count;s++){
    const DsPieceScreen& sc=game.screens[s];bool all=true;
    for(int i=0;i<sc.dotCount && all;i++)all=near(sc.dots[i]);
    for(int i=0;i<sc.checkCount && all;i++){
      const DsPieceCheck& c=sc.checks[i];
      all=at(c.x+c.w/2,c.y) && at(c.x,c.y+c.h/2) && at(c.x+c.w-1,c.y+c.h/2);
    }
    if(all)return s;
  }
  return -1;
}

// Room round pieces, in DS pixels at the pieces' scale: a card's padding, the gap between cards, the wing's margin,
// and a label's line under its art.
constexpr int DS_PIECE_PAD=3,DS_PIECE_GAP=4,DS_PIECE_MARGIN=4,DS_PIECE_LABEL=10;

inline int ds_piece_lw(const DsPiece& p){return p.own?p.lw:p.w;}
inline int ds_piece_lh(const DsPiece& p){return (p.own?p.lh:p.h)+(!p.own && p.label?DS_PIECE_LABEL:0);}

struct DsPiecePlaced {
  DsBox art;     // the art (or an own piece's face) in output pixels
  DsBox card;    // the card round it
  DsBox label;   // the label's line (empty: none)
};
struct DsPieceLayout {
  int screen=-1;
  double scale=0;                 // output pixels per DS pixel, one for every piece of both wings
  std::vector<DsPiecePlaced> placed;  // in the screen's piece order
  bool shown()const{return screen>=0 && !placed.empty();}
};

// One wing's size in DS pixels at scale 1: rows side by side, stacked, with padding, gaps and the margin.
inline void ds_pieces_wing_size(const DsPieceScreen& sc,int wing,int& w,int& h){
  w=0;h=0;int rows=0;
  for(int row=0;row<16;row++){
    int rw=0,rh=0,n=0;
    for(int i=0;i<sc.count;i++){const DsPiece& p=sc.pieces[i];if(p.wing!=wing || p.row!=row)continue;
      rw+=ds_piece_lw(p)+2*DS_PIECE_PAD+(n?DS_PIECE_GAP:0);rh=std::max(rh,ds_piece_lh(p)+2*DS_PIECE_PAD);n++;}
    if(!n)continue;
    w=std::max(w,rw);h+=rh+(rows?DS_PIECE_GAP:0);rows++;
  }
  if(rows){w+=2*DS_PIECE_MARGIN;h+=2*DS_PIECE_MARGIN;}
}

// The largest scale the screen's pieces take in these wings: whole from 2 up, quarter steps from 1 to 2 (drawn
// sharp: whole pixels first, then smoothed to size), below 1 whatever fits (the set made smaller, never cut).
inline double ds_pieces_scale(const DsPieceScreen& sc,const DsBox wing[2]){
  double s=1e9;
  for(int i=0;i<2;i++){
    int w,h;ds_pieces_wing_size(sc,i,w,h);if(!w)continue;
    if(!wing[i].shown())return 0;
    s=std::min(s,std::min(double(wing[i].w)/w,double(wing[i].h)/h));
  }
  if(s>=1e9)return 0;
  return s>=2?std::floor(s):s>=1?std::floor(s*4)/4:s;
}

// The pieces laid out in the wings: each wing's rows centred across it and the stack centred down it.
inline DsPieceLayout ds_pieces_arrange(const DsPieceGame& game,int screen,const DsBox wing[2]){
  DsPieceLayout out;
  if(screen<0 || screen>=game.count)return out;
  const DsPieceScreen& sc=game.screens[screen];
  double s=ds_pieces_scale(sc,wing);if(s<=0)return out;
  out.screen=screen;out.scale=s;out.placed.resize(sc.count);
  auto px=[&](int ds){return int(std::lround(ds*s));};
  for(int wi=0;wi<2;wi++){
    int w,h;ds_pieces_wing_size(sc,wi,w,h);if(!w)continue;
    const DsBox& room=wing[wi];
    int y=room.y+(room.h-px(h))/2+px(DS_PIECE_MARGIN);
    for(int row=0;row<16;row++){
      int rw=0,rh=0,n=0;
      for(int i=0;i<sc.count;i++){const DsPiece& p=sc.pieces[i];if(p.wing!=wi || p.row!=row)continue;
        rw+=px(ds_piece_lw(p)+2*DS_PIECE_PAD)+(n?px(DS_PIECE_GAP):0);rh=std::max(rh,px(ds_piece_lh(p)+2*DS_PIECE_PAD));n++;}
      if(!n)continue;
      int x=room.x+(room.w-rw)/2;
      for(int i=0;i<sc.count;i++){const DsPiece& p=sc.pieces[i];if(p.wing!=wi || p.row!=row)continue;
        int cw=px(ds_piece_lw(p)+2*DS_PIECE_PAD),ch=px(ds_piece_lh(p)+2*DS_PIECE_PAD);
        DsPiecePlaced& pl=out.placed[i];
        pl.card={x,y+(rh-ch)/2,cw,ch};
        int pad=px(DS_PIECE_PAD);
        pl.art={pl.card.x+pad,pl.card.y+pad,px(ds_piece_lw(p)),px(p.own?p.lh:p.h)};
        if(!p.own && p.label)pl.label={pl.art.x,pl.art.y+pl.art.h,pl.art.w,px(DS_PIECE_LABEL)};
        x+=cw+px(DS_PIECE_GAP);
      }
      y+=rh+px(DS_PIECE_GAP);
    }
  }
  return out;
}

// The wings beside a top screen: everything left and right of it, the window's full height.
inline void ds_pieces_wings(int ow,int oh,const DsBox& top,DsBox wing[2]){
  wing[0]={0,0,top.x,oh};wing[1]={top.x+top.w,0,ow-top.x-top.w,oh};
}

// TOUCH PIECES' top screen: centred at a whole scale, picked from the largest that fits and the two under it (never
// under 3x) as the one giving the game's smallest screen of pieces the largest scale (a tie keeps the larger top
// screen). It's the
// same for every screen of the game, so the top screen never jumps when the touch screen changes.
inline DsBox ds_pieces_top(const DsPieceGame& game,int ow,int oh){
  int most=std::min(ow/256,oh/192);
  DsBox best{};double bestScale=-1;
  for(int s=most;s>=std::max(std::min(most,3),most-2);s--){
    DsBox top{(ow-256*s)/2,(oh-192*s)/2,256*s,192*s};
    DsBox wing[2];ds_pieces_wings(ow,oh,top,wing);
    double least=1e9;
    for(int i=0;i<game.count;i++)least=std::min(least,ds_pieces_scale(game.screens[i],wing));
    if(least>bestScale+1e-9){bestScale=least;best=top;}
  }
  return bestScale>0?best:DsBox{};
}

// The touch screen's halves (the fallback) in the wings beside a given top screen, level with its bottom.
inline bool ds_pieces_halves(int ow,int oh,const DsBox& top,DsBox half[2],bool swapHalves){
  int wing=std::min(top.x,ow-top.x-top.w),bottom=top.y+top.h;
  if(wing<64 || bottom<96)return false;
  double scale=std::min(double(wing)/128,double(bottom)/192);
  if(scale>=3.0)scale=int(scale);
  int w=int(128*scale),h=int(192*scale);
  DsBox left{top.x-w,bottom-h,w,h},right{top.x+top.w,bottom-h,w,h};
  half[0]=swapHalves?right:left;half[1]=swapHalves?left:right;
  (void)oh;return true;
}

// TOUCH PIECES' placement: as ds_place() places SPLIT TOUCH, but for a game with pieces the top screen is the one
// ds_pieces_top() picks, the halves (the fallback) beside it, and the wings are its whole sides.
inline DsPlacement ds_place_with_pieces(const DsPieceGame* game,int layout,int ow,int oh,bool swapped,bool wanted,bool left,
                                        int room=DS_WING_ROOM_BALANCED){
  DsPlacement p=ds_place(layout,ow,oh,swapped,wanted,left,room);
  if(!game || p.used!=DSL_SPLIT || swapped)return p;
  DsBox top=ds_pieces_top(*game,ow,oh),half[2];
  if(!top.shown() || !ds_pieces_halves(ow,oh,top,half,left))return p;
  p.top=top;p.half[0]=half[0];p.half[1]=half[1];ds_pieces_wings(ow,oh,top,p.wing);p.pieces=true;
  return p;
}

// ONE SCREEN's battle strip (after FullDex's one-screen view): while the battle's command or move buttons are up, the
// battle stays whole on the top screen and the game's own buttons stand in one row along its bottom, on a dark band
// across the window, in place of the message box. Only the command and move screens: the bag and party are pages of
// their own. Taps on the buttons press them, as TOUCH PIECES' do.
inline bool ds_pieces_strip_screen(const DsPieceGame& game,int screen){
  if(screen<0 || screen>=game.count)return false;
  const char* n=game.screens[screen].name;
  return !std::strcmp(n,"COMMAND") || !std::strcmp(n,"MOVES");
}
// The band's height in DS pixels (the top screen's scale) and its margins: the message box's room.
constexpr int DS_STRIP_H=52,DS_STRIP_MARGIN=6,DS_STRIP_GAP=6,DS_STRIP_PAD=2;
// The strip over a top screen in an ow wide window: each piece the same height (its shape kept), the row in the
// game's reading order (top row first, left wing before right), centred across the band. band: the band, the
// window's width at the top screen's foot. Empty when the screen isn't a strip screen or there's no room.
// keepLeft: room at the band's left end the row stays out of (FULL SCREEN's foe card, linux/battle_cards.h).
inline DsPieceLayout ds_pieces_strip(const DsPieceGame& game,int screen,const DsBox& top,int ow,DsBox& band,int keepLeft=0){
  DsPieceLayout out;band={};
  if(!ds_pieces_strip_screen(game,screen) || !top.shown() || ow<=0)return out;
  const DsPieceScreen& sc=game.screens[screen];
  const double u=double(top.h)/192;
  auto px=[&](int ds){return std::max(1,int(std::lround(ds*u)));};
  const int bh=px(DS_STRIP_H),margin=px(DS_STRIP_MARGIN),gap=px(DS_STRIP_GAP),pad=px(DS_STRIP_PAD);
  const int bx=0,bw=ow;
  band={bx,top.y+top.h-bh,bw,bh};
  std::vector<int> order;
  for(int row=0;row<16;row++)for(int wing=0;wing<2;wing++)
    for(int i=0;i<sc.count;i++)if(sc.pieces[i].row==row && sc.pieces[i].wing==wing)order.push_back(i);
  if(order.empty())return out;
  auto shapeW=[&](const DsPiece& p){return double(ds_piece_lw(p))/double(p.own?p.lh:p.h);};  // width per unit height
  double perH=0;for(int i:order)perH+=shapeW(sc.pieces[i]);
  int h=bh-2*margin-2*pad;
  keepLeft=std::clamp(keepLeft,0,bw/2);
  const int room=bw-keepLeft-2*margin-int(order.size())*2*pad-int(order.size()-1)*gap;
  if(room<=0 || h<=0)return out;
  if(perH*h>room)h=int(room/perH);
  if(h<8)return out;
  int total=0;for(int i:order)total+=int(std::lround(shapeW(sc.pieces[i])*h))+2*pad;
  total+=int(order.size()-1)*gap;
  int x=bx+keepLeft+(bw-keepLeft-total)/2;
  const int y=band.y+(bh-h-2*pad)/2;
  out.screen=screen;out.scale=u;out.placed.resize(sc.count);
  for(int i:order){
    const int w=int(std::lround(shapeW(sc.pieces[i])*h));
    DsPiecePlaced& pl=out.placed[i];
    pl.card={x,y,w+2*pad,h+2*pad};pl.art={x+pad,y+pad,w,h};
    x+=w+2*pad+gap;
  }
  return out;
}

// ONE SCREEN's overlays (after FullDex's one-screen view): a touch screen whose controls sit on the top screen's
// picture in one-screen play, each piece where its screen's place says, as the game would draw them there. HeartGold
// and SoulSilver put the X menu and the save question on the touch screen (Platinum keeps both on the top screen).
namespace ds_pieces_hgss_overlay {
constexpr unsigned char NONE=0;
// The X menu's panel, whole (its seven buttons and the header), at the right edge over the world.
inline constexpr DsPiece XMENU[]={{3,0,162,188,1,0,nullptr,false,0,0,NONE}};
inline constexpr DsPieceDot XMENU_DOTS[]={{3,96,0x494949},{164,96,0x494949},{130,8,0x188241},{220,100,0xc3cbd3},{220,170,0x718a9a}};
inline constexpr DsPiecePlace XMENU_AT[]={{4,4,0.66f,true}};
// "Would you like to save the game?": the message across the foot, the save's summary at the top right, YES and NO
// under it at the right edge.
inline constexpr DsPiece YESNO[]={
  {3,145,250,46,0,0,nullptr,false,0,0,NONE},
  {44,13,168,86,1,0,nullptr,false,0,0,NONE},
  {208,81,47,30,1,1,nullptr,false,0,0,NONE},
  {208,113,47,30,1,2,nullptr,false,0,0,NONE},
};
inline constexpr DsPieceDot YESNO_DOTS[]={{100,7,0x494949},{44,56,0x494949},{211,56,0x494949},{208,96,0xfbfbfb},{208,128,0xfbfbfb}};
inline constexpr DsPiecePlace YESNO_AT[]={{3,145,1,false},{4,6,0.62f,true},{4,66,1.1f,true},{4,104,1.1f,true}};
inline constexpr DsPieceScreen SCREENS[]={
  {"XMENU",XMENU,1,nullptr,0,XMENU_DOTS,5,XMENU_AT},
  {"YESNO",YESNO,4,nullptr,0,YESNO_DOTS,5,YESNO_AT},
};
inline constexpr DsPieceGame GAME={SCREENS,2,ds_pieces_hgss_edge};
}
// The overlay screens of a game by its header's code, else none.
inline const DsPieceGame* ds_pieces_overlays(const char* code){
  if(code && (!std::strncmp(code,"IPK",3) || !std::strncmp(code,"IPG",3)))return &ds_pieces_hgss_overlay::GAME;
  return nullptr;
}
// An overlay screen's pieces over a top screen in an ow wide window. Empty when the screen has no places.
inline DsPieceLayout ds_pieces_overlay(const DsPieceGame& game,int screen,const DsBox& top,int ow){
  DsPieceLayout out;
  if(screen<0 || screen>=game.count || !top.shown() || ow<=0)return out;
  const DsPieceScreen& sc=game.screens[screen];if(!sc.place)return out;
  const double u=double(top.h)/192;
  out.screen=screen;out.scale=u;out.placed.resize(sc.count);
  const int pad=std::max(1,int(std::lround(u)));
  for(int i=0;i<sc.count;i++){
    const DsPiece& p=sc.pieces[i];const DsPiecePlace& at=sc.place[i];
    const int w=int(std::lround(p.w*at.scale*u)),h=int(std::lround(p.h*at.scale*u));
    const int x=at.right?ow-int(std::lround(at.x*u))-w:top.x+int(std::lround(at.x*u));
    const int y=top.y+int(std::lround(at.y*u));
    DsPiecePlaced& pl=out.placed[i];
    pl.art={x,y,w,h};pl.card={x-pad,y-pad,w+2*pad,h+2*pad};
  }
  return out;
}

// A window point on a laid out piece, as the DS point to press; -1 when it's on none. An own piece presses its
// button's middle.
inline int ds_pieces_hit(const DsPieceGame& game,const DsPieceLayout& layout,int px,int py,int& x,int& y){
  if(!layout.shown())return -1;
  const DsPieceScreen& sc=game.screens[layout.screen];
  for(int i=0;i<sc.count;i++){
    const DsPiecePlaced& pl=layout.placed[i];if(!pl.card.contains(px,py))continue;
    const DsPiece& p=sc.pieces[i];
    if(p.own){x=p.x+p.w/2;y=p.y+p.h/2;return i;}
    x=p.x+std::clamp((px-pl.art.x)*p.w/std::max(1,pl.art.w),0,p.w-1);
    y=p.y+std::clamp((py-pl.art.y)*p.h/std::max(1,pl.art.h),0,p.h-1);
    return i;
  }
  return -1;
}
// The same while a press goes on: the point stays on the piece it began on (its nearest edge).
inline void ds_pieces_drag(const DsPieceGame& game,const DsPieceLayout& layout,int piece,int px,int py,int& x,int& y){
  const DsPiece& p=game.screens[layout.screen].pieces[piece];const DsPiecePlaced& pl=layout.placed[piece];
  if(p.own){x=p.x+p.w/2;y=p.y+p.h/2;return;}
  x=p.x+std::clamp((px-pl.art.x)*p.w/std::max(1,pl.art.w),0,p.w-1);
  y=p.y+std::clamp((py-pl.art.y)*p.h/std::max(1,pl.art.h),0,p.h-1);
}

// A piece's art with its rounded corners see-through: copies the touch screen's piece into out (w x h ARGB) and
// clears, from each rounded corner, the background reached without crossing the outline (a few pixels in).
inline void ds_piece_art(const DsPieceGame& game,const DsPiece& p,const uint32_t* px,uint32_t* out){
  for(int y=0;y<p.h;y++)for(int x=0;x<p.w;x++)out[y*p.w+x]=px[(p.y+y)*256+p.x+x]|0xFF000000u;
  const int R=6;
  for(int c=0;c<4;c++){
    if(!(p.corners&(1<<c)))continue;
    int cx=c&1?p.w-1:0,cy=c&2?p.h-1:0;
    int x0=c&1?p.w-R:0,y0=c&2?p.h-R:0;
    std::vector<int> stack{cy*p.w+cx};
    while(!stack.empty()){
      int i=stack.back();stack.pop_back();int x=i%p.w,y=i/p.w;
      if(x<x0 || x>=x0+R || y<y0 || y>=y0+R)continue;
      uint32_t& v=out[i];if(!(v>>24) || game.edge(v))continue;
      v=0;
      if(x>0)stack.push_back(i-1);
      if(x<p.w-1)stack.push_back(i+1);
      if(y>0)stack.push_back(i-p.w);
      if(y<p.h-1)stack.push_back(i+p.w);
    }
  }
}

// ONE SCREEN's menu pages (after FullDex's joined pages): a field menu shown as one picture of what matters on each
// screen. Recognised by colour dots on both screens (no game memory), outside battles. TOUCH: the touch screen alone
// (the top screen is only decoration there); BAND: the touch screen with one strip of the top screen over it (the
// item's description, the window frame's sample); SPREAD: both screens side by side (a menu whose touch screen the
// game never says it wants, so ONE SCREEN used to hide its buttons).
enum DsPageKind { DS_PAGE_TOUCH=1, DS_PAGE_BAND=2, DS_PAGE_SPREAD=3 };
struct DsPageDot { unsigned char screen; short x,y; uint32_t rgb; };   // screen 0 the top, 1 the touch screen
struct DsPage {
  const char* name;
  const DsPageDot* dots;int dotCount;
  int kind;
  DsBox band;   // BAND: the top screen's strip, in DS pixels
};
struct DsPages { const DsPage* pages;int count; };

namespace ds_pages_hgss {
inline constexpr DsPageDot PARTY[]={{0,225,141,0x69cbcb},{0,251,177,0x49c3cb},{0,155,141,0x69cbcb},{1,3,152,0x49c3cb},{1,203,160,0x8adbdb},{1,121,174,0xfbfbfb}};
inline constexpr DsPageDot PARTY_PICK[]={{0,41,173,0x384949},{0,193,173,0x384949},{0,231,177,0x384949},{1,209,165,0xfbc338},{1,247,169,0xfbc338},{1,183,99,0xfbc338}};
inline constexpr DsPageDot BAG[]={{0,3,7,0xfbfbfb},{0,53,7,0xfbfbfb},{0,101,7,0xfbfbfb},{1,15,17,0x0071fb},{1,63,21,0xbababa},{1,163,61,0xbababa}};
inline constexpr DsPageDot DEX[]={{0,55,113,0x282828},{0,237,119,0xeb3030},{0,17,137,0xeb3030},{1,179,23,0x282828},{1,209,11,0xeb3030},{1,247,83,0xeb3030}};
inline constexpr DsPageDot OPTIONS[]={{0,17,39,0x718a9a},{0,187,121,0xe3ebeb},{0,9,3,0x718a9a},{1,211,63,0x3892d3},{1,155,35,0x49a2eb},{1,73,29,0x3892d3}};
inline constexpr DsPage PAGES[]={
  {"PARTY",PARTY,6,DS_PAGE_TOUCH,{}},
  {"PARTY PICK",PARTY_PICK,6,DS_PAGE_BAND,{0,142,256,50}},   // a creature picked: its strip (name, held item) over the choices
  {"BAG",BAG,6,DS_PAGE_BAND,{0,144,256,48}},
  {"DEX",DEX,6,DS_PAGE_TOUCH,{}},
  {"OPTIONS",OPTIONS,6,DS_PAGE_BAND,{0,142,256,50}},
};
inline constexpr DsPages GAME={PAGES,5};
}
namespace ds_pages_platinum {
inline constexpr DsPageDot DEX_LIST[]={{0,193,63,0x717151},{0,249,17,0x8a8a8a},{0,239,185,0x8a8a8a},{1,73,128,0x82db61},{1,15,170,0x82db61},{1,53,28,0x82db61}};
inline constexpr DsPageDot DEX_ENTRY[]={{0,79,3,0x828271},{0,213,141,0xfbfbfb},{0,33,159,0xfbfbfb},{1,57,131,0x20dbf3},{1,185,131,0x20dbf3},{1,39,89,0xaac38a}};
inline constexpr DsPage PAGES[]={
  {"DEX LIST",DEX_LIST,6,DS_PAGE_SPREAD,{}},
  {"DEX ENTRY",DEX_ENTRY,6,DS_PAGE_SPREAD,{}},
};
inline constexpr DsPages GAME={PAGES,2};
}
inline const DsPages* ds_pages_for(const char* code){
  if(code && (!std::strncmp(code,"IPK",3) || !std::strncmp(code,"IPG",3)))return &ds_pages_hgss::GAME;
  if(code && !std::strncmp(code,"CPU",3))return &ds_pages_platinum::GAME;
  return nullptr;
}
// The page both screens show, else -1. Every dot within 20 a channel, after the screen's brightness: the menus fade in
// from black (master brightness, or each screen on its own), so a screen's dots may all be dimmed by one factor k
// (from 0.3 up; the tolerance shrinks with it). full: every screen matched at full brightness. With dark (the field says a menu is open), a screen still black passes as long as the other matches.
inline int ds_page_detect(const DsPages& game,const uint32_t* top,const uint32_t* touch,bool dark=false,bool* full=nullptr){
  if(full)*full=false;
  for(int p=0;p<game.count;p++){
    const DsPage& pg=game.pages[p];if(pg.dotCount<=0)continue;
    bool ok=true;int lit=0,used=0;double kMin=1;
    for(int sc=0;sc<2 && ok;sc++){
      const uint32_t* px=sc?touch:top;double got=0,want=0;int n=0;bool black=true;
      auto at=[&](const DsPageDot& d){return px[std::clamp<int>(d.y,0,191)*256+std::clamp<int>(d.x,0,255)];};
      for(int i=0;i<pg.dotCount;i++){const DsPageDot& d=pg.dots[i];if(d.screen!=sc)continue;n++;
        const uint32_t c=at(d);
        for(int sh=0;sh<24;sh+=8){got+=c>>sh&255;want+=d.rgb>>sh&255;if(int(c>>sh&255)>12)black=false;}}
      if(!n)continue;
      used++;
      if(dark && black)continue;
      const double k=want>0?std::min(1.0,got/want):1.0;
      if(k<0.3){ok=false;break;}
      kMin=std::min(kMin,k);
      const int tol=std::max(6,int(std::lround(20*k)));   // a dim screen has dim errors too
      for(int i=0;i<pg.dotCount && ok;i++){const DsPageDot& d=pg.dots[i];if(d.screen!=sc)continue;
        const uint32_t c=at(d);
        for(int sh=0;sh<24 && ok;sh+=8)ok=std::abs(int(c>>sh&255)-int(std::lround((d.rgb>>sh&255)*k)))<=tol;}
      if(ok)lit++;
    }
    if(ok && lit>0){if(full)*full=kMin>=0.9 && lit==used;return p;}
  }
  return -1;
}
// A BAND page in an ow x oh window: the strip of the top screen (bandOut) over the touch screen (touchOut), one
// width, as large as fits (whole multiples from 3x), centred.
inline void ds_page_band(const DsPage& pg,int ow,int oh,DsBox& bandOut,DsBox& touchOut){
  bandOut={};touchOut={};
  const int bh=pg.band.h;if(bh<=0)return;
  const DsBox all=ds_fit(0,0,ow,oh,256,192+bh);if(!all.shown())return;
  const int b=int(std::lround(double(all.h)*bh/(192+bh)));
  bandOut={all.x,all.y,all.w,b};touchOut={all.x,all.y+b,all.w,all.h-b};
}
