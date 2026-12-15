// GPL-3.0, see ../../NOTICE. SECOND SCREEN's state for DS games (second_screen_ds.h).
#include "second_screen_ds.h"
#include "browser.h"
#include "guide_view.h"
#include <algorithm>
#include <cstdio>
#include <string>
extern "C" {
#include "../battle_cards.h"
#include "pd_snapshot.h"
#include "pd_tables.h"
#include "pd_ui.h"
#include "../second_screen_json.h"
uint32_t ui_type_color(int type);  // pd_ui_internal.h: a kind's colour, as the companion draws it
}

namespace {
constexpr int bagItemsMax=400;   // the whole bag's rows the page gets
constexpr int guideRowsMax=48;   // a GUIDE section's rows

int kind(int species,int slot,DsGame game){
  const int t=ds_species_type(species,slot,game);
  return t<0?PD_TYPE_NONE:t;
}

void party(ss_out* o,const DsCompanion& s){
  ss_put(o,",\"party\":[");
  const int count=std::min<int>(int(s.party.size()),PD_PARTY_SIZE);
  for(int i=0;i<count;i++){
    const DsMon& m=s.party[i];
    const char* species=m.egg?"EGG":ds_species(m.species,s.game);
    if(!species)species="";
    ss_put(o,"%s{",i?",":"");
    ss_put_str(o,"name",m.egg?"EGG":!m.nickname.empty()?m.nickname.c_str():species,true);
    ss_put_str(o,"species",species,false);
    ss_put(o,",\"level\":%d,\"hp\":%d,\"maxHp\":%d,\"egg\":%s,\"shiny\":false",m.egg?0:m.level,m.egg?0:m.hp,
           m.egg?0:m.maxHp,m.egg?"true":"false");
    if(!m.egg){
      ss_put_str(o,"status",m.hp<=0 && m.maxHp>0?"FNT":pd_status_label(m.status),false);
      ss_put_kinds(o,nullptr,kind(m.species,0,s.game),kind(m.species,1,s.game));
      if(m.heldItem>0)if(const char* item=ds_item(m.heldItem,s.game);item && *item)ss_put_str(o,"item",item,false);
      ss_put(o,",\"moves\":[");
      bool any=false;
      for(int k=0;k<4;k++){
        if(m.moves[k]<=0)continue;
        ss_put(o,"%s{",any?",":"");
        ss_put_str(o,"n",ds_move(m.moves[k],s.game),true);
        ss_put(o,",\"pp\":%d",m.pp[k]);
        const int t=ds_move_type(m.moves[k],s.game);
        if(t>=0 && t!=PD_TYPE_NONE)ss_put_color(o,"c",ui_type_color(t),false);
        ss_put(o,"}");
        any=true;
      }
      ss_put(o,"]");
    }
    ss_put(o,"}");
  }
  ss_put(o,"]");
}

// The bag pocket by pocket, in the game's order, under the companion's BAG tab names.
void bag(ss_out* o,const DsCompanion& s){
  static const char* const names[]={"ALL","ITEMS","KEY ITEMS","TMs/HMs","MAIL","MEDICINE","BERRIES","BALLS","BATTLE"};
  ss_put(o,",\"bag\":[");
  bool firstPocket=true;int rows=0;
  const int tabs=ds_bag_tabs(s.game);
  for(int tab=1;tab<tabs;tab++){
    const int pocket=tab-1;
    bool any=false;
    for(const DsItem& it:s.bag){
      if(it.pocket!=pocket || it.id<=0 || rows>=bagItemsMax)continue;
      if(!any){
        ss_put(o,"%s{",firstPocket?"":",");
        ss_put_str(o,"pocket",names[ds_five_pockets(s.game) && tab>=4?tab+1:tab],true);
        ss_put(o,",\"items\":[");
        firstPocket=false;
      }
      const char* name=ds_item(it.id,s.game);
      char fallback[16];
      if(!name || !*name){std::snprintf(fallback,sizeof fallback,"ITEM %d",it.id);name=fallback;}
      ss_put(o,"%s{",any?",":"");
      ss_put_str(o,"n",name,true);
      if(pocket!=1)ss_put(o,",\"q\":%d",it.count);  // key items: no count, as BAG shows them
      ss_put(o,"}");
      any=true;rows++;
    }
    if(any)ss_put(o,"]}");
  }
  ss_put(o,"]");
}

// A GUIDE page's rows as the companion's GUIDE lists them: headings, rows with a detail, a hint and an answer kept
// behind a tap. ONE: only up to the second heading (NEXT BOSS: the next one, not all that are left).
void section(ss_out* o,const char* title,const std::vector<GuideRow>& rows,bool one,bool& first){
  if(rows.empty())return;
  ss_put(o,"%s{",first?"":",");
  first=false;
  ss_put_str(o,"title",title,true);
  ss_put(o,",\"rows\":[");
  int headings=0,n=0;
  for(const GuideRow& r:rows){
    if(r.heading && ++headings>1 && one)break;
    if(n>=guideRowsMax)break;
    ss_put(o,"%s{",n?",":"");
    ss_put_str(o,"t",r.title.c_str(),true);
    if(!r.detail.empty())ss_put_str(o,"d",r.detail.c_str(),false);
    if(!r.hint.empty())ss_put_str(o,"h",r.hint.c_str(),false);
    if(!r.answer.empty())ss_put_str(o,"a",r.answer.c_str(),false);
    if(r.done)ss_put(o,",\"done\":true");
    if(r.heading)ss_put(o,",\"head\":true");
    ss_put(o,"}");
    n++;
  }
  ss_put(o,"]}");
}

void guide(ss_out* o,const DsCompanion& s,bool soulSilver){
  ss_put(o,",\"guide\":{");
  const char* place=ds_place(s.map,s.game);
  ss_put_str(o,"place",place?place:"",true);
  ss_put(o,",\"money\":%d",s.money);
  int badges=0;
  for(unsigned b=unsigned(s.badges);b;b>>=1)badges+=int(b&1);
  ss_put(o,",\"badges\":%d",badges);
  if(s.game==DsGame::Johto)ss_put(o,",\"badgeSlots\":16");  // Johto's eight and Kanto's
  if(s.dexValid)ss_put(o,",\"dex\":{\"caught\":%d,\"seen\":%d}",s.caughtCount,s.seenCount);
  ss_put(o,",\"sections\":[");
  bool first=true;
  section(o,"NEXT BOSS",ds_guide_rows(s,GuidePage::NextBoss,soulSilver),true,first);
  section(o,"HERE",ds_guide_rows(s,GuidePage::Here,soulSilver),false,first);
  ss_put(o,"]}");
}

// The battle card: the left foe and your left battler's moves (battle_cards_fill_source's facts), as the Game Boy
// Advance companion's.
void battle(ss_out* o,const DsCompanion& s,const DsSecondScreenIn& in){
  const battle_card_info* card=in.card;
  if(!in.inBattle || !in.battle || !card || !card->foe[0]){
    ss_put(o,",\"battle\":%s",in.inBattle?"{\"double\":true}":"null");
    return;
  }
  const pd_battle_mon& foe=in.battle->battlers[PD_POS_OPPONENT_LEFT];
  const pd_battle_mon& mine=in.battle->battlers[PD_POS_PLAYER_LEFT];
  ss_put(o,",\"battle\":{");
  ss_put_str(o,"foe",card->foe,true);
  ss_put(o,",\"level\":%d,\"hp\":%d,\"maxHp\":%d,\"wild\":%s",card->level,card->hp,card->maxHp,
         in.battle->isTrainer?"false":"true");
  int t1=kind(foe.species,0,s.game),t2=kind(foe.species,1,s.game);
  if(t1==PD_TYPE_NONE && foe.type1!=PD_TYPE_NONE){t1=foe.type1;t2=foe.type2;}  // the battle's own where the table has none
  ss_put_kinds(o,nullptr,t1,t2);
  if(card->hint[0])ss_put_str(o,"hint",card->hint,false);
  ss_put(o,",\"moves\":[");
  for(int i=0,k=0;i<PD_NUM_MOVES && k<card->moves;i++){
    if(!mine.moves[i])continue;
    ss_put(o,"%s{",k?",":"");
    ss_put_str(o,"n",card->move[k],true);
    ss_put(o,",\"pct\":%d",card->pct[k]);
    const int t=ds_move_type(mine.moves[i],s.game);
    if(t>=0 && t!=PD_TYPE_NONE)ss_put_color(o,"c",ui_type_color(t),false);
    ss_put(o,"}");
    k++;
  }
  ss_put(o,"]}");
}

void body(ss_out* o,void* ctx){
  const auto& in=*static_cast<const DsSecondScreenIn*>(ctx);
  if(!in.save || !in.save->valid){
    if(in.note && *in.note)ss_put_str(o,"note",in.note,false);
    return;
  }
  party(o,*in.save);
  bag(o,*in.save);
  guide(o,*in.save,in.soulSilver);
  battle(o,*in.save,in);
}
}

size_t ds_second_screen_json(char* out,size_t size,const DsSecondScreenIn& in,int seq){
  const bool ok=in.save && in.save->valid;
  return second_screen_json_frame(out,size,in.title?in.title:"",seq,ok,body,const_cast<DsSecondScreenIn*>(&in));
}
