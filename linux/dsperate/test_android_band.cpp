// GPL-3.0. The Android app's battle band and X menu panel (app/src/main/cpp/nds/pk_nds_band.cpp): the list of numbers it
// hands the app says the same as ds_band.h's band, for each game's buttons. With arguments it writes the list for two
// real screens: test <game code> <what 1-3> <top.argb> <touch.argb> <window w> <window h> <chosen> <out>.
#include "pk_nds_band.h"
#include "pk_nds_field.h"
#include "ds_band.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <string>

using Screen=std::vector<uint32_t>;
static void rect(Screen& s,int x,int y,int w,int h,uint32_t c){for(int j=y;j<y+h;j++)for(int i=x;i<x+w;i++)if(i>=0 && i<256 && j>=0 && j<192)s[j*256+i]=0xff000000u|c;}
static void outline(Screen& s,int x,int y,int w,int h,uint32_t c){rect(s,x,y,w,1,c);rect(s,x,y+h-1,w,1,c);rect(s,x,y,1,h,c);rect(s,x+w-1,y,1,h,c);}

struct Face {int place;DsBox box;int w,h,bits;uint32_t ring;std::vector<uint32_t> art;};
struct Read {std::vector<DsBox> places,touch;DsBox panel;uint32_t color=0;int border=0;std::vector<Face> faces;};
static Read read(const std::vector<int32_t>& n){
  Read r;size_t at=0;auto next=[&]{assert(at<n.size());return n[at++];};
  auto box=[&]{DsBox b;b.x=next();b.y=next();b.w=next();b.h=next();return b;};
  for(int i=next();i>0;i--){r.places.push_back(box());r.touch.push_back(box());}
  r.panel=box();r.color=next();r.border=next();
  for(int i=next();i>0;i--){
    Face f;f.place=next();f.box=box();f.w=next();f.h=next();f.bits=next();f.ring=next();
    for(int k=0;k<f.w*f.h;k++)f.art.push_back(next());
    r.faces.push_back(f);
  }
  assert(at==n.size());return r;
}
static bool same(const DsBox& a,const DsBox& b){return a.x==b.x && a.y==b.y && a.w==b.w && a.h==b.h;}
static PkNdsBandAsk asked(int what,const DsBox& top,int ow,int right,int chosen){
  PkNdsBandAsk a;a.what=what;a.x=top.x;a.y=top.y;a.w=top.w;a.h=top.h;a.windowW=ow;a.right=right;a.chosen=chosen;return a;
}
static std::vector<uint32_t> load(const char* path){
  std::vector<uint32_t> px(256*192);FILE* f=std::fopen(path,"rb");
  if(!f || std::fread(px.data(),4,px.size(),f)!=px.size()){std::fprintf(stderr,"can't read %s\n",path);std::exit(1);}
  std::fclose(f);return px;
}
static PkNdsBandGame gameOf(const char* code){
  const bool gen5=!std::strncmp(code,"IR",2) || !std::strcmp(code,"IMWE"),diamond=!std::strncmp(code,"AD",2) || !std::strncmp(code,"AP",2);
  PkNdsFieldGame field{};
  if(gen5){field.gen=5;field.battleOverlay=code[2]=='E' || code[2]=='D' || code[2]=='W'?167:0;}
  return pk_nds_band_game(diamond?nullptr:&field,&field,code);
}

int main(int argc,char** argv){
  if(argc==9){
    const PkNdsBandGame g=gameOf(argv[1]);const int ow=std::atoi(argv[5]),oh=std::atoi(argv[6]);
    const DsBox top=ds_place(DSL_ONE,ow,oh,false,false).top;std::vector<int32_t> out;
    const Screen t=load(argv[3]),b=load(argv[4]);
    pk_nds_band_make(g,asked(std::atoi(argv[2]),top,ow,ow,std::atoi(argv[7])),t.data(),b.data(),out);
    FILE* f=std::fopen(argv[8],"wb");if(!f)return 1;
    std::fwrite(out.data(),4,out.size(),f);std::fclose(f);std::printf("%zu numbers\n",out.size());return 0;
  }
  Screen top(256*192,0xff305838u);rect(top,0,144,256,48,0x202020);rect(top,20,155,60,10,0xffffff);
  assert(!PkNdsBandGame{}.any());
  assert(gameOf("CPUE").battle==&ds_pieces_platinum::GAME && !gameOf("CPUE").menu && gameOf("ADAE").battle==&ds_pieces_diamond::GAME);
  assert(gameOf("IPKE").battle==&ds_pieces_hgss::GAME && gameOf("IPKE").menu==&ds_pieces_hgss_overlay::GAME);
  assert(gameOf("IRBO").gen5 && !gameOf("IRBO").sequel && gameOf("IREO").sequel && gameOf("IMWE").sequel);
  std::vector<int32_t> n;
  for(auto& sz:{std::pair<int,int>{1920,1080},{1920,1200},{1280,800},{2560,1600}}){
    const int ow=sz.first,oh=sz.second;const DsBox place=ds_place(DSL_ONE,ow,oh,false,false).top;
    // Gen 4's commands: the message first, then each button; nothing while the touch screen has no buttons.
    for(const char* code:{"IPKE","CPUE","ADAE"}){
      const PkNdsBandGame g=gameOf(code);
      Screen px(256*192,0xfff8f8e8u);
      pk_nds_band_make(g,asked(1,place,ow,ow,1),top.data(),px.data(),n);assert(n.empty());
      rect(px,20,34,216,93,0xe83038);
      const DsPieceScreen& sc=g.battle->screens[0];
      for(int i=0;i<sc.checkCount;i++)outline(px,sc.checks[i].x,sc.checks[i].y,sc.checks[i].w,sc.checks[i].h,0x202020);
      pk_nds_band_make(g,asked(1,place,ow,ow,1),top.data(),px.data(),n);assert(!n.empty());
      const Read r=read(n);const DsBand b=ds_band_gen4(*g.battle,0,px.data(),place,ow,1);
      assert(r.places.size()==4 && r.faces.size()==b.faces.size()+1 && same(r.panel,b.panel) && r.color==b.panelColor);
      for(int i=0;i<4;i++)assert(same(r.places[i],b.lay.placed[i].art) && r.touch[i].x==sc.pieces[i].x && r.touch[i].w==sc.pieces[i].w);
      const Face& m=r.faces[0];
      assert(m.place==-1 && m.h==48 && m.box.x==0 && m.box.x+m.box.w==b.messageEdge.x+b.messageEdge.w);
      assert(m.art[11*m.w+20]==0xffffffffu && m.art[0]==m.art[m.w-1]);
      for(size_t i=0;i<b.faces.size();i++)assert(same(r.faces[i+1].box,b.faces[i].box) && r.faces[i+1].art==b.faces[i].art);
      assert(r.faces[2].place==1 && !(r.faces[2].bits&PK_NDS_BAND_SHADED) && (r.faces[1].bits&PK_NDS_BAND_SHADED));
      pk_nds_band_make(g,asked(2,place,ow,ow,0),top.data(),px.data(),n);assert(n.empty());   // the moves aren't up
      assert(!pk_nds_band_menu_drawn(g,px.data()));
    }
    // Gen 5: no message of its own, the buttons inside the picture.
    for(const char* code:{"IRBO","IREO"}){
      Screen px(256*192,0xff282828u);
      pk_nds_band_make(gameOf(code),asked(1,place,ow,place.x+place.w,-1),top.data(),px.data(),n);
      const Read r=read(n);assert(r.places.size()==4 && r.faces.size()==4 && !r.panel.shown());
      for(auto& b:r.places)assert(b.shown() && b.x+b.w<=place.x+place.w);
    }
    // HeartGold's X menu: the whole panel on a card at the window's right edge.
    Screen px(256*192,0xff000000u);const DsPieceScreen& x=ds_pieces_hgss_overlay::GAME.screens[0];
    for(int i=0;i<x.dotCount;i++)rect(px,x.dots[i].x,x.dots[i].y,1,1,x.dots[i].rgb);
    const PkNdsBandGame hg=gameOf("IPKE");assert(pk_nds_band_menu_drawn(hg,px.data()));
    pk_nds_band_make(hg,asked(3,place,ow,ow,-1),top.data(),px.data(),n);
    const Read r=read(n);assert(r.places.size()==1 && r.faces.size()==1 && r.faces[0].bits==PK_NDS_BAND_CARD);
    assert(r.places[0].x>ow/2 && r.places[0].x+r.places[0].w<=ow && r.touch[0].w==162);
  }
  std::puts("Android band: PASS");
}
