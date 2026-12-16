// GPL-3.0. Platinum inventory adapter for the established ItemsScreen renderer.
#include "bag_view.h"
#include "browser.h"
#include "companion_style.h"
#include "map_art.h"
#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>
extern "C" {
#include "pd_games.h"
}
extern "C" {
#include "pd_machines.h"
#include "pd_tables.h"
#include "pd_tr.h"
#include "pd_ui.h"
}
namespace {
// Android's PlatinumBag, HeartGoldBag and BlackBag.
constexpr pd_bag_palette platinum{
  {{0x717992,2},{0xBAD3DB,1},{0xDBEBEB,2}},{{0x51619A,1},{0xA2AAF3,1}},
  3,2,2,0xFBFBFB,0,0x101820,0xAABABA,0x101820,0xAABABA,0xF3AA51,
  0x7151F3,0xFBFBFB,0x303030,0,0
};
constexpr pd_bag_palette johto{
  {{0x515151,2},{0xBABABA,2},{0xDBDBDB,1}},{{0x000000,1},{0x717179,1}},
  3,2,2,0xFBFBFB,0xDBDBDB,0x515151,0xDBDBDB,0x515151,0xDBDBDB,0xE30000,
  0x92929A,0xFBFBFB,0x515959,0,0
};
constexpr pd_bag_palette unova{
  {{0x282828,1},{0xB2B2B2,1},{0x282828,1},{0x616161,2}},{{0x004192,1},{0x1871E3,1}},
  4,3,2,0x303030,0x2069D3,0xFBFBFB,0x616161,0xFBFBFB,0x282828,0x088AFB,
  0x0049A2,0xFBFBFB,0x7992AA,0,0
};
// The same sampled palettes remapped with Android NightColors.
constexpr pd_bag_palette platinumNight{
  {{0x292A2C,2},{0x30383A,1},{0x343E3E,2}},{{0x25262C,1},{0x292B42,1}},
  3,2,2,0x3D3D3D,0,0xE4E8EC,0x414646,0xE4E8EC,0x414646,0xF3AA51,
  0x28233C,0xB6B6B6,0x303030,0,0
};
constexpr pd_bag_palette johtoNight{
  {{0x232323,2},{0x333333,2},{0x383838,1}},{{0x171717,1},{0x282829,1}},
  3,2,2,0x3D3D3D,0x4A4A4A,0xDBDBDB,0x4A4A4A,0xDBDBDB,0x4A4A4A,0xE30000,
  0x2D2D2E,0xB6B6B6,0x353636,0,0
};
constexpr pd_bag_palette unovaNight{
  {{0x1D1D1D,1},{0x323232,1},{0x1D1D1D,1},{0x252525,2}},{{0x18212C,1},{0x202934,1}},
  4,3,2,0x1E1E1E,0x2E3948,0xB6B6B6,0x373737,0xB6B6B6,0x2F2F2F,0x088AFB,
  0x19222E,0xB6B6B6,0x3A3F43,0,0
};
// What the BAG's callbacks read: the companion's snapshot and the cart's DEX tables (the machines' fits).
struct BagContext {
  const DsCompanion* s;
  const DsDexArt* art;
};
// A TM / HM's move name ("TM24 Thunderbolt"), its facts and who in the party can learn it (Machines.kt's DS rows).
const char* machine_move(void* data,int item){
  const auto* b=static_cast<BagContext*>(data);
  const auto m=ds_item_machine(b->art,b->s->game,item);
  return m.move>0?ds_move(m.move,b->s->game):nullptr;
}
bool machine_facts(void* data,int item,char* out,int len){
  const auto* b=static_cast<BagContext*>(data);
  const DsGame game=b->s->game;
  const auto m=ds_item_machine(b->art,game,item);
  if(m.move<=0)return false;
  pd_move_facts f{ds_move_type(m.move,game),ds_move_power(m.move,game),-1,-1,-1};
  // Accuracy, PP and category from the retail tables only; a hack's own moves show their type and power.
  if(ds_retail_moves(game))pd_ds_move_facts(ds_unova(game),m.move,&f.accuracy,&f.pp,&f.kind);
  pd_machine_facts_line(&f,f.type>=0?pd_type_name(nullptr,f.type):nullptr,out,len);
  return true;
}
bool machine_party(void* data,int item,char* out,int len){
  const auto* b=static_cast<BagContext*>(data);
  const DsGame game=b->s->game;
  const auto m=ds_item_machine(b->art,game,item);
  if(m.move<=0 || !b->art || b->s->party.empty())return false;
  // The party's fits, kept while the machine and the party stay the same (each is a learnset read).
  static std::string line;static std::vector<int> key;
  std::vector<int> now{int(game),item};
  for(const auto& mon:b->s->party){now.push_back(mon.species);now.push_back(mon.egg);for(int move:mon.moves)now.push_back(move);}
  if(now!=key){
    line.clear();
    bool known=true;
    for(const auto& mon:b->s->party){
      const char* fit;
      if(mon.egg)fit="NOT ABLE";
      else if(std::find(mon.moves.begin(),mon.moves.end(),m.move)!=mon.moves.end())fit="LEARNED";
      else{
        const int fits=ds_machine_fits(*b->art,game,mon.species,m);
        if(fits<0){known=false;break;}
        fit=fits?"ABLE":"NOT ABLE";
      }
      const std::string who=mon.egg?pd_tr("EGG"):!mon.nickname.empty()?mon.nickname:ds_species(mon.species,game);
      line+=(line.empty()?"":"   ")+who+" "+pd_tr(fit);
    }
    if(!known)line.clear();
    key=now;
  }
  if(line.empty())return false;
  std::snprintf(out,size_t(len),"%s",line.c_str());
  return true;
}
}
DsBagPockets ds_bag_view(pd_canvas* c,const DsCompanion& s,int pocket,int selected,bool details,int sort,int tabKey,
                         const DsDexArt* art,const pd_host_info* host){
  BagContext context{&s,art};
  pd_bag_source source{};source.ctx=&context;source.tabs=ds_bag_tabs(s.game);source.count=int(s.bag.size());
  source.pocketName=[](void* data,int tab){
    const auto game=static_cast<BagContext*>(data)->s->game;
    static const char* names[]={"ALL","ITEMS","KEY ITEMS","TMs/HMs","MAIL","MEDICINE","BERRIES","BALLS","BATTLE"};
    if(tab<0||tab>=ds_bag_tabs(game))return "";
    return names[ds_five_pockets(game)&&tab>=4?tab+1:tab];
  };
  source.item=[](void* data,int row,int* pocket,pd_item* out,bool* quantity){
    const auto& bag=static_cast<BagContext*>(data)->s->bag;
    if(row<0||size_t(row)>=bag.size())return false;
    const auto& item=bag[row];
    *pocket=item.pocket+1;out->id=item.id;out->quantity=item.count;*quantity=item.pocket!=1;
    return true;
  };
  source.name=[](void* data,int id){return ds_item(id,static_cast<BagContext*>(data)->s->game);};
  source.machineMove=machine_move;source.machineFacts=machine_facts;source.machineParty=machine_party;
  pd_snapshot snapshot{};snapshot.bagOk=s.valid;
  pd_ui ui{};ui.bagSource=&source;ui.bagPocket=pocket;ui.bagSelected=selected;
  ui.bagDetails=details;ui.bagSort=sort;ui.bagTabs=tabKey>=0;ui.bagTabKey=tabKey;ui.shoulderTabs=true;ui.pressedId=-1;ui.focusId=-1;pd_game game{};
  if(ds_unova(s.game))ui.bagPalette=pd_dark_look?&unovaNight:&unova;
  else if(s.game==DsGame::Johto)ui.bagPalette=pd_dark_look?&johtoNight:&johto;
  else ui.bagPalette=pd_dark_look?&platinumNight:&platinum;
  ui.keepBackdrop=true;ui.bagHost=host;
  ds_companion_backdrop(c,s.game,PD_TAB_BAG,pocket);
  pd_ui_bag_view(&ui,c,&game,&snapshot);
  return {ui.bagPocket,ui.bagPocketMask,details?ui.bagItemShown:0};
}
