// GPL-3.0. ONE SCREEN's battle band and X menu panel (ds_band.h) on the windows players have: every button whole,
// inside its room and clear of the others, a press on it landing in the game's own button, and the controller's steps.
#include "ds_band.h"
#include <cassert>
#include <cstdio>

static const int SIZES[][2]={{1920,1080},{1920,1200},{1280,800},{1280,720},{1024,768}};
static bool overlap(const DsBox& a,const DsBox& b){return a.shown() && b.shown() && a.x<b.x+b.w && b.x<a.x+a.w && a.y<b.y+b.h && b.y<a.y+a.h;}
static bool inside(const DsBox& b,const DsBox& r){return b.x>=r.x && b.y>=r.y && b.x+b.w<=r.x+r.w && b.y+b.h<=r.y+r.h;}
using Screen=std::vector<uint32_t>;
static void rect(Screen& s,int x,int y,int w,int h,uint32_t c){for(int j=y;j<y+h;j++)for(int i=x;i<x+w;i++)if(i>=0 && i<256 && j>=0 && j<192)s[j*256+i]=0xff000000u|c;}

// Every button of a band: shown (or known to be missing), in the room, clear of the rest, pressing its own piece.
static void buttons(const DsPieceGame& game,const DsBand& b,const DsBox& room,int expected){
  const DsPieceScreen& sc=game.screens[b.lay.screen];int shown=0;
  for(int i=0;i<sc.count;i++){
    const DsBox& c=b.lay.placed[i].card;if(!c.shown())continue;
    shown++;assert(inside(c,room));
    for(int k=0;k<i;k++)assert(!overlap(c,b.lay.placed[k].card));
    const int pts[3][2]={{c.x,c.y},{c.x+c.w/2,c.y+c.h/2},{c.x+c.w-1,c.y+c.h-1}};
    for(auto& p:pts){int x=-1,y=-1;assert(ds_pieces_hit(game,b.lay,p[0],p[1],x,y)==i);
      const DsPiece& pc=sc.pieces[i];assert(x>=pc.x && x<pc.x+pc.w && y>=pc.y && y<pc.y+pc.h);}
  }
  assert(shown==expected);
  for(const DsBandFace& f:b.faces)assert(f.w>0 && f.w<=1024 && f.h>0 && f.h<=512 && f.art.size()==size_t(f.w)*f.h && inside(f.box,room));
}

static void gen4(const DsPieceGame& game,const char* name){
  Screen px(256*192,0xfff8f8e8u);
  rect(px,20,34,216,93,0xe83038);rect(px,110,70,36,12,0xffffff);        // FIGHT and its word
  rect(px,1,144,254,48,0xe89828);rect(px,34,164,14,8,0xffffff);
  for(auto& sz:SIZES){
    const int ow=sz[0],oh=sz[1];const DsBox top=ds_place(DSL_ONE,ow,oh,false,false).top;
    const double u=top.h/192.0;
    for(int screen=0;screen<2;screen++){
      const DsBand b=ds_band_gen4(game,screen,px.data(),top,ow,1);
      assert(b.shown());
      const DsBox band{0,top.y,ow,top.h};
      buttons(game,b,b.panel,screen?5:4);
      assert(inside(b.panel,band) && b.panel.x+b.panel.w==ow);
      // The message keeps its place at the left on a wide window; none on a narrow one.
      assert(b.message.shown()==(ow/u>=300));
      if(b.message.shown())assert(b.message.x==0 && !overlap(b.message,b.panel) && !overlap(b.messageEdge,b.panel) &&
                                  b.messageEdge.x==b.message.x+b.message.w && b.message.y==b.panel.y && b.message.w>=int(120*u));
      auto at=[&](int i){return b.lay.placed[i].card;};
      if(!screen){
        // FIGHT over BAG and RUN, POKeMON at the right end.
        assert(at(0).y<at(1).y && at(1).y==at(3).y && at(3).y==at(2).y && at(1).x<at(3).x && at(3).x<at(2).x);
        assert(at(0).x==at(1).x && std::abs(at(0).x+at(0).w-at(3).x-at(3).w)<=1);
      }else assert(at(0).x==at(2).x && at(1).x==at(3).x && at(0).y==at(1).y && at(0).x<at(1).x && at(0).y<at(2).y && at(4).x>at(1).x);
      int lit=0;for(auto& f:b.faces)if(f.ring==0xffffffffu){lit++;assert(f.piece==1 && !f.shaded);}
      assert(lit==1);
      if(!screen)std::printf("%s %dx%d: message %d px, FIGHT %dx%d\n",name,ow,oh,b.message.w,at(0).w,at(0).h);
    }
    // FIGHT's word is in the middle of its button, unsqueezed.
    const DsBand b=ds_band_gen4(game,0,px.data(),top,ow,0);const DsBandFace& f=b.faces[0];
    int x0=f.w,x1=-1;for(int i=0;i<f.w*f.h;i++)if((f.art[i]&0xffffff)==0xffffff){x0=std::min(x0,i%f.w);x1=std::max(x1,i%f.w);}
    assert(x1-x0+1==36 && std::abs((x0+x1)/2-f.w/2)<=(&game==&ds_pieces_hgss::GAME?3:6));
  }
  assert(!ds_band_gen4(game,2,px.data(),{0,0,1024,768},1024,0).shown());   // the bag is a page of its own
}

static void gen5(bool sequel){
  Screen px(256*192,0xff514949u),top(256*192,0xff206060u);
  rect(top,8,154,1,20,0xffffff);rect(top,129,154,1,20,0xffffff);           // a message to x 129
  const DsPieceGame& game=sequel?ds_band_black2::GAME:ds_band_black::GAME;
  for(int i=0;i<4;i++){rect(px,2+128*(i&1),34+48*(i/2),124,44,0x000000);rect(px,4+128*(i&1),36+48*(i/2),120,40,0x514949);}
  for(auto& sz:SIZES){
    const int ow=sz[0],oh=sz[1];const DsBox t=ds_place(DSL_ONE,ow,oh,false,false).top;const double u=t.h/192.0;
    for(int right:{ow,t.x+t.w})for(int screen=0;screen<2;screen++){
      const DsBand b=ds_band_gen5(sequel,screen,px.data(),top.data(),t,right);
      const DsBox room{t.x+int(130*u),t.y+int(144*u),right-t.x-int(130*u),int(48*u)};   // right of the words, on the band
      const bool back=screen && b.lay.placed[4].card.shown();
      buttons(game,b,room,screen?(back?5:4):4);
      assert(!b.message.shown() && !b.panel.shown());
      if(screen){
        const DsBandFace& f=b.faces[0];
        assert(!(f.art[0]>>24) && f.art[20*256+60]>>24);   // the field round a move is gone, its inside isn't
      }
    }
  }
  // The game's cursor on RUN: RUN has the corners.
  rect(px,96,150,3,3,sequel?0xc31028:0xfb0092);rect(px,158,186,3,3,sequel?0xc31028:0xfb0092);
  const DsBand b=ds_band_gen5(sequel,0,px.data(),top.data(),{0,0,1024,768},1024);
  for(auto& f:b.faces)assert(f.brackets==(f.piece==2));
}

static void xmenu(bool sequel){
  Screen px(256*192,sequel?0xff202020u:0xfffbfbfbu);
  const DsPieceGame& game=sequel?ds_band_xmenu::BLACK2_GAME:ds_band_xmenu::BLACK_GAME;
  const DsPieceScreen& sc=game.screens[0];
  assert(!ds_band_xmenu_gen5(sequel,px.data(),{0,0,1024,768},1024).shown());   // sliding in: nothing yet
  for(int n:{6,5,3}){
    std::fill(px.begin(),px.end(),sequel?0xff202020u:0xfffbfbfbu);
    for(int i=0;i<n;i++){const DsPiece& p=sc.pieces[i];
      rect(px,p.x,p.y,p.w,p.h,sequel?0xc0c0c0:0x303030);rect(px,p.x+40,p.y+12,40,10,0xffffff);}
    for(auto& sz:SIZES){
      const int ow=sz[0],oh=sz[1];const DsBox t=ds_place(DSL_ONE,ow,oh,false,false).top;
      const DsBand b=ds_band_xmenu_gen5(sequel,px.data(),t,ow);
      buttons(game,b,b.panel,n);
      assert(inside(b.panel,{ow/2,0,ow/2,oh}) && ow-b.panel.x-b.panel.w<=int(4*t.h/192.0));
      assert(std::abs(b.panel.y+b.panel.h/2-(t.y+t.h/2))<=2);
    }
  }
}

static void steps(){
  enum {FIGHT,BAG,POKEMON,RUN};
  assert(ds_band_step(FIGHT,0,1,true)==RUN && ds_band_step(FIGHT,0,1,false)==BAG);
  assert(ds_band_step(FIGHT,-1,0,true)==BAG && ds_band_step(FIGHT,1,0,true)==POKEMON && ds_band_step(FIGHT,0,-1,true)==FIGHT);
  assert(ds_band_step(BAG,1,0,true)==RUN && ds_band_step(RUN,1,0,true)==POKEMON && ds_band_step(POKEMON,1,0,true)==POKEMON);
  assert(ds_band_step(BAG,1,0,false)==POKEMON && ds_band_step(POKEMON,-1,0,false)==BAG && ds_band_step(BAG,-1,0,true)==BAG);
  for(int p:{BAG,POKEMON,RUN})assert(ds_band_step(p,0,-1,true)==FIGHT && ds_band_step(p,0,1,true)==p && ds_band_step(p,0,0,true)==p);
}

int main(){
  gen4(ds_pieces_hgss::GAME,"HeartGold");gen4(ds_pieces_platinum::GAME,"Platinum");gen4(ds_pieces_diamond::GAME,"Diamond");
  gen5(false);gen5(true);xmenu(false);xmenu(true);steps();
  std::puts("ds band ok");
}
