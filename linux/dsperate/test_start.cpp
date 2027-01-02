// GPL-3.0. ONE SCREEN from the title on and MENU AT THE EDGE (ds_start.h): which intro choice is up, where its buttons go,
// what A and B press, the name keyboard's page, and the edge column with its way through Gen 5's menu.
#include "ds_start.h"
#include <cassert>
#include <cstdio>

using Screen=std::vector<uint32_t>;
static const int SIZES[][2]={{1920,1080},{1920,1200},{1280,800},{2560,1600}};
static void rect(Screen& s,int x,int y,int w,int h,uint32_t c){for(int j=y;j<y+h;j++)for(int i=x;i<x+w;i++)if(i>=0 && i<256 && j>=0 && j<192)s[j*256+i]=0xff000000u|c;}
static bool inside(const DsBox& b,int ow,int oh){return b.x>=0 && b.y>=0 && b.x+b.w<=ow && b.y+b.h<=oh;}
static bool apartBoxes(const DsBox& a,const DsBox& b){return a.x+a.w<=b.x || b.x+b.w<=a.x || a.y+a.h<=b.y || b.y+b.h<=a.y;}

static void choices(const DsPieceGame& game){
  for(int i=0;i<game.count;i++){
    const DsPieceScreen& sc=game.screens[i];
    Screen px(256*192,0xff000000u);assert(ds_pieces_detect(game,px.data())<0);
    for(int d=0;d<sc.dotCount;d++)rect(px,sc.dots[d].x-1,sc.dots[d].y-1,3,3,sc.dots[d].rgb);
    assert(ds_pieces_detect(game,px.data())==i);
    for(auto& sz:SIZES){
      const DsBox top=ds_place(DSL_ONE,sz[0],sz[1],false,false).top;
      const DsBand b=ds_start_band(game,i,px.data(),top,sz[0]);
      assert(b.shown() && int(b.lay.placed.size())==sc.count && int(b.faces.size())==sc.count);
      for(int p=0;p<sc.count;p++){
        const DsBox& at=b.lay.placed[p].art;
        assert(at.shown() && inside(at,sz[0],sz[1]));
        for(int q=0;q<p;q++)assert(apartBoxes(at,b.lay.placed[q].art));
        int x=0,y=0;assert(ds_pieces_hit(game,b.lay,at.x+at.w/2,at.y+at.h/2,x,y)==p);
        const DsPiece& piece=sc.pieces[p];assert(x>=piece.x && x<piece.x+piece.w && y>=piece.y && y<piece.y+piece.h);
      }
    }
  }
}

// The card under the controller's cursor pulses inside its frame, whichever it is: the cards are told all the same.
static void pulsing(){
  const DsPieceScreen& sc=ds_start_hgss::SCREENS[1];assert(!std::strcmp(sc.name,"GENDER"));
  for(int lit=0;lit<2;lit++)for(uint32_t c:{0x9a6100u,0xdba241u,0xfbe382u}){
    Screen px(256*192,0xffc38230u);
    for(int i=0;i<2;i++){const DsPiece& p=sc.pieces[i];rect(px,p.x,p.y,p.w,p.h,0x383838);rect(px,p.x+3,p.y+3,p.w-6,p.h-6,i==lit?c:0xdba241);}
    assert(ds_pieces_detect(ds_start_hgss::GAME,px.data())==1);
  }
}

static void keys(){
  const DsPieceGame& pt=ds_start_platinum::GAME;
  int yesno=-1,ball=-1;for(int i=0;i<pt.count;i++)(!std::strcmp(pt.screens[i].name,"YESNO")?yesno:ball)=i;
  DsStartKeys k;int x=0,y=0;uint32_t held=1;
  assert(!k.tick(&pt,yesno,held,x,y) && held==0);   // A still held from the line before
  held=0;assert(!k.tick(&pt,yesno,held,x,y));
  held=1|16;assert(k.tick(&pt,yesno,held,x,y) && held==16);const int yesY=y;
  held=0;k.tick(&pt,yesno,held,x,y);
  held=2;assert(k.tick(&pt,yesno,held,x,y) && y>yesY);
  held=0;k.tick(&pt,-1,held,x,y);k.tick(&pt,ball,held,x,y);
  held=1;assert(k.tick(&pt,ball,held,x,y) && held==1);   // the ball keeps A for the professor's pages
  held=2;assert(!k.tick(&pt,ball,held,x,y) && held==2);
  held=1;assert(!k.tick(&ds_start_hgss::GAME,0,held,x,y) && held==1);   // HeartGold's take A themselves
}

static void names(bool gen5){
  const DsPage& pg=ds_start_name_pages(gen5)->pages[0];
  Screen top(256*192,0xff000000u),px(256*192,0xff000000u);
  assert(!ds_start_name_band(gen5,top.data(),px.data(),1280,800).shown());
  for(int i=0;i<pg.dotCount;i++)rect(pg.dots[i].screen?px:top,pg.dots[i].x-1,pg.dots[i].y-1,3,3,pg.dots[i].rgb);
  for(auto& sz:SIZES){
    const DsBand b=ds_start_name_band(gen5,top.data(),px.data(),sz[0],sz[1]);
    assert(b.shown() && b.panel.w==sz[0] && b.panel.h==sz[1] && b.faces.size()==2);
    const DsBox& q=b.faces[0].box,&k=b.faces[1].box;
    assert(inside(q,sz[0],sz[1]) && inside(k,sz[0],sz[1]) && apartBoxes(q,k) && q.y<k.y && k.w*3==k.h*4);
  }
}

static void touchOnly(){
  Screen top(256*192,0xff000000u),px(256*192,0xff6060f0u);rect(px,20,20,100,100,0xffffff);
  assert(ds_start_touch_only(top.data(),px.data()));
  std::fill(top.begin(),top.end(),0xffc38230u);assert(!ds_start_touch_only(top.data(),px.data()));   // words still fading in
  assert(!ds_start_mark(top.data()));
  rect(top,213,172,3,3,0xfbbac3);rect(top,223,176,3,3,0xfbbac3);rect(top,218,160,3,3,0xffffff);assert(ds_start_mark(top.data()));
}

static void columns(){
  Screen px(256*192,0xff18cb71u);
  for(auto& sz:SIZES)assert(!ds_edge_hgss_band(px.data(),ds_place(DSL_ONE,sz[0],sz[1],false,false).top,sz[0]).shown());
  rect(px,2,95,3,3,0x494949);rect(px,163,95,3,3,0x494949);rect(px,129,7,3,3,0x188241);
  for(int i:{0,2,5}){const DsPiece& p=ds_edge_hgss::ICONS[i];rect(px,p.x+10,p.y+8,20,4,0x187941);}   // three icons so far
  DsEdgeMenu menu;
  for(auto& sz:SIZES){
    const int ow=sz[0],oh=sz[1];const DsBox top=ds_place(DSL_ONE,ow,oh,false,false).top;const double u=top.h/192.0;
    const DsBand b=ds_edge_hgss_band(px.data(),top,ow);
    assert(b.faces.size()==3 && b.faces[1].piece==2 && !b.lay.placed[1].art.shown() && b.lay.placed[5].art.shown());
    assert(inside(b.panel,ow,oh) && b.panel.w<37*u && ow-b.panel.x-b.panel.w<=3*u+1);
    assert(b.panel.y>=top.y+int(27*u) && b.panel.y+b.panel.h<=top.y+int(161*u)+1);
    const DsBand one=ds_edge_unova_band(menu,top,ow);   // no look at the menu yet: one button that opens it
    assert(one.faces.size()==1 && one.faces[0].piece==DsEdgeMenu::OPEN && inside(one.panel,ow,oh));
  }
}

static void edgeMenu(bool sequel){
  const DsPieceGame& game=sequel?ds_band_xmenu::BLACK2_GAME:ds_band_xmenu::BLACK_GAME;
  const DsPieceScreen& sc=game.screens[0];
  DsEdgeMenu m;DsBand band;band.lay.screen=0;band.lay.placed.resize(6);band.lay.placed[0].art={0,0,10,10};
  auto menu=[&](int count,uint32_t c){band.faces.clear();for(int i=0;i<count;i++){DsBandFace f;f.piece=i;f.w=126;f.h=44;f.art.assign(126*44,c);band.faces.push_back(f);}};
  menu(6,1);for(int i=0;i<5;i++)m.learn(band);
  assert(m.seen.size()==6);
  for(int i=0;i<20;i++){menu(i<10?6:4,2+i);m.learn(band);}   // sliding out: what stood still is kept
  assert(m.seen.size()==6 && m.seen[1].art[0]==1);
  const uint32_t litBlue=sequel?0x103850u:0x0082aau;   // Black 2's is the darker one
  // The button the cursor lights keeps its plain look once that was seen; the first one lit gets its own later.
  band.faces.clear();for(int i=0;i<6;i++){DsBandFace f;f.piece=i;f.w=126;f.h=44;f.art.assign(126*44,i==2?litBlue:1u);band.faces.push_back(f);}
  for(int i=0;i<6;i++)m.learn(band);
  assert(m.seen[2].art[0]==1 && m.lit==0);
  DsEdgeMenu fresh;for(int i=0;i<6;i++)fresh.learn(band);
  assert(fresh.seen[2].art[0]==litBlue && fresh.lit==4u);
  band.faces[2].art.assign(126*44,1u);for(int i=0;i<6;i++)fresh.learn(band);
  assert(fresh.seen[2].art[0]==1 && fresh.lit==0);
  m.press(3);assert(m.running());m.press(1);assert(m.slot==3);
  int x=-1,y=-1,pressed=0,touched=0;
  for(int f=0;f<60 && m.running();f++){
    uint32_t keys=0;const bool t=m.tick(sequel,f>20,keys,x,y);
    pressed+=(keys>>10)&1;touched+=t;
    if(t)assert(x>=sc.pieces[3].x && x<sc.pieces[3].x+sc.pieces[3].w && y>=sc.pieces[3].y && y<sc.pieces[3].y+sc.pieces[3].h);
  }
  assert(!m.running() && pressed==DsEdgeMenu::HOLD && touched>=5);
  m.press(0);for(int f=0;f<200;f++){uint32_t keys=0;assert(!m.tick(sequel,false,keys,x,y));}   // the menu never came
  assert(!m.running());
}

int main(){
  assert(ds_start_game("IPKE")==&ds_start_hgss::GAME && ds_start_game("IPGE")==&ds_start_hgss::GAME);
  assert(ds_start_game("CPUE")==&ds_start_platinum::GAME && !ds_start_game("IRBO") && !ds_start_game("ADAE"));
  choices(ds_start_hgss::GAME);choices(ds_start_platinum::GAME);
  pulsing();keys();names(false);names(true);touchOnly();columns();edgeMenu(false);edgeMenu(true);
  std::puts("ds start ok");
}
