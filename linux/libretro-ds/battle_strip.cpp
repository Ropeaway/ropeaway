// SPDX-License-Identifier: GPL-3.0-or-later
#include "battle_strip.h"
#include "data_gen.h"
#include "companion.h"
extern "C" {
#include "pd_snapshot.h"
}
#include <algorithm>

bool DsBattleView::enabled(int slot) const {
  if(slot<0 || slot>=4)return false;
  if(panel==DsBattlePanel::Actions)return slot!=3 || !trainer;
  return panel==DsBattlePanel::Moves && moves[slot]>0 && pp[slot]>0;
}

namespace {
using namespace pd_ds_data;
bool in_ram(uint32_t addr,unsigned last=0){
  return !(addr&3) && addr>=0x02000000 && addr<=0x023ffffc-last;
}

uint32_t gen4_battle_system(const PkNdsFieldGame* game,uint32_t (*read32)(uint32_t)) {
  const auto fs=read32(game->fieldSystemPtr);
  if(!in_ram(fs,game->offProcessManager))return {};
  const auto manager=read32(fs+game->offProcessManager);
  if(!in_ram(manager,battle_offChild))return {};
  const auto child=read32(manager+battle_offChild);
  const auto init=read32(game->battleTemplate);
  if(!init || !in_ram(child,battle_offAppData) || read32(child)!=init)return {};
  return read32(child+battle_offAppData);
}

DsBattleView read_gen4(const PkNdsFieldGame* game,uint32_t (*read32)(uint32_t),bool ownIds) {
  const auto system=gen4_battle_system(game,read32);
  if(!in_ram(system,game->offBattleContext))return {};
  const auto type=read32(system+battle_offBattleType);
  if(type&2)return {};
  const auto ctx=read32(system+game->offBattleContext);
  if(!in_ram(ctx,battle_offBattleMons+0x68) ||
     pk_nds_battle_command(game,read32)!=PK_NDS_BATTLE_SELECTING)return {};
  const auto step=read32(ctx)&0xff;
  if(step<1 || step>4)return {};
  // BattleMon fields from Android's Gen4Reader.decodeGen4BattleMon.
  const auto mon=ctx+battle_offBattleMons;
  DsBattleView view;
  view.species=read32(mon)&0xffff;
  if(view.species<1 || (!ownIds && view.species>=int(std::size(species))))return {};
  view.personality=read32(mon+0x68);
  view.trainer=type&1;
  view.panel=step<=2?DsBattlePanel::Actions:DsBattlePanel::Moves;
  const auto pp=read32(mon+0x2c);
  for(int slot=0;slot<4;++slot){
    const auto move=(read32(mon+0x0c+4*(slot/2))>>(16*(slot%2)))&0xffff;
    if(!ownIds && move>=std::size(moves))return {};
    view.moves[slot]=move;
    view.pp[slot]=(pp>>(8*slot))&0xff;
  }
  return view;
}

// A hack's own battle engine (Origin HeartGold): the waiting panel's handler says which panel, and the active slot's battle
// object holds what's on it (the objects as ds_read_battle_companion reads them, below). Its buttons sit where HeartGold's do.
DsBattleView read_managed(const PkNdsFieldGame* game,uint32_t (*read32)(uint32_t)) {
  if(pk_nds_battle_command(game,read32)!=PK_NDS_BATTLE_SELECTING)return {};
  const auto mgr=read32(game->battleManagerPtr);
  if(!in_ram(mgr,0x238))return {};
  const auto panels=read32(mgr+game->offBattlePanels);
  if(!in_ram(panels,game->offPanelFn))return {};
  const auto fn=read32(panels+game->offPanelFn);
  if(!fn || (fn!=game->commandsFn && fn!=game->movesFn))return {};
  const auto active=read32(mgr+0x58), setup=read32(mgr+0x10);
  if(!in_ram(active&~3u) || !in_ram(setup))return {};
  const auto word=[&](uint32_t addr){return (read32(addr&~3u)>>(8*(addr&2)))&0xffff;};
  const unsigned slots=(active&1)?0:word(active);
  if((slots>>8)!=0xff || (slots&0xff)>=6)return {};  // a single battle's one slot
  const auto mon=read32(mgr+0x60+(slots&0xff)*4);
  if(!in_ram(mon,0x28c))return {};
  DsBattleView view;
  view.species=word(mon);
  if(view.species<1)return {};
  const auto record=read32(mon+0x10);
  view.personality=in_ram(record)?read32(record):0;
  view.trainer=read32(setup)&1;
  view.panel=fn==game->commandsFn?DsBattlePanel::Actions:DsBattlePanel::Moves;
  for(int slot=0;slot<4;++slot){
    view.moves[slot]=word(mon+0x252+slot*0x12);
    view.pp[slot]=word(mon+0x254+slot*0x12)&0xff;
  }
  return view;
}

uint32_t gen5_battle_proc(const PkNdsFieldGame* game,uint32_t (*read32)(uint32_t)) {
  const auto gs=read32(game->fieldSystemPtr);
  if(!in_ram(gs,game->offProcSys))return {};
  const auto ps=read32(gs+game->offProcSys);
  if(!in_ram(ps,game->offCurrentProc))return {};
  const auto proc=read32(ps+game->offCurrentProc);
  if(!in_ram(proc,game->offProcWork) || read32(proc+game->offProcOverlay)!=unsigned(game->battleOverlay))return {};
  return proc;
}

DsBattleView read_gen5(const PkNdsFieldGame* game,uint32_t (*read32)(uint32_t),bool ownIds) {
  const auto proc=gen5_battle_proc(game,read32);
  if(!proc)return {};
  // Gen5Reader.Gen5Battle: the setup's competitor and rule, and the
  // main module's first active player battler.
  const auto setup=read32(proc+0x10), main=read32(proc+game->offProcWork);
  if(!in_ram(setup,4) || read32(setup+4)!=0 || !in_ram(main,0xcc))return {};
  const auto mon=read32(main+0xcc), client=read32(main+game->offClient);
  if(!in_ram(mon,0x130) || !in_ram(client,0x54))return {};
  const auto view=read32(client+0x54);
  const bool sequel=game->battleOverlay==167;
  const unsigned scdOffset=sequel?0x1c4:0x180, inputOffset=sequel?0xbc:0xb0;
  if(!in_ram(view,scdOffset))return {};
  const auto scd=read32(view+scdOffset);
  if(!in_ram(scd,inputOffset))return {};
  const auto input=read32(scd+inputOffset);
  if(!in_ram(input,0x58))return {};
  // The shared field reader already checked the command, wait flag, and slide.
  const auto panel=read32(input+0x58)&0xff;
  if(panel!=1 && panel!=2)return {};
  DsBattleView result;
  result.gen5=true;
  result.trainer=read32(setup)!=0;
  result.species=read32(mon+0x0c)&0xffff;
  if(result.species<1 || (!ownIds && result.species>=int(std::size(unovaSpecies))))return {};
  result.panel=panel==1?DsBattlePanel::Actions:DsBattlePanel::Moves;
  for(int slot=0;slot<4;++slot){
    const auto offset=0x104+slot*14;
    const auto id=(read32(mon+(offset&~3u))>>((offset&3)*8))&0xffff;
    if(!ownIds && id>=std::size(unovaMoves))return {};
    const auto pp=offset+2;
    result.moves[slot]=id;
    result.pp[slot]=(read32(mon+(pp&~3u))>>((pp&3)*8))&0xff;
  }
  return result;
}
}

DsBattleView ds_read_battle(const PkNdsFieldGame* game,uint32_t (*read32)(uint32_t),int scene,bool ownIds) {
  // The hack with an engine of its own has ids of its own too, past the retail names.
  if(!game || (game->battleManagerPtr && !ownIds) || !(scene&PK_NDS_FIELD_TOUCH_BATTLE_MENU))return {};
  const auto view=game->battleManagerPtr?read_managed(game,read32):game->gen==5?read_gen5(game,read32,ownIds):read_gen4(game,read32,ownIds);
  if(view.panel==DsBattlePanel::Moves &&
     std::none_of(view.pp.begin(),view.pp.end(),[](int n){return n>0;}))return {};
  return view;
}

namespace {
// A battler's seven stages from RAW (0..12, 6 = unchanged), stored in the companion's order (Attack, Defense, Speed,
// Sp. Atk, Sp. Def, accuracy, evasion) from FROM's: stages[k] = raw[from[k]]. Its stats count only once these read
// sanely: a stage past 12 is a misread, and the damage ranges stay off.
void battle_stages(pd_battle_mon& m,const uint8_t* raw,std::array<int,7> from){
  for(int k=0;k<7;++k){
    const int v=raw[from[k]];
    if(v>12){std::fill(std::begin(m.stages),std::end(m.stages),0);return;}
    m.stages[k]=v-6;
  }
  m.hasBattleStats=m.stats[0]>0 && m.stats[1]>0 && m.stats[3]>0 && m.stats[4]>0;
}
}

void ds_read_battle_companion(const PkNdsFieldGame* game,uint32_t (*read32)(uint32_t),
                              const uint8_t* ram,size_t ramSize,const DsCompanion& save,pd_snapshot& out) {
  out={};
  out.foeActive=out.foeNext=-1;
  if(!game || !ram || !save.valid)return;
  auto at=[&](uint32_t addr,size_t count)->const uint8_t* {
    if(addr<0x02000000)return nullptr;
    const size_t offset=addr-0x02000000;
    return offset<=ramSize && count<=ramSize-offset?ram+offset:nullptr;
  };
  auto u16=[](const uint8_t* b){return unsigned(b[0]) | (unsigned(b[1])<<8);};
  const bool gen5=game->gen==5;
  const bool managed=game->battleManagerPtr!=0;
  uint32_t foeParty=0,foePersonality=0;
  std::array<uint32_t,4> identities{},mons{};
  if(managed){
    // Gen4Reader.readManagedBattle (Gen4ManagedBattle): Origin HeartGold's own engine. The field's process manager runs
    // the battle's child (gOverlayTemplate_Battle's init); its manager holds the BattleSetup (+0x10, the battle type
    // first), the active slots (+0x58: the player's first, a second or 0xFF), the player's six battle objects (+0x60), the
    // foe's (+0x7C, +0x94 of them) and the two parties (+0xD0). A battle object: species (u16 +0), its party record
    // (+0x10), max HP / HP (+0x1C / +0x1E), item (+0x20), level (+0x24), Attack, Defense, Sp. Atk, Sp. Def, Speed
    // (+0x22C), the types (+0x236), the moves (+0x250, 0x12 apart: the move at +2, its PP at +4).
    const auto fs=read32(game->fieldSystemPtr);
    if(!in_ram(fs))return;
    const auto manager=read32(fs+game->offProcessManager);
    if(!in_ram(manager,4))return;
    const auto child=read32(manager+4),init=read32(game->battleTemplate);
    if(!init || !in_ram(child) || read32(child)!=init)return;
    const auto mgr=read32(game->battleManagerPtr);
    if(!in_ram(mgr,0xD8))return;
    const auto setup=read32(mgr+0x10);
    const uint32_t type=in_ram(setup)?read32(setup):0;
    const auto* active=at(read32(mgr+0x58),2);
    if(!active || active[1]!=0xFF || active[0]>=PD_PARTY_SIZE)return;  // single battles only, as Gen 4's
    out.isTrainer=(type&1)!=0;
    foeParty=read32(mgr+0xD0+4);
    const DsOrigin* origin=ds_origin();
    const int lastSpecies=origin?origin->lastSpecies:dsOriginLastSpecies;
    const uint32_t objects[2]={read32(mgr+0x60+active[0]*4),read32(mgr+0x7C)};
    for(unsigned i=0;i<2;++i){
      const auto* o=in_ram(objects[i])?at(objects[i],0x2A0):nullptr;
      if(!o)continue;
      auto& m=out.battlers[i];
      const int speciesId=int(u16(o));
      m.level=o[0x24];m.maxHp=int(u16(o+0x1C));
      if(speciesId<1 || speciesId>lastSpecies || m.level<1 || m.level>100 || m.maxHp<=0 || m.maxHp>999){m={};continue;}
      m.species=speciesId;m.hp=std::clamp(int(u16(o+0x1E)),0,m.maxHp);m.heldItem=int(u16(o+0x20));
      m.type1=o[0x236]<=17?o[0x236]:PD_TYPE_NONE;m.type2=o[0x237]<=17?o[0x237]:PD_TYPE_NONE;
      const int st[5]={int(u16(o+0x22C)),int(u16(o+0x22E)),int(u16(o+0x230)),int(u16(o+0x232)),int(u16(o+0x234))};
      m.stats[0]=st[0];m.stats[1]=st[1];m.stats[2]=st[4];m.stats[3]=st[2];m.stats[4]=st[3];
      // Its stages (+0x240, the stats' order then accuracy and evasion, 6 = unchanged), for the damage ranges.
      battle_stages(m,o+0x240,{0,1,4,2,3,5,6});
      for(int k=0;k<PD_NUM_MOVES;++k){m.moves[k]=int(u16(o+0x250+k*0x12+2));m.pp[k]=o[0x250+k*0x12+4];}
      DsMon record;
      const auto* raw=at(read32(objects[i]+0x10),monSize);
      if(raw && ds_decode_mon(raw,monSize,record,save.game)){m.status=record.status;identities[i]=record.personality;}
    }
    foePersonality=identities[PD_POS_OPPONENT_LEFT];
  }else if(gen5){
    // Gen5Reader.Gen5Battle: setup and the battle module's two client parties.
    const auto proc=gen5_battle_proc(game,read32);
    if(!proc)return;
    const auto setup=read32(proc+0x10),main=read32(proc+game->offProcWork);
    if(!in_ram(setup,0x28) || !in_ram(main,0xe8))return;
    // The rule: 0 single, 1 double, 2 triple, 3 rotation. Each client's members are ordered by where they stand: in a
    // double or a triple, member 0 is that side's left one, member 1 the next (a triple's centre); in a rotation the
    // game reorders them on every turn, so member 0 is always the one in front (checked in Black's real battles).
    // A triple shows its left and centre pairs as a double; a rotation shows the front ones as a single. The panes
    // follow the left foe, as a Game Boy Advance double's do.
    const auto rule=read32(setup+4);
    if(rule>3)return;
    out.isTrainer=read32(setup)!=0;
    out.isDouble=rule==1 || rule==2;
    foeParty=read32(setup+0x28);
    mons={read32(main+0xcc),read32(main+0xe8),out.isDouble?read32(main+0xd0):0u,out.isDouble?read32(main+0xec):0u};
  }else{
    // Gen4Reader.Gen4Battle: BattleSystem.parties and BattleContext.battleMons.
    const auto system=gen4_battle_system(game,read32);
    if(!in_ram(system,std::max<unsigned>(game->offBattleContext,0x6c)))return;
    const auto ctx=read32(system+game->offBattleContext);
    if(!in_ram(ctx,battle_offBattleMons+2*0xc0))return;
    const auto type=read32(system+battle_offBattleType);
    if(type&2)return;
    out.isTrainer=(type&1)!=0;
    foeParty=read32(system+0x6c);
    for(unsigned i=0;i<2;++i)mons[i]=ctx+battle_offBattleMons+i*0xc0;
  }
  // HeartFelt Gold keeps retail's BattleSystem and battle mons with its own species ids (to 1534) and Fairy at 9.
  const bool heartfelt=!gen5 && !managed && ds_heartfelt();
  // Boundless Black 2: Black 2's battle with species past 649 and Fairy as its 18th type.
  const DsOrigin* boundless=gen5 && ds_unova_sequel(save.game) && !ds_redux()?ds_boundless():nullptr;
  for(unsigned i=0;i<mons.size() && !managed;++i){
    const auto* b=at(mons[i],gen5?0x144:0xc0);
    if(!b)continue;
    auto& m=out.battlers[i];
    const int speciesId=u16(b+(gen5?0x0c:0));
    if(speciesId<1 || speciesId>(gen5?(boundless?boundless->lastSpecies:649):heartfelt?dsHeartfeltLastSpecies:493))continue;
    m.level=b[gen5?0x18:0x34];
    if(m.level<1 || m.level>100)continue;
    m.maxHp=gen5?u16(b+0x0e):int(read32(mons[i]+0x50));
    if(m.maxHp<=0 || m.maxHp>999)continue;
    // BTL_POKEPARAM's form as it is now, so one that changed in the battle too (PokeDaisy 1.7.2).
    m.species=boundless?boundless->formSpecies(speciesId,b[0x141]):speciesId;
    m.hp=std::clamp(gen5?int(u16(b+0x10)):int(read32(mons[i]+0x4c)),0,m.maxHp);
    const unsigned types=gen5?0xf8:0x24;
    auto battle_type=[&](int type) {
      if(boundless && type==17)return 9;   // the portable chart's own slot for Fairy
      if(gen5 && type>=9)++type; // The portable chart keeps the Gen 4 gap at 9.
      return type<=17 && (type!=9 || heartfelt)?type:PD_TYPE_NONE;
    };
    m.type1=battle_type(b[types]);
    m.type2=battle_type(b[types+1]);
    m.status=gen5?0:read32(mons[i]+0x6c);
    for(int k=0;k<PD_NUM_MOVES;++k){
      m.moves[k]=u16(b+(gen5?0x104+k*14:0x0c+k*2));
      m.pp[k]=b[gen5?0x106+k*14:0x2c+k];
    }
    // The stats and stages the damage ranges need (Gen4Reader / Gen5Reader's decode*BattleMon): Gen 4's BattleMon
    // keeps Attack, Defense, Speed, Sp. Atk, Sp. Def at +2 and its stat boosts at +0x18 (HP's first, never used);
    // Gen 5's BTL_POKEPARAM Attack, Defense, Sp. Atk, Sp. Def, Speed at +0xEE and their stages at +0xFC.
    if(gen5){
      const int st[5]={int(u16(b+0xEE)),int(u16(b+0xF0)),int(u16(b+0xF2)),int(u16(b+0xF4)),int(u16(b+0xF6))};
      m.stats[0]=st[0];m.stats[1]=st[1];m.stats[2]=st[4];m.stats[3]=st[2];m.stats[4]=st[3];
      battle_stages(m,b+0xFC,{0,1,4,2,3,5,6});
    }else{
      for(int k=0;k<5;++k)m.stats[k]=int(u16(b+2+k*2));
      battle_stages(m,b+0x19,{0,1,2,3,4,5,6});
    }
    identities[i]=gen5?b[0x19]:read32(mons[i]+0x68);
    if(i==PD_POS_OPPONENT_LEFT){
      if(gen5)out.foeActive=identities[i]%6;
      else foePersonality=identities[i];
    }
  }
  if(!out.battlers[PD_POS_PLAYER_LEFT].species || !out.battlers[PD_POS_OPPONENT_LEFT].species)return;
  out.valid=out.inBattle=true;
  auto copy=[](pd_mon& dst,const DsMon& src){
    dst.species=src.species;dst.level=src.level;dst.hp=src.hp;dst.maxHp=src.maxHp;
    dst.status=src.status;dst.personality=src.personality;dst.egg=src.egg;
    std::copy(src.moves.begin(),src.moves.end(),dst.moves);
    std::copy(src.pp.begin(),src.pp.end(),dst.pp);
  };
  for(const auto& mon:save.party){
    if(out.partyCount==PD_PARTY_SIZE)break;
    copy(out.party[out.partyCount++],mon);
  }
  // The active slot's save record can lag HP and PP during a turn.
  const auto& live=out.battlers[PD_POS_PLAYER_LEFT];
  for(int i=0;i<out.partyCount;++i){
    auto& mon=out.party[i];
    const auto id=identities[PD_POS_PLAYER_LEFT];
    const bool same=gen5?id==unsigned(i):id==mon.personality;
    if(!same || ds_base_species(live.species,save.game)!=ds_base_species(mon.species,save.game))continue;
    if(boundless)mon.species=live.species;  // the form it's in now
    mon.hp=live.hp;mon.maxHp=live.maxHp;mon.status=live.status;
    std::copy(std::begin(live.moves),std::end(live.moves),mon.moves);
    std::copy(std::begin(live.pp),std::end(live.pp),mon.pp);
    break;
  }
  if(!out.isTrainer || !in_ram(foeParty,8)){out.foeActive=-1;return;}
  const unsigned count=read32(foeParty+4), stride=gen5?unova_monSize:monSize;
  if(!count || count>PD_PARTY_SIZE){out.foeActive=-1;return;}
  for(unsigned i=0;i<count;++i){
    const auto* record=at(foeParty+8+i*stride,stride);
    DsMon foe;
    if(!record || !ds_decode_mon(record,stride,foe,save.game)){
      out.foeActive=-1;return;
    }
    copy(out.foes[i],foe);
    if(!gen5 && foe.personality==foePersonality && foe.species==out.battlers[PD_POS_OPPONENT_LEFT].species)
      out.foeActive=int(i);
  }
  out.foeCount=int(count);
  if(boundless && out.foeActive>=0 && out.foeActive<out.foeCount){
    auto& foe=out.foes[out.foeActive];
    const int now=out.battlers[PD_POS_OPPONENT_LEFT].species;
    if(ds_base_species(foe.species,save.game)==ds_base_species(now,save.game))foe.species=now;
  }
  if(out.foeActive>=out.foeCount)out.foeActive=-1;
}

const char* ds_battle_species(const DsBattleView& view){
  return view.gen5?unovaSpecies[view.species]:species[view.species];
}

void DsBattleStrip::select(const DsBattleView& view,int dx,int dy,bool accept,bool back) {
  if(view.panel!=panel && view.panel==DsBattlePanel::Moves){
    moveFocus=0;
    moveReadyFrames=0;
    while(moveFocus<3 && !view.enabled(moveFocus))++moveFocus;
  }
  panel=view.panel;
  if(panel==DsBattlePanel::Native || tapFrames)return;
  const bool moves=panel==DsBattlePanel::Moves;
  int& focus=moves?moveFocus:actionFocus;
  if(!view.enabled(focus))for(int i=0;i<4;++i)if(view.enabled(i)){focus=i;break;}
  const int next=std::clamp(focus%2+dx,0,1)+2*std::clamp(focus/2+dy,0,1);
  if(view.enabled(next))focus=next;
  // Gen 5 briefly reports a ready move panel between two native slides.
  // Wait for it to stay ready before injecting a tap, as Android does.
  if(moves&&view.gen5&&moveReadyFrames<4 && ++moveReadyFrames<4)return;
  // Native touch targets from Android's NdsBattleTaps.Layout.
  static constexpr DsBattleTap actions[]={{true,128,90},{true,40,170},{true,215,170},{true,128,170}};
  static constexpr DsBattleTap cards[]={{true,64,42},{true,192,42},{true,64,113},{true,192,113}};
  static constexpr DsBattleTap unovaActions[]={{true,128,80},{true,30,172},{true,222,172},{true,128,178}};
  static constexpr DsBattleTap unovaCards[]={{true,63,56},{true,191,56},{true,63,104},{true,191,104}};
  if(moves && back){
    tap=view.gen5?DsBattleTap{true,230,175}:DsBattleTap{true,128,175};
    moveCommitFrames=18;
    cancelingMove=true;
  }
  else if(accept && view.enabled(focus)){
    tap=moves?(view.gen5?unovaCards:cards)[focus]:(view.gen5?unovaActions:actions)[focus];
    // A single battle briefly retains the old move panel while resolving
    // the target. Let an actual native prompt through if it persists.
    if(moves){moveCommitFrames=18;cancelingMove=false;}
  }
  else return;
  tapFrames=5;
}
DsBattleTap DsBattleStrip::tick(){
  if(moveCommitFrames>0)--moveCommitFrames;
  return tapFrames && tapFrames-->2?tap:DsBattleTap{};
}
