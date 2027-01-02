// GPL-3.0. Real core and captured-RAM tests, never fake application screens.
#include "ds_core.h"
#include <algorithm>
#if __has_include("core/nds.h")
#include "core/nds.h"
#define PD_TEST_DSPERATE 1
#endif
#include "companion.h"
#include "../ds_ports.h"
#include "data_gen.h"
#include "battle_view.h"
#include "pk_nds_field.h"
#include <filesystem>
#include "map_art.h"
#include "guide_view.h"
#include "map_view.h"
#include "dex_view.h"
#include "second_screen_ds.h"
#include <cassert>
#include <fstream>
#include <cstdio>
#include <cstring>
extern "C" {
#include "pd_machines.h"
#include "pd_tables.h"
#include "../hud.h"
#include "../quick_menu.h"
#include "../battle_cards.h"
#include "pd_ui.h"
#include "pd_battle.h"
}
#include "../libretro-ds/battle_strip.h"  // the battle's buttons, and the BATTLE tab's reader
static std::vector<uint8_t> battleRam;
static uint32_t battle_read32(uint32_t addr){
  if(addr<0x02000000 || addr>0x023ffffc)return 0;
  uint32_t value;std::memcpy(&value,battleRam.data()+addr-0x02000000,4);return value;
}
pd_snapshot ds_party_snapshot(const DsCompanion&); // frontend.cpp: the party as the wings' panel reads it
// SECOND SCREEN's JSON: braces and brackets balanced outside strings, every string closed, nothing after the object.
static bool json_balanced(const char* s){
  int depth=0;bool in=false;
  for(const char* p=s;*p;p++){
    if(in){if(*p=='\\')p++;else if(*p=='"')in=false;continue;}
    if(*p=='"')in=true;else if(*p=='{'||*p=='[')depth++;else if(*p=='}'||*p==']'){if(--depth<0)return false;if(!depth && p[1])return false;}
    else if(static_cast<unsigned char>(*p)<0x20)return false;
  }
  return depth==0 && !in;
}
// The battle cards' names for a Platinum read (frontend.cpp's source).
static const pd_battle_source platinumNames={
  nullptr,
  [](void*,int id){return ds_species(id,DsGame::Platinum);},
  [](void*,int id){return ds_move(id,DsGame::Platinum);},
  [](void*,int id){return ds_move_type(id,DsGame::Platinum);},
  [](void*,int id){return ds_move_power(id,DsGame::Platinum);},
  [](void*,int id,int* a,int* b){
    *a=ds_species_type(id,0,DsGame::Platinum);if(*a<0)*a=PD_TYPE_NONE;
    *b=ds_species_type(id,1,DsGame::Platinum);if(*b<0)*b=PD_TYPE_NONE;
  },
  nullptr,
};
// BAG USE of a healing item (companion.cpp's ds_heal_*) on captured Platinum and HeartGold RAM: the lead hurt and
// poisoned and the second's first move low on PP, the way the game keeps a record (the blocks' checksum and both
// encryptions), then a POTION, an ANTIDOTE, an ETHER and APPLY TO ALL's slots; each read back through the companion's
// own decoder and the bag's count.
static std::vector<uint8_t>* healRam;
static void heal_write8(uint32_t a,uint8_t v){(*healRam)[a-0x02000000]=v;}
static uint16_t h16(const uint8_t* p){return uint16_t(p[0]|p[1]<<8);}
static uint32_t h32(const uint8_t* p){return h16(p)|uint32_t(h16(p+2))<<16;}
static void hcrypt(uint8_t* p,size_t n,uint32_t seed){
  for(size_t i=0;i<n;i+=2){seed=seed*0x41C64E6Du+0x6073u;const uint16_t v=h16(p+i)^uint16_t(seed>>16);p[i]=uint8_t(v);p[i+1]=uint8_t(v>>8);}
}
// Party slot [slot]'s HP, status and (move [move]'s) PP set in place, the record kept encrypted where it was.
static void heal_hurt(std::vector<uint8_t>& ram,uint32_t party,int slot,int hp,uint32_t status,int move=-1,int pp=0){
  uint8_t* r=ram.data()+party+8+slot*236-0x02000000;
  const uint32_t pid=h32(r);const uint16_t flags=h16(r+4);
  // HeartGold keeps a slot plaintext with the flags clear: encrypted only where decrypting makes sense of it.
  uint8_t fields[100];std::memcpy(fields,r+136,100);
  bool fieldsCrypt=!(flags&1);
  if(fieldsCrypt){hcrypt(fields,100,pid);if(fields[4]<1||fields[4]>100){std::memcpy(fields,r+136,100);fieldsCrypt=false;}}
  if(hp>=0){fields[6]=uint8_t(hp);fields[7]=uint8_t(hp>>8);}
  for(int i=0;i<4;i++)fields[i]=uint8_t(status>>(8*i));
  if(fieldsCrypt)hcrypt(fields,100,pid);
  std::memcpy(r+136,fields,100);
  if(move<0)return;
  uint8_t blocks[128];std::memcpy(blocks,r+8,128);
  bool blocksCrypt=!(flags&2);
  auto sumOf=[&]{uint16_t t=0;for(int i=0;i<128;i+=2)t=uint16_t(t+h16(blocks+i));return t;};
  if(blocksCrypt){hcrypt(blocks,128,h16(r+6));if(sumOf()!=h16(r+6)){std::memcpy(blocks,r+8,128);blocksCrypt=false;}}
  const char* order=pd_ds_data::orders[((pid>>13)&31)%24];
  blocks[32*(std::strchr(order,'B')-order)+8+move]=uint8_t(pp);
  const uint16_t sum=sumOf();
  r[6]=uint8_t(sum);r[7]=uint8_t(sum>>8);
  if(blocksCrypt)hcrypt(blocks,128,sum);
  std::memcpy(r+8,blocks,128);
}
// [item] x[count] into the medicine pocket's first free slot (or added to its own).
static void heal_stock(std::vector<uint8_t>& ram,uint32_t bag,const int* pockets,int item,int count){
  int start=pockets[0]+pockets[1]+pockets[2]+pockets[3];
  for(int i=start;i<start+pockets[4];i++){
    uint8_t* p=ram.data()+bag+i*4-0x02000000;
    if(h16(p)==item || !h16(p)){p[0]=uint8_t(item);p[1]=uint8_t(item>>8);const int n=h16(p+2)+count;p[2]=uint8_t(n);p[3]=uint8_t(n>>8);return;}
  }
  assert(false);
}
static int heal_bag(const DsCompanion& s,int item){return ds_bag_quantity(s,item);}
static void test_heal(std::vector<uint8_t> ram,DsGame game,const char* name){
  healRam=&ram;
  const bool johto=game==DsGame::Johto;
  const uint32_t save=h32(ram.data()+(johto?pd_ds_data::johto_saveDataPtr:pd_ds_data::saveDataPtr)-0x02000000);
  const uint32_t body=save+(johto?pd_ds_data::johto_bodyOff:pd_ds_data::bodyOff);
  const uint32_t party=body+(johto?pd_ds_data::johto_partyOff:pd_ds_data::partyOff),bag=body+(johto?pd_ds_data::johto_bagOff:pd_ds_data::bagOff);
  const int* pockets=johto?pd_ds_data::johtoPockets:pd_ds_data::pockets;
  DsCompanion s=ds_read_companion(ram.data(),ram.size(),game);
  assert(s.valid && !s.party.empty());
  const int n=int(s.party.size());
  // Every move 35 PP (a PP Up adds a fifth): the cart's table stands in.
  std::vector<uint8_t> movePp(600,35);
  heal_stock(ram,bag,pockets,17,3);heal_stock(ram,bag,pockets,18,1);heal_stock(ram,bag,pockets,38,1);
  // All well: nothing helps.
  for(int i=0;i<n;i++)heal_hurt(ram,party,i,s.party[i].maxHp,0);
  for(int item:{17,18}){auto t=ds_heal_targets(ram.data(),ram.size(),game,item,movePp);assert(t.ok && t.count==n && t.need==0);}
  heal_hurt(ram,party,0,1,0x08);
  if(n>1)heal_hurt(ram,party,1,s.party[1].maxHp/2,0,0,2);
  s=ds_read_companion(ram.data(),ram.size(),game);
  assert(s.valid && s.party[0].hp==1 && (s.party[0].status&0x08)); // the record the companion reads, as hurt
  auto t=ds_heal_targets(ram.data(),ram.size(),game,17,movePp);
  assert(t.ok && t.need==(n>1?2:1) && t.verdict[0]==DsHealVerdict::Ok);
  const int potions=heal_bag(s,17);
  assert(ds_heal_use(ram.data(),ram.size(),game,17,0,t.pid[0],0,movePp,heal_write8)==DsHealResult::Used);
  s=ds_read_companion(ram.data(),ram.size(),game);
  assert(s.valid && s.party[0].hp==std::min(21,s.party[0].maxHp) && heal_bag(s,17)==potions-1);
  assert(ds_heal_use(ram.data(),ram.size(),game,17,0,t.pid[0]^1,0,movePp,heal_write8)==DsHealResult::PartyChanged);
  // ANTIDOTE: the poison off, then nothing for it.
  t=ds_heal_targets(ram.data(),ram.size(),game,18,movePp);
  assert(t.need==1 && t.verdict[0]==DsHealVerdict::Ok);
  assert(ds_heal_use(ram.data(),ram.size(),game,18,0,t.pid[0],0,movePp,heal_write8)==DsHealResult::Used);
  s=ds_read_companion(ram.data(),ram.size(),game);
  assert(s.valid && !(s.party[0].status&0xFF) && heal_bag(s,18)==0);
  assert(ds_heal_use(ram.data(),ram.size(),game,18,0,t.pid[0],0,movePp,heal_write8)==DsHealResult::NoEffect);
  if(n>1){
    // ETHER on the second's first move: 2 -> 12 (its block written, checksum and all).
    t=ds_heal_targets(ram.data(),ram.size(),game,38,movePp);
    assert(t.verdict[1]==DsHealVerdict::Ok && t.moves[1][0]);
    assert(ds_heal_use(ram.data(),ram.size(),game,38,1,t.pid[1],0,movePp,heal_write8)==DsHealResult::Used);
    s=ds_read_companion(ram.data(),ram.size(),game);
    assert(s.valid && s.party[1].pp[0]==12 && heal_bag(s,38)==0);
    // POTION on the second too: what APPLY TO ALL does for each it helps.
    t=ds_heal_targets(ram.data(),ram.size(),game,17,movePp);
    for(int i=0;i<t.count;i++)if(t.verdict[i]==DsHealVerdict::Ok)
      assert(ds_heal_use(ram.data(),ram.size(),game,17,i,t.pid[i],0,movePp,heal_write8)==DsHealResult::Used);
    s=ds_read_companion(ram.data(),ram.size(),game);
    assert(s.valid && heal_bag(s,17)==potions-1-t.need);
  }
  // HEAL: everyone back to full, the PP with their PP Ups' share, and the records still read right.
  heal_hurt(ram,party,0,0,0x10,0,0);
  if(n>1)heal_hurt(ram,party,1,1,0x40,1,1);
  const auto hurt=ram;
  assert(ds_heal_party(ram.data(),ram.size(),game,{},heal_write8)==DsPartyHeal::NotAvailable && ram==hurt);
  assert(ds_heal_party(ram.data(),ram.size(),game,movePp,heal_write8)==DsPartyHeal::Done);
  s=ds_read_companion(ram.data(),ram.size(),game);
  assert(s.valid && int(s.party.size())==n);
  for(const auto& m:s.party)if(!m.egg){
    assert(m.hp==m.maxHp && !m.status);
    for(int i=0;i<4;i++)assert(!m.moves[i] || (m.pp[i]>=35 && m.pp[i]<=56 && m.pp[i]%7==0));
  }
  const auto well=ram;
  assert(ds_heal_party(ram.data(),ram.size(),game,movePp,heal_write8)==DsPartyHeal::Done && ram==well);
  std::printf("PASS HEAL on %s: the whole party's HP, PP and status\n",name);
  std::printf("PASS BAG USE on %s: POTION, ANTIDOTE, ETHER written and read back, the bag's counts down\n",name);
}
static char secondJson[64*1024];
static std::vector<uint8_t> read_file_bytes(const std::string& path){
  std::ifstream f(path,std::ios::binary);return {std::istreambuf_iterator<char>(f),{}};
}
int main(int argc,char** argv){
  {
    // The BAG's TM / HM pocket: each item's machine per game family, and its move's retail facts.
    auto machine=[](DsGame game,int item){return ds_item_machine(nullptr,game,item);};
    auto tm24=machine(DsGame::Platinum,351);assert(!tm24.hm && tm24.number==24 && tm24.move==85);
    assert(machine(DsGame::Johto,351).move==85 && machine(DsGame::Black,351).move==85);
    auto hm01=machine(DsGame::Platinum,420);assert(hm01.hm && hm01.number==1 && hm01.move==15);
    assert(machine(DsGame::Black,420).move==15 && machine(DsGame::Black,425).move==291 && machine(DsGame::Black,426).move==0);
    assert(machine(DsGame::Platinum,427).move==431 && machine(DsGame::Johto,424).move==250);  // HM08 / HM05 per game
    auto tm93=machine(DsGame::Black,618);assert(!tm93.hm && tm93.number==93 && tm93.move==528);
    assert(machine(DsGame::Platinum,618).move==0 && machine(DsGame::Platinum,327).move==0);
    assert(ds_retail_moves(DsGame::Platinum) && ds_retail_moves(DsGame::Black));
    int acc=-1,pp=-1,kind=-1;
    assert(pd_ds_move_facts(false,85,&acc,&pp,&kind) && acc==100 && pp==15 && kind==PD_MOVE_SPECIAL);
    // The damage ranges' kinds: retail's own table (Tackle physical, Ember special, Growl status).
    assert(ds_move_kind(33,DsGame::Platinum)==PD_MOVE_PHYSICAL && ds_move_kind(52,DsGame::Platinum)==PD_MOVE_SPECIAL);
    assert(ds_move_kind(45,DsGame::Black)==PD_MOVE_STATUS && ds_move_kind(0,DsGame::Black)==-1);
    assert(pd_ds_move_facts(true,85,&acc,&pp,&kind) && acc==100 && pp==15 && kind==PD_MOVE_SPECIAL);
    assert(pd_ds_move_facts(false,89,&acc,&pp,&kind) && kind==PD_MOVE_PHYSICAL);
    assert(pd_ds_move_facts(true,14,&acc,&pp,&kind) && kind==PD_MOVE_STATUS && pp==30);
    assert(pd_ds_move_facts(false,129,&acc,&pp,&kind) && acc==0);   // never misses
    assert(pd_ds_move_facts(true,129,&acc,&pp,&kind) && acc==0);
    assert(pd_ds_move_facts(false,92,&acc,&pp,&kind) && acc==85);   // Gen 4's 85, Gen 5's 90
    assert(pd_ds_move_facts(true,92,&acc,&pp,&kind) && acc==90);
    pd_move_facts f{12,95,PD_MOVE_SPECIAL,100,15};char line[96];
    pd_machine_facts_line(&f,"ELECTRIC",line,sizeof line);
    assert(std::strcmp(line,"ELECTRIC  SPECIAL  PWR 95  ACC 100  PP 15")==0);
    f={0,0,PD_MOVE_STATUS,0,20};pd_machine_facts_line(&f,nullptr,line,sizeof line);
    assert(std::strcmp(line,"STATUS  PWR -  ACC -  PP 20")==0);
  }
  {
    // Which carts the companion reads, and what it calls the rest (headers only).
    std::vector<uint8_t> rom(0x221064,0);
    auto code=[&](const char* c,int rev){std::memcpy(rom.data()+0x0C,c,4);rom[0x1E]=uint8_t(rev);};
    code("CPUE",1);assert(ds_platinum_cart(rom.data(),rom.size()));assert(!ds_renegade_platinum(rom.data(),rom.size()));
    assert(ds_cart_label(rom.data(),rom.size())=="Platinum (USA) rev 1 (CPUE)");
    const uint8_t sig[4]={0x81,0x9F,0x1E,0x02};std::memcpy(rom.data()+0x221060,sig,4);
    assert(ds_renegade_platinum(rom.data(),rom.size()));assert(ds_cart_label(rom.data(),rom.size())=="Renegade Platinum");
    code("CPUE",0);assert(ds_platinum_cart(rom.data(),rom.size()));
    code("CPUE",2);assert(!ds_platinum_cart(rom.data(),rom.size()));code("CPUE",0);
    assert(ds_cart_label(rom.data(),rom.size())=="Platinum (USA) rev 0 (CPUE)");
    code("IRDO",0);assert(ds_cart_label(rom.data(),rom.size())=="White 2 (USA / Europe) rev 0 (IRDO)");
    {
      // Sacred Gold / Storm Silver: retail's header with the ARM9 packed to 0xBA148 and the name table at 0xE6A00.
      std::vector<uint8_t> h(0x200,0);std::memcpy(h.data()+0x0C,"IPGE",4);
      const uint32_t arm9=0xBA148,fnt=0xE6A00;std::memcpy(h.data()+0x2C,&arm9,4);std::memcpy(h.data()+0x40,&fnt,4);
      assert(ds_sacred_cart(h.data(),h.size()));
      h[0x1E]=10;assert(!ds_sacred_cart(h.data(),h.size()));h[0x1E]=0;
      const uint32_t retail=0xBA318;std::memcpy(h.data()+0x2C,&retail,4);assert(!ds_sacred_cart(h.data(),h.size()));
      // Its tables win over retail's on Johto's reader only (HeartGold's own names, types and moves elsewhere).
      DsOrigin t;t.lastSpecies=493;t.species.assign(494,"");t.species[1]="SPROUTLE";
      t.speciesTypes.assign(494,{255,255});t.speciesTypes[1]={10,10};t.moveMeta.assign(5,{255,0});t.moveMeta[1]={13,75};
      t.moves.assign(5,"");t.items.assign(5,"");
      const std::string retailName=ds_species(1,DsGame::Johto);
      ds_set_sacred(&t);
      assert(std::strcmp(ds_species(1,DsGame::Johto),"SPROUTLE")==0 && ds_species_type(1,0,DsGame::Johto)==10);
      assert(ds_move_type(1,DsGame::Johto)==13 && ds_move_power(1,DsGame::Johto)==75);
      assert(std::strcmp(ds_species(1,DsGame::Platinum),"SPROUTLE")!=0);
      ds_set_sacred(nullptr);
      assert(ds_species(1,DsGame::Johto)==retailName);
      std::puts("PASS Sacred Gold / Storm Silver: told apart by the cart's layout; their own tables on Johto's reader");
      // Its GUIDE from the cart (sacred_guide): map header 1's set 0 in HeartGold's format; by day its first land slot.
      t.mapWild={0xFF,0};
      std::vector<uint8_t> set(196,0);set[0]=10;
      for(int i=0;i<12;++i)set[8+i]=5;
      set[44]=16;set[46]=19;
      t.wildSets={set};
      ds_set_sacred(&t);
      const auto here=ds_guide_here(DsGame::Johto,1,12,6);
      assert(here.count==2 && here.entries[0].species==16 && here.entries[0].chance==20 && here.entries[0].low==5);
      assert(ds_guide_here(DsGame::Johto,0,12,6).count==0 && ds_guide_page_count(DsGame::Johto)==1);
      assert(!ds_guide_spots(DsGame::Johto,19).empty());
      ds_set_sacred(nullptr);
      std::puts("PASS Sacred Gold / Storm Silver: GUIDE's HERE from the cart's own wild sets");
      // A real Sacred Gold / Storm Silver cart, when one is given (PD_SACRED_ROM; nothing of it is in the repo).
      if(const char* path=std::getenv("PD_SACRED_ROM")){
        const auto rom=read_file_bytes(path);
        assert(ds_sacred_cart(rom.data(),rom.size()));
        const bool silver=rom[0x0F]=='E' && rom[0x0E]=='G';  // IPGE: Storm Silver
        // Which maps retail's guide lists wild creatures for, before the hack's tables take over.
        std::vector<int> retailMaps;
        for(int map=0;map<540;++map)if(ds_guide_here(DsGame::Johto,map,12,6,silver).count)retailMaps.push_back(map);
        DsOrigin cart=ds_read_sacred(rom);
        int hidden=0;for(const auto& f:cart.fieldItems)hidden+=f.hidden;
        std::printf("Sacred cart: %zu map headers, %zu wild sets, %zu trainers, %zu items (%d hidden), %zu evolutions\n",
                    cart.mapWild.size(),cart.wildSets.size(),cart.trainers.size(),cart.fieldItems.size(),hidden,cart.evolutions.size());
        assert(cart.mapWild.size()==540 && cart.wildSets.size()>100 && cart.trainers.size()>700 && cart.evolutions.size()>100);
        ds_set_sacred(&cart);
        int same=0;
        for(int map:retailMaps)same+=ds_guide_here(DsGame::Johto,map,12,6,silver).count>0;
        std::printf("Sacred cart: %d of retail's %zu wild maps have wild creatures here too\n",same,retailMaps.size());
        assert(same*10>=int(retailMaps.size())*9);
        assert(ds_guide_page_count(DsGame::Johto)==4);
        DsCompanion st{};st.game=DsGame::Johto;st.eventFlags.assign(512,0);
        const auto bosses=ds_guide_rows(st,GuidePage::NextBoss,silver);
        for(size_t i=0;i<std::min<size_t>(bosses.size(),8);++i)
          std::printf("  %s | %s | %s\n",bosses[i].title.c_str(),bosses[i].detail.c_str(),bosses[i].answer.c_str());
        assert(bosses.size()>=3 && bosses[0].title=="NEXT: LEADER FALKNER" && !bosses[1].heading);
        const auto tips=ds_guide_rows(st,GuidePage::Tips,silver),where=ds_guide_rows(st,GuidePage::WhereIs,silver);
        std::printf("Sacred cart: TIPS %zu rows, WHERE IS %zu rows\n",tips.size(),where.size());
        assert(!tips.empty() && !where.empty());
        assert(cart.fieldItems.size()>200 && hidden>50);
        ds_set_sacred(nullptr);
        std::puts("PASS a real Sacred Gold / Storm Silver cart: its map headers, wild sets, trainers, items and evolutions");
      }
    }
    {
      // Blaze Black 2 / Volt White 2 Redux: overlay 167's table entry (at 0x9EE00) holds its own load address.
      std::vector<uint8_t> h(0x9EE00+168*32,0);std::memcpy(h.data()+0x0C,"IRDO",4);
      const uint32_t w2=0x02199780,b2=0x02199740;std::memcpy(h.data()+0x9EE00+167*32+4,&w2,4);
      assert(ds_redux_cart(h.data(),h.size())==2);
      std::memcpy(h.data()+0x0C,"IREO",4);assert(ds_redux_cart(h.data(),h.size())==0);
      std::memcpy(h.data()+0x9EE00+167*32+4,&b2,4);assert(ds_redux_cart(h.data(),h.size())==1);
      h[0x1E]=1;assert(ds_redux_cart(h.data(),h.size())==0);
      DsOrigin t;t.species.assign(650,"");t.species[1]="SPROUTLE";t.speciesTypes.assign(650,{255,255});t.speciesTypes[35]={9,9};
      ds_set_redux(&t);
      assert(std::strcmp(ds_species(1,DsGame::White2),"SPROUTLE")==0 && ds_species_type(35,0,DsGame::Black2)==9);
      assert(std::strcmp(ds_species(1,DsGame::Black),"SPROUTLE")!=0);  // the first games keep their own
      ds_set_redux(nullptr);
      // Moon Black 2: Black 2's header, rev 0, with its ARM9 size and ARM7 offset (retail's are 0x736xx / 0x33A400).
      std::vector<uint8_t> mb(0x200,0);std::memcpy(mb.data(),"POKEMON B2",10);std::memcpy(mb.data()+0x0C,"IREO",4);
      const uint32_t mbArm9=0x73540,mbArm7=0x7A200,retailArm7=0x33A400;
      std::memcpy(mb.data()+0x2C,&mbArm9,4);std::memcpy(mb.data()+0x30,&mbArm7,4);
      assert(ds_moon_black2_cart(mb.data(),mb.size()));
      mb[0x1E]=1;assert(!ds_moon_black2_cart(mb.data(),mb.size()));mb[0x1E]=0;
      std::memcpy(mb.data()+0x30,&retailArm7,4);assert(!ds_moon_black2_cart(mb.data(),mb.size()));
      std::memcpy(mb.data()+0x30,&mbArm7,4);std::memcpy(mb.data()+0x0C,"IRDO",4);assert(!ds_moon_black2_cart(mb.data(),mb.size()));
      // Blaze Black / Volt White: Black's or White's header, rev 0, its title padded with spaces; Black's reader with
      // the cart's types (the sequels keep theirs).
      std::vector<uint8_t> bw(0x200,0);std::memcpy(bw.data(),"POKEMON B",9);std::memcpy(bw.data()+0x0C,"IRBO",4);
      assert(!ds_unova_hack_cart(bw.data(),bw.size()));
      bw[0x09]=bw[0x0A]=' ';assert(ds_unova_hack_cart(bw.data(),bw.size()));
      std::memcpy(bw.data()+0x0C,"IRAO",4);assert(ds_unova_hack_cart(bw.data(),bw.size()));
      std::memcpy(bw.data()+0x0C,"IREO",4);assert(!ds_unova_hack_cart(bw.data(),bw.size()));
      std::memcpy(bw.data()+0x0C,"IRBO",4);bw[0x1E]=1;assert(!ds_unova_hack_cart(bw.data(),bw.size()));
      DsOrigin bb;bb.species.assign(650,"");bb.species[1]="SPROUTLE";bb.speciesTypes.assign(650,{255,255});bb.speciesTypes[497]={12,16};
      ds_set_unova_hack(&bb);
      assert(ds_species_type(497,1,DsGame::Black)==16 && std::strcmp(ds_species(1,DsGame::White),"SPROUTLE")==0);
      assert(std::strcmp(ds_species(1,DsGame::Black2),"SPROUTLE")!=0);
      ds_set_unova_hack(nullptr);
      std::puts("PASS Blaze Black / Volt White: told apart by the header; the cart's types on Black's reader");
      {
        // Blaze Black's GUIDE from its cart (redux_guide in Black's files): zone 1's seasonal set, CHILI (11) with the
        // hack's own team, an evolution by item and two item balls. Volt White's tables carry no wild sets, so it keeps
        // no GUIDE, as before.
        DsOrigin g;g.lastSpecies=649;g.species.assign(650,"");g.moves.assign(560,"");g.items.assign(640,"");
        g.speciesTypes.assign(650,{0,0});
        for(int i=1;i<650;++i)g.species[i]="MON"+std::to_string(i);
        g.items[80]="GLOWSTONE";g.items[334]="TM07";g.moves[33]="BUMP";
        std::vector<uint8_t> set(4*0xE8,0);
        for(int season=0;season<4;++season){
          uint8_t* b=set.data()+season*0xE8;b[0]=10;b[8]=uint8_t(500+season);b[9]=uint8_t((500+season)>>8);b[10]=3;b[11]=5;
        }
        g.mapWild={0xFFFF,0};g.wildSets={set};
        g.trainers.assign(616,{});g.trainerParties.assign(616,{});
        g.trainers[11]={3,0,0,2};
        std::vector<uint8_t> party(36,0);
        party[2]=11;party[4]=uint8_t(504);party[5]=uint8_t(504>>8);party[8]=80;party[10]=33;
        party[18+2]=13;party[18+4]=uint8_t(506);party[18+5]=uint8_t(506>>8);
        g.trainerParties[11]=party;
        g.evolutions={{1,2,8,80}};
        g.fieldItems={{1,80,2400,1,false},{1,334,2401,1,false}};
        assert(ds_guide_page_count(DsGame::Black)==int(GuidePage::Stuck));
        ds_set_unova_hack(&g);
        const auto spring=ds_guide_here(DsGame::Black,1,12,1),summer=ds_guide_here(DsGame::Black,1,12,2);
        assert(spring.count==1 && spring.entries[0].species==500 && summer.entries[0].species==501);
        assert(ds_guide_page_count(DsGame::Black)==4);
        DsCompanion s{};s.game=DsGame::Black;s.eventFlags.assign(512,0);s.map=1;
        const auto bosses=ds_guide_rows(s,GuidePage::NextBoss,false);
        assert(bosses.size()>=3 && bosses[0].heading && bosses[0].title.rfind("NEXT: STRIATON GYM LEADER",0)==0);
        assert(bosses[1].detail=="Lv11" && bosses[1].answer=="MON504: BUMP. HOLDS GLOWSTONE" && bosses[2].detail=="Lv13");
        const auto where=ds_guide_rows(s,GuidePage::WhereIs,false);
        assert(where.size()==2 && where[0].title=="TM07" && where[1].title=="GLOWSTONE" && !where[1].done);
        const auto tips=ds_guide_rows(s,GuidePage::Tips,false);
        assert(tips.size()==1 && tips[0].detail=="EVOLUTION BY ITEM");
        const auto here=ds_guide_rows(s,GuidePage::Here,false);
        assert(std::any_of(here.begin(),here.end(),[](const GuideRow& row){return row.heading && row.title=="ITEMS";}));
        // Volt White: the same hack tables with no wild sets read give no GUIDE (retail White's would be wrong).
        DsOrigin vw;vw.species=g.species;vw.speciesTypes=g.speciesTypes;
        ds_set_unova_hack(&vw);
        s.game=DsGame::White;
        assert(ds_guide_rows(s,GuidePage::NextBoss,false).empty() && ds_guide_here(DsGame::White,1,12,1).count==0);
        ds_set_unova_hack(nullptr);
        std::puts("PASS Blaze Black: GUIDE's HERE by season, NEXT BOSS, evolutions and WHERE IS from the cart; Volt White none");
      }
      // A real Blaze Black cart, when one is given (PD_BLAZE_BLACK_ROM; nothing of it is in the repo).
      if(const char* path=std::getenv("PD_BLAZE_BLACK_ROM")){
        const auto rom=read_file_bytes(path);
        assert(ds_unova_hack_cart(rom.data(),rom.size()));
        DsOrigin cart=ds_read_unova_hack(rom);
        std::printf("Blaze Black cart: %zu zones, %zu wild sets, %zu trainers, %zu item balls, %zu evolutions\n",
                    cart.mapWild.size(),cart.wildSets.size(),cart.trainers.size(),cart.fieldItems.size(),cart.evolutions.size());
        assert(cart.mapWild.size()==427 && cart.wildSets.size()>100 && cart.trainers.size()>=600 && cart.evolutions.size()>100);
        assert(cart.fieldItems.size()>100);
        ds_set_unova_hack(&cart);
        // Route 1 (zone 317): the hack's own grass, more kinds than retail's two.
        const auto route1=ds_guide_here(DsGame::Black,317,12,1);
        std::printf("Blaze Black cart: Route 1 lists %d\n",route1.count);
        assert(route1.count>2);
        DsCompanion st{};st.game=DsGame::Black;st.eventFlags.assign(1024,0);
        const auto bosses=ds_guide_rows(st,GuidePage::NextBoss,false);
        for(size_t i=0;i<std::min<size_t>(bosses.size(),8);++i)
          std::printf("  %s | %s | %s\n",bosses[i].title.c_str(),bosses[i].detail.c_str(),bosses[i].answer.c_str());
        assert(bosses.size()>=7 && bosses[0].title.rfind("NEXT: STRIATON GYM LEADER",0)==0 && !bosses[1].heading);
        const auto tips=ds_guide_rows(st,GuidePage::Tips,false),where=ds_guide_rows(st,GuidePage::WhereIs,false);
        std::printf("Blaze Black cart: TIPS %zu rows, WHERE IS %zu rows\n",tips.size(),where.size());
        assert(!tips.empty() && !where.empty());
        ds_set_unova_hack(nullptr);
        std::puts("PASS a real Blaze Black cart: its zones, wild sets by season, trainers, item balls and evolutions");
      }
      // An overlay as the game loads it: as stored, or BLZ-unpacked (four literals, then 18 bytes from 4 back).
      auto put=[](std::vector<uint8_t>& b,size_t at,uint32_t v){for(int i=0;i<4;i++)b[at+i]=uint8_t(v>>(8*i));};
      const unsigned ref=((18-3)<<12)|(4-3);
      std::vector<uint8_t> ov={'P','P',uint8_t(ref),uint8_t(ref>>8),'A','B','C','D',0x08,0,0,0,0,0,0,0,0};
      put(ov,9,(8u<<24)|15u);put(ov,13,7);
      for(int packed=0;packed<2;++packed){
        std::vector<uint8_t> rom(0x400,0);
        put(rom,0x50,0x100);put(rom,0x54,32);put(rom,0x48,0x200);rom[0x100+0x1F]=uint8_t(packed);
        put(rom,0x200,0x300);put(rom,0x204,0x300+uint32_t(ov.size()));std::copy(ov.begin(),ov.end(),rom.begin()+0x300);
        const auto out=ds_overlay(rom,0);
        assert(packed?std::string(out.begin(),out.end())=="PPCDABCDABCDABCDABCDABCD":out==ov);
      }
      std::puts("PASS Redux: told apart by overlay 167's entry; its tables on the sequels' reader; BLZ overlays unpacked");
      {
        // Its GUIDE from the cart (redux_guide): zone 1's seasonal set (four 0xE8-byte blocks), a slot each season.
        DsOrigin g;g.lastSpecies=649;g.species.assign(650,"");g.moves.assign(500,"");g.items.assign(700,"");
        g.speciesTypes.assign(650,{0,0});
        for(int i=1;i<650;++i)g.species[i]="MON"+std::to_string(i);
        g.items[80]="GLOWSTONE";g.items[334]="TM07";g.moves[33]="BUMP";
        std::vector<uint8_t> set(4*0xE8,0);
        for(int season=0;season<4;++season){
          uint8_t* b=set.data()+season*0xE8;b[0]=10;b[8]=uint8_t(500+season);b[9]=uint8_t((500+season)>>8);b[10]=3;b[11]=5;
          b[3]=5;b[0x98]=uint8_t(550);b[0x99]=uint8_t(550>>8);b[0x9A]=20;b[0x9B]=30;  // surfing, all year
        }
        g.mapWild={0xFFFF,0};g.wildSets={set};
        // CHEREN (156): moves and items given (type 3), two mons of 18 bytes, level at 2, species at 4, item at 8.
        g.trainers.assign(782,{});g.trainerParties.assign(782,{});
        g.trainers[156]={3,0,0,2};
        std::vector<uint8_t> party(36,0);
        party[2]=11;party[4]=uint8_t(504);party[5]=uint8_t(504>>8);party[8]=80;party[10]=33;
        party[18+2]=13;party[18+4]=uint8_t(506);party[18+5]=uint8_t(506>>8);
        g.trainerParties[156]=party;
        // Evolutions: one by a used item (Gen 5's method 8), one plain level-up (left out of TIPS); item balls in zone 1.
        g.evolutions={{1,2,8,80},{4,5,4,16}};
        g.fieldItems={{1,80,2400,1,false},{1,334,2401,1,false}};
        ds_set_redux(&g);
        const auto spring=ds_guide_here(DsGame::White2,1,12,1),summer=ds_guide_here(DsGame::White2,1,12,2);
        assert(spring.count==2 && spring.entries[0].species==500 && spring.entries[0].low==3 && spring.entries[0].high==5);
        assert(spring.entries[0].chance==20 && spring.entries[1].method==3 && spring.entries[1].species==550);
        assert(summer.entries[0].species==501 && ds_guide_here(DsGame::White2,1,12,5).entries[0].species==500);
        assert(ds_guide_page_count(DsGame::White2)==4);
        const auto spots=ds_guide_spots(DsGame::White2,501);
        assert(spots.size()==1 && spots[0].map==1 && spots[0].variants==2u);
        DsCompanion s{};s.game=DsGame::White2;s.eventFlags.assign(512,0);s.map=1;
        const auto bosses=ds_guide_rows(s,GuidePage::NextBoss,false);
        assert(bosses.size()>=3 && bosses[0].heading && bosses[0].title.rfind("NEXT: ",0)==0);
        assert(bosses[1].detail=="Lv11" && bosses[1].answer=="MON504: BUMP. HOLDS GLOWSTONE" && bosses[2].detail=="Lv13");
        const auto tips=ds_guide_rows(s,GuidePage::Tips,false);
        assert(tips.size()==1 && tips[0].title=="MON1" && tips[0].detail=="EVOLUTION BY ITEM" && tips[0].hint=="Into MON2.");
        const auto where=ds_guide_rows(s,GuidePage::WhereIs,false);
        assert(where.size()==2 && where[0].title=="TM07" && where[0].detail=="TMs AND HMs" && where[1].title=="GLOWSTONE");
        assert(where[1].detail=="EVOLUTION ITEMS" && where[1].answer.rfind("Lying around ",0)==0 && !where[1].done);
        s.eventFlags[2400/8]|=1u<<(2400%8);
        assert(ds_guide_rows(s,GuidePage::WhereIs,false)[1].done);
        const auto items=ds_guide_rows(s,GuidePage::Here,false);
        assert(std::any_of(items.begin(),items.end(),[](const GuideRow& row){return row.heading && row.title=="ITEMS";}));
        ds_set_redux(nullptr);
        assert(ds_guide_page_count(DsGame::White2)==int(GuidePage::Stuck));
        std::puts("PASS Redux: GUIDE's HERE by season, NEXT BOSS, evolutions and WHERE IS from the cart's own data");
      }
      // A real Blaze Black 2 / Volt White 2 Redux cart, when one is given (PD_REDUX_ROM; nothing of it is in the repo).
      if(const char* path=std::getenv("PD_REDUX_ROM")){
        const auto rom=read_file_bytes(path);
        const int which=ds_redux_cart(rom.data(),rom.size());
        assert(which);
        const DsGame game=which==1?DsGame::Black2:DsGame::White2;
        std::vector<int> retailZones;
        for(int zone=0;zone<615;++zone)if(ds_guide_here(game,zone,12,1).count)retailZones.push_back(zone);
        DsOrigin cart=ds_read_redux(rom);
        std::printf("Redux cart: %zu zones, %zu wild sets, %zu trainers, %zu item balls, %zu evolutions\n",
                    cart.mapWild.size(),cart.wildSets.size(),cart.trainers.size(),cart.fieldItems.size(),cart.evolutions.size());
        assert(cart.mapWild.size()>=615 && cart.wildSets.size()>100 && cart.trainers.size()>780 && cart.evolutions.size()>100);
        ds_set_redux(&cart);
        int same=0;
        for(int zone:retailZones)same+=ds_guide_here(game,zone,12,1).count>0;
        std::printf("Redux cart: %d of retail's %zu wild zones have wild creatures here too\n",same,retailZones.size());
        assert(same*10>=int(retailZones.size())*9);
        assert(ds_guide_page_count(game)==4);
        DsCompanion st{};st.game=game;st.eventFlags.assign(1024,0);
        const auto bosses=ds_guide_rows(st,GuidePage::NextBoss,false);
        for(size_t i=0;i<std::min<size_t>(bosses.size(),10);++i)
          std::printf("  %s | %s | %s\n",bosses[i].title.c_str(),bosses[i].detail.c_str(),bosses[i].answer.c_str());
        assert(bosses.size()>=3 && bosses[0].title.rfind("NEXT: LEADER CHEREN",0)==0 && !bosses[1].heading);
        const auto tips=ds_guide_rows(st,GuidePage::Tips,false),where=ds_guide_rows(st,GuidePage::WhereIs,false);
        std::printf("Redux cart: TIPS %zu rows, WHERE IS %zu rows\n",tips.size(),where.size());
        assert(!tips.empty() && !where.empty() && cart.fieldItems.size()>100);
        ds_set_redux(nullptr);
        std::puts("PASS a real Redux cart: its zones, wild sets by season, trainers, item balls and evolutions");
      }
      // A real Moon Black 2 cart, when one is given (PD_MOON_ROM; nothing of it is in the repo): its own names and
      // trainers, its bosses at Black 2's ids.
      if(const char* path=std::getenv("PD_MOON_ROM")){
        const auto rom=read_file_bytes(path);
        assert(ds_moon_black2_cart(rom.data(),rom.size()) && !ds_redux_cart(rom.data(),rom.size()));
        DsOrigin cart=ds_read_redux(rom,false);
        std::printf("Moon Black 2: %zu zones, %zu wild sets, %zu trainers, %zu item balls, %zu evolutions; No. 349 %s\n",
                    cart.mapWild.size(),cart.wildSets.size(),cart.trainers.size(),cart.fieldItems.size(),cart.evolutions.size(),
                    cart.species.size()>349?cart.species[349].c_str():"?");
        assert(cart.mapWild.size()>=615 && cart.wildSets.size()>100 && cart.trainers.size()>=844);
        ds_set_redux(&cart);ds_set_moon_black2(true);
        DsCompanion st{};st.game=DsGame::Black2;st.eventFlags.assign(1024,0);
        const auto bosses=ds_guide_rows(st,GuidePage::NextBoss,false);
        for(size_t i=0;i<std::min<size_t>(bosses.size(),5);++i)
          std::printf("  %s | %s | %s\n",bosses[i].title.c_str(),bosses[i].detail.c_str(),bosses[i].answer.c_str());
        assert(bosses.size()>=3 && bosses[0].title.rfind("NEXT: LEADER CHEREN",0)==0);
        ds_set_redux(nullptr);ds_set_moon_black2(false);
        std::puts("PASS a real Moon Black 2 cart: its names, wild sets, trainers and bosses from the cart");
      }
      // Boundless Black 2: a header alone isn't enough (its ARM9 at 0x1D0DA000 is checked by CRC32).
      std::vector<uint8_t> bh(0x200,0);std::memcpy(bh.data(),"POKEMON B2",10);std::memcpy(bh.data()+0x0C,"IMWE",4);
      const uint32_t at=0x1D0DA000,sz=0x900A4;std::memcpy(bh.data()+0x20,&at,4);std::memcpy(bh.data()+0x2C,&sz,4);
      assert(ds_boundless_build(bh.data(),bh.size())==0);
      DsOrigin b;b.lastSpecies=dsBoundlessLastSpecies;b.species.assign(1086,"");b.species[1085]="GLIMMERWING";
      b.places={"","Aspertia City","New Bark Town"};b.zonePlaces={0,1,2};
      ds_set_boundless(&b);
      assert(std::strcmp(ds_species(1085,DsGame::Black2),"GLIMMERWING")==0);
      assert(std::strcmp(ds_place(2,DsGame::Black2),"New Bark Town")==0 && std::strcmp(ds_place(9,DsGame::Black2),"?")==0);
      ds_set_boundless(nullptr);
      assert(std::strcmp(ds_place(2,DsGame::Black2),"New Bark Town")!=0);
      {
        // Its builds: v1.1.0 stored its ARM9 at a new offset; each build its own chart and buffers.
        size_t builds=0;const auto* list=ds_boundless_builds(&builds);
        assert(builds==8 && std::strcmp(list[0].version,"1.0")==0 && list[6].arm9Offset==0x1D176000 &&
               list[6].crc==0x33D61749u && list[6].ramShift==0xD34);
        // Its DEX, Town Map and GUIDE on a made-up save in RAM: Black 2's save image (SaveControl 0x0209A338), its
        // Pokédex for retail's species, its own block for the ones it added, its flag banks, its Town Map's places.
        std::vector<uint8_t> ram(0x400000,0);
        const auto put32=[&](uint32_t addr,uint32_t v){std::memcpy(ram.data()+addr-0x02000000,&v,4);};
        const auto set_bit=[&](uint32_t addr,unsigned n){ram[addr-0x02000000+n/8]|=uint8_t(1u<<(n%8));};
        const uint32_t control=0x02100000,backup=0x02100100,image=0x02300000;
        put32(0x0209a338,control);put32(control+16,backup);put32(backup+52,image);
        put32(image+0x21400,0xBEEFCAFEu);
        set_bit(image+0x21400+8,25-1);set_bit(image+0x21400+8+0x54,1-1);   // No. 25 caught, No. 1 seen
        ram[image+103680+4-0x02000000]=2;                                    // in zone 2
        DsOrigin d;d.lastSpecies=dsBoundlessLastSpecies;d.species.assign(1086,"");d.species[712]="FROAKLET";
        d.species[900]="SNOWPUFF";d.places={"","Aspertia City","New Bark Town"};d.zonePlaces={0,1,2,2};
        d.national.assign(1086,0);for(int i=1;i<650;++i)d.national[i]=uint16_t(i);d.national[712]=660;d.national[900]=1000;
        d.dexHeader=0x02208804u+0xD34;d.dexData=0x02208904u+0xD34;
        d.flagBanks={{0x3000,0x33FF,0x0220B680u+0xD34},{0x3400,0x3FFF,0x0220B3E8u+0xD34}};
        std::memcpy(ram.data()+d.dexHeader-0x02000000,"B2DEXEXT",8);
        set_bit(d.dexData,712);set_bit(d.dexData+2*0x9A,900);               // 712 caught, 900 seen (a female)
        set_bit(d.flagBanks[1][2],15803-0x3400);                              // New Bark Town's arrival, past the save's
        d.townPlaces={{1,1,232,158,0,2472,-1},{2,2,400,80,0,15803,-1}};d.townZones={-1,0,1,1};
        ds_set_boundless(&d);
        auto s=ds_read_companion(ram.data(),ram.size(),DsGame::Black2);
        assert(s.valid && s.dexValid && s.dexSeen.size()==1086);
        assert(s.dexCaught[25] && s.dexSeen[1] && !s.dexCaught[1] && s.dexCaught[712] && s.dexSeen[900] && !s.dexCaught[900]);
        assert(!s.dexSeen[711] && s.seenCount==4 && s.caughtCount==2);
        assert(ds_event_flag(s,15803) && !ds_event_flag(s,15802) && !ds_event_flag(s,2472));
        assert(s.map==2 && s.mapX==400/8 && s.mapY==80/8);
        const auto where=ds_map_position(s);assert(where.x==400 && where.y==80);
        assert(ds_map_cursor_max(DsGame::Black2).x==63);
        const auto places=ds_map_places(s);
        assert(places.size()==2 && std::strcmp(places[1].name,"New Bark Town")==0 && places[1].position.x==50);
        // No block of its own yet (a new game before it saved): retail's species only.
        std::memset(ram.data()+d.dexHeader-0x02000000,0,8);
        s=ds_read_companion(ram.data(),ram.size(),DsGame::Black2);
        assert(s.dexValid && !s.dexCaught[712] && s.caughtCount==1);
        // Its evolution methods past Gen 5's.
        assert(ds_evolution_requirement({1,2,32,30},DsGame::Black2)=="Lv30 / day");
        assert(ds_evolution_requirement({1,2,34,0x0120},DsGame::Black2)=="Lv32 / Dark type in party");
        assert(ds_evolution_requirement({1,2,42,17},DsGame::Black2).find("know a")!=std::string::npos);
        // GUIDE: a wild set (Black 2's 0xE8-byte block) and the first leader's team at Black 2's id, from the cart.
        std::vector<uint8_t> set(0xE8,0);set[0]=20;set[0x08]=0xC8;set[0x09]=0x02;set[0x0A]=5;set[0x0B]=7;  // 712, Lv5-7
        d.mapWild={0xFFFF,0xFFFF,0};d.wildSets={set};
        d.trainers.assign(157,{});d.trainerParties.assign(157,{});
        d.trainers[156]={0,0,0,1};d.trainerParties[156]={0,0,12,0,0xC8,0x02,0,0};
        s=ds_read_companion(ram.data(),ram.size(),DsGame::Black2);
        const auto here=ds_guide_here(DsGame::Black2,2,12,3);
        assert(here.count==1 && here.entries[0].species==712 && here.entries[0].low==5 && here.entries[0].high==7);
        assert(ds_guide_spots(DsGame::Black2,712,false).size()==1);
        s.eventFlags.resize(1024);
        const auto bosses=ds_guide_rows(s,GuidePage::NextBoss,false);
        assert(bosses.size()>=2 && bosses[0].title.rfind("NEXT: LEADER CHEREN",0)==0 && bosses[1].answer.rfind("FROAKLET",0)==0);
        {
          // The same wild slot and boss in a form with a record of its own: that form's id and types, its species' name,
          // DEX entry and AREA page. A form with none stays its species.
          DsOrigin f=d;f.speciesTypes.assign(dsBoundlessLastForm+1,{255,255});
          f.speciesTypes[712]={11,11};f.speciesTypes[1300]={9,8};
          f.forms={{712,1300,1}};
          f.wildSets[0][0x09]=uint8_t(0x02|1<<3);                    // the top five bits of the slot's species word
          f.trainerParties[156]={0,0,12,0,0xC8,0x02,1,0};
          ds_set_boundless(&f);
          assert(f.formSpecies(712,1)==1300 && f.formSpecies(712,2)==712 && f.formSpecies(712,0)==712);
          assert(ds_base_species(1300,DsGame::Black2)==712 && ds_base_species(712,DsGame::Black2)==712);
          assert(std::strcmp(ds_species(1300,DsGame::Black2),"FROAKLET")==0 && ds_species_type(1300,0,DsGame::Black2)==9);
          const auto wild=ds_guide_here(DsGame::Black2,2,12,3);
          assert(wild.count==1 && wild.entries[0].species==1300);
          assert(ds_guide_spots(DsGame::Black2,712,false).size()==1);
          const auto team=ds_guide_rows(s,GuidePage::NextBoss,false);
          assert(team[1].answer.rfind("FROAKLET",0)==0 && team[1].hint!=bosses[1].hint);
          auto rows=ds_guide_rows(s,GuidePage::Here,false);
          const auto named=[&](const GuideRow& row){return row.title.rfind("FROAKLET (",0)==0;};
          assert(std::none_of(rows.begin(),rows.end(),named));
          s.dexCaught.assign(1086,false);s.dexSeen.assign(1086,false);s.dexSeen[712]=s.dexCaught[712]=true;
          rows=ds_guide_rows(s,GuidePage::Here,false);
          const auto caught=std::find_if(rows.begin(),rows.end(),named);
          assert(caught!=rows.end() && caught->done);
        }
        ds_set_boundless(nullptr);
        std::puts("PASS Boundless Black 2: its DEX (the save's and its own block), flag banks, Town Map place and GUIDE");
      }
      // A real Boundless Black 2 cart, when one is given (PD_BOUNDLESS_ROM; nothing of it is in the repo).
      if(const char* path=std::getenv("PD_BOUNDLESS_ROM")){
        const auto rom=read_file_bytes(path);
        const int build=ds_boundless_build(rom.data(),rom.size());
        assert(build>0);
        DsOrigin cart=ds_read_boundless(rom,build);
        size_t count=0;const auto* builds=ds_boundless_builds(&count);
        std::printf("Boundless Black 2 %s: %zu zones, %zu wild sets, %zu trainers, %zu item balls, %zu evolutions, %zu Town "
                    "Map places, TM01 %d; No. 1085 %s (National %d)\n",builds[build-1].version,cart.mapWild.size(),
                    cart.wildSets.size(),cart.trainers.size(),cart.fieldItems.size(),cart.evolutions.size(),cart.townPlaces.size(),
                    cart.machines[0],cart.species.size()>1085?cart.species[1085].c_str():"?",cart.national.size()>1085?cart.national[1085]:0);
        assert(cart.mapWild.size()>=1268 && cart.wildSets.size()>200 && cart.trainers.size()>=1272 && cart.townPlaces.size()>100);
        assert(cart.national.size()==1086 && cart.national[710]>=650 && cart.machines[0]>0);
        ds_set_boundless(&cart);
        const auto art=ds_dex_art(rom,DsGame::Black2);
        int pages=0,fronts=0;
        for(int n=1;n<=dsBoundlessLastNational;++n){
          const int species=size_t(n)<art.regional.size()?art.regional[n]:0;
          if(!species)continue;
          pages+=!art.details[species].description.empty();
          if(n%50==0 || n==1025)fronts+=ds_dex_page(art,DsGame::Black2,species).side==96;
        }
        std::printf("  DEX: %zu numbers, %d pages with text, %d of 21 fronts sampled; %zu evolutions\n",art.regional.size(),pages,
                    fronts,art.evolutions.size());
        assert(art.regional.size()==1026 && pages>1000 && fronts==21);
        const auto map=ds_map_art(rom,DsGame::Black2);
        assert(map.width==512 && map.height==168 && map.blocks.size()==6);
        const auto icons=ds_party_icons(rom,DsGame::Black2);
        assert(icons.size()==size_t(dsBoundlessLastForm)+1 && icons[1085].size()==32*32 && icons[25].size()==32*32);
        {
          // Its forms (as PokeDaisy's test has them): each with a picture, growth, types and level-up moves of its own.
          int added=0,wilds=0,bossForms=0;
          for(const auto& f:cart.forms){
            added+=f[1]>=dsBoundlessFirstNewForm;
            if(icons[f[1]].size()!=32*32 || ds_level_moves(art,DsGame::Black2,f[1]).empty() ||
               ds_species_type(f[1],0,DsGame::Black2)<0 || art.details[f[1]].growth>5)
              std::printf("  form %d of %d (%d) is missing something\n",f[2],f[0],f[1]);
            assert(icons[f[1]].size()==32*32 && !ds_level_moves(art,DsGame::Black2,f[1]).empty());
          }
          assert(added==325 && cart.formIcons.size()==cart.forms.size());
          assert(cart.formSpecies(38,1)==1256 && cart.formSpecies(479,1)==692 && cart.formSpecies(479,5)==696 &&
                 cart.formSpecies(386,1)==685 && cart.formSpecies(201,5)==201 && cart.formSpecies(38,9)==38);
          assert(ds_species_type(1256,0,DsGame::Black2)==15 && ds_species_type(1256,1,DsGame::Black2)==9);
          assert(std::strcmp(ds_species(1256,DsGame::Black2),ds_species(38,DsGame::Black2))==0 && icons[1256]!=icons[38]);
          for(const auto& set:cart.wildSets)for(size_t at=8;at+4<=0xE8 && at+4<=set.size();at+=4){
            const int word=set[at]|set[at+1]<<8,form=word>>11;
            if(!form)continue;
            ++wilds;
            if(wilds<=8)std::printf("  wild: %s form %d -> %d\n",ds_species(word&0x7FF,DsGame::Black2),form,cart.formSpecies(word&0x7FF,form));
          }
          for(size_t t=0;t<cart.trainers.size();++t){
            const auto& head=cart.trainers[t];const auto& p=cart.trainerParties[t];
            const size_t size=8+(head[0]&2?2:0)+(head[0]&1?8:0);
            for(size_t at=0;at+size<=p.size();at+=size){
              const int sp=(p[at+4]|p[at+5]<<8)&0x7FF,form=p[at+6]|p[at+7]<<8;
              if(form && cart.formSpecies(sp,form)!=sp && ++bossForms<=8)
                std::printf("  trainer %zu: Lv%d %s form %d -> %d\n",t,p[at+2],ds_species(sp,DsGame::Black2),form,cart.formSpecies(sp,form));
            }
          }
          std::printf("  FORMS: %zu with their own record (%d added); %d wild slots and %d trainers' Pokemon in one\n",
                      cart.forms.size(),added,wilds,bossForms);
        }
        DsCompanion st{};st.game=DsGame::Black2;st.eventFlags.assign(1024,0);
        const auto bosses=ds_guide_rows(st,GuidePage::NextBoss,false);
        for(size_t i=0;i<std::min<size_t>(bosses.size(),6);++i)
          std::printf("  %s | %s | %s\n",bosses[i].title.c_str(),bosses[i].detail.c_str(),bosses[i].answer.c_str());
        assert(bosses.size()>=3 && bosses[0].title.rfind("NEXT: LEADER CHEREN",0)==0);
        const auto tips=ds_guide_rows(st,GuidePage::Tips,false),whereIs=ds_guide_rows(st,GuidePage::WhereIs,false);
        st.map=cart.townPlaces.empty()?0:cart.townPlaces[0][0];
        std::printf("  EVOLUTIONS %zu rows, WHERE IS %zu rows; pages %d\n",tips.size(),whereIs.size(),ds_guide_page_count(DsGame::Black2));
        assert(!tips.empty() && !whereIs.empty() && ds_guide_page_count(DsGame::Black2)==4);
        ds_set_boundless(nullptr);
        std::puts("PASS a real Boundless Black 2 cart: its DEX, Town Map, icons, wild sets, trainers, items and evolutions");
      }
      // The ARM9 as it runs: the module parameters (0x1C before the nitro magic) say where the packed part ends.
      std::vector<uint8_t> rom(0x1000,0);
      const uint32_t ram=0x02000000;put(rom,0x20,0x400);put(rom,0x28,ram);
      std::vector<uint8_t> code(0x40,0x11);put(code,0x20,0xDEC00621);put(code,0x24,0x2106C0DE);
      put(code,0x20-0x1C+0x14,ram+0x40+uint32_t(ov.size()));  // packed part: the code, then the BLZ stream
      code.insert(code.end(),ov.begin(),ov.end());code.push_back(0x77);
      put(rom,0x2C,uint32_t(code.size()));std::copy(code.begin(),code.end(),rom.begin()+0x400);
      const auto arm9=ds_arm9(rom);
      assert(arm9.size()==code.size()+7 && arm9.back()==0x77);
      assert(std::string(arm9.begin()+0x40,arm9.begin()+0x40+24)=="PPCDABCDABCDABCDABCDABCD");
      std::puts("PASS Boundless Black 2: its names and places on the sequels' reader; the ARM9 unpacked by its parameters");
    }
    code("CPUF",0);assert(!ds_platinum_cart(rom.data(),rom.size()));
    code("ZZZZ",0);assert(ds_cart_label(rom.data(),rom.size())=="a cart coded ZZZZ");
  }
  assert(!ds_battle_view(0,true,true,false).bottom);
  assert(ds_battle_view(1,true,true,false).bottom);
  assert(!ds_battle_view(1,true,false,true).bottom);
  assert(ds_battle_view(1,true,false,false,1).bottom);
  assert(!ds_battle_view(1,true,true,false,0).bottom);
  assert(ds_battle_view(1,false,false,true).bottom);
  std::puts("PASS automatic screen transitions and temporary manual override");
  {
    // The wings' party panel can't look a DS species up, so the snapshot carries each one's types (they all read
    // NORMAL before). Fire / Fighting, Electric alone, and an egg with none.
    DsCompanion s;s.game=DsGame::Platinum;s.valid=true;s.party.resize(3);
    s.party[0].species=392;s.party[1].species=405;s.party[2].species=1;s.party[2].egg=true;
    const pd_snapshot h=ds_party_snapshot(s);
    assert(h.partyCount==3 && h.party[0].hasTypes && h.party[0].type1==10 && h.party[0].type2==1);
    assert(h.party[1].hasTypes && h.party[1].type1==13 && h.party[1].type2==13 && !h.party[2].hasTypes);
    std::puts("PASS the wings' party types");
  }
  assert(argc==3 || argc==4);std::ifstream file(argv[1],std::ios::binary);
  std::vector<uint8_t> ram{std::istreambuf_iterator<char>(file),{}};
  assert(ram.size()==4*1024*1024);
  auto battlePath=std::filesystem::path(argv[1]).parent_path().parent_path()/"platinum_battle"/"mainram.bin";
  std::ifstream capturedBattle(battlePath,std::ios::binary);
  battleRam={std::istreambuf_iterator<char>(capturedBattle),{}};
  assert(battleRam.size()==4*1024*1024);
  const auto* game=pk_nds_field_game("CPUE",1);assert(game && game->offBattleContext==0x30 && game->offCommand==8);
  assert(pk_nds_field_state(game,battle_read32,nullptr,0)&PK_NDS_FIELD_BATTLE);
  auto fs=battle_read32(game->fieldSystemPtr),pm=battle_read32(fs+game->offProcessManager),child=battle_read32(pm+4);
  auto system=battle_read32(child+0x1c),context=battle_read32(system+game->offBattleContext);
  assert(context>=0x02000000 && context<=0x023ffff0);
  // The captured fixture omits the controller head; seed just that test field.
  uint32_t command=PK_NDS_BATTLE_SELECTING;
  std::memcpy(battleRam.data()+context-0x02000000+game->offCommand,&command,4);
  assert(pk_nds_battle_command(game,battle_read32)==pk_nds_battle_selecting(game));
  std::puts("PASS captured battle pointer chain and Platinum controller metadata");
  test_heal(ram,DsGame::Platinum,"Platinum");
  {
    auto johto=read_file_bytes((std::filesystem::path(argv[1]).parent_path().parent_path()/"heartgold"/"mainram.bin").string());
    if(johto.size()==4*1024*1024)test_heal(johto,DsGame::Johto,"HeartGold");
  }
  {
    // Diamond / Pearl's battles (the diamond_battle fixture: a wild one at the commands, TURTWIG against STARLY): a
    // battle-only table found by the cart's code and revision, the battle's touch bits, and the BATTLE tab's read on
    // Diamond's save. Pearl's cart is Diamond's code at the same addresses.
    const auto platinumBattle=battleRam;
    battleRam=read_file_bytes((std::filesystem::path(argv[1]).parent_path().parent_path()/"diamond_battle"/"mainram.bin").string());
    assert(battleRam.size()==4*1024*1024);
    assert(!pk_nds_field_game("ADAE",5) && !pk_nds_field_game("APAE",5));   // no field rules for them
    const auto* dp=pk_nds_battle_game("ADAE",5);
    assert(dp && dp==pk_nds_battle_game("APAE",5) && dp->battleOnly && !pk_nds_battle_game("ADAE",0));
    assert(pk_nds_battle_game("CPUE",1)==pk_nds_field_game("CPUE",1) && !pk_nds_field_game("CPUE",1)->battleOnly);
    assert(pk_nds_field_state(dp,battle_read32,nullptr,0)==(PK_NDS_FIELD_KNOWN|PK_NDS_FIELD_BATTLE|PK_NDS_FIELD_LOCKED|
                                                              PK_NDS_FIELD_TOUCH_BATTLE_MENU));
    assert(pk_nds_battle_command(dp,battle_read32)==pk_nds_battle_selecting(dp));
    const auto dfs=battle_read32(dp->fieldSystemPtr),dchild=battle_read32(battle_read32(dfs)+4);
    const auto dctx=battle_read32(battle_read32(dchild+0x1c)+dp->offBattleContext);
    battleRam[dctx-0x02000000]=7;   // the bag: a screen of its own, faded in
    assert(pk_nds_field_state(dp,battle_read32,nullptr,0)&PK_NDS_FIELD_TOUCH_FADES);
    battleRam[dctx-0x02000000]=1;
    ds_set_diamond(1);
    const auto dsave=ds_read_companion(battleRam.data(),battleRam.size());
    assert(dsave.valid && dsave.party.size()==1 && dsave.party[0].species==387 && dsave.party[0].level==5);
    pd_snapshot fight{};
    ds_read_battle_companion(dp,battle_read32,battleRam.data(),battleRam.size(),dsave,fight);
    assert(fight.valid && fight.inBattle && !fight.isTrainer && !fight.isDouble);
    assert(fight.battlers[0].species==387 && fight.battlers[0].level==5 && fight.battlers[0].hp==21 &&
           fight.battlers[0].maxHp==21 && fight.battlers[0].pp[0]==35 && fight.battlers[0].pp[1]==40);
    assert(fight.battlers[1].species==396 && fight.battlers[1].level==2 && fight.battlers[1].hp==14 &&
           fight.battlers[1].type1==0 && fight.battlers[1].type2==2);
    assert(!std::strcmp(ds_move(fight.battlers[0].moves[0],DsGame::Platinum),"Tackle"));
    assert(fight.partyCount==1 && fight.party[0].species==387);
    {
      // SECOND SCREEN's battle card from this battle: the wild foe, its level and HP, your moves.
      battle_card_info card{};battle_cards_fill_source(&fight,&platinumNames,&card);
      DsSecondScreenIn in;in.title="Diamond";in.save=&dsave;in.inBattle=true;in.battle=&fight;in.card=&card;
      assert(ds_second_screen_json(secondJson,sizeof secondJson,in,1)>0 && json_balanced(secondJson));
      assert(std::strstr(secondJson,"\"battle\":{\"foe\":\"") && std::strstr(secondJson,"\"level\":2,\"hp\":14,") &&
             std::strstr(secondJson,"\"wild\":true"));
      const std::string tackle=std::string("{\"n\":\"")+card.move[0]+"\",\"pct\":";
      assert(card.moves>=2 && std::strstr(secondJson,tackle.c_str()));
      in.battle=nullptr;  // a battle with no read (a double): the page says so
      assert(ds_second_screen_json(secondJson,sizeof secondJson,in,2)>0 && std::strstr(secondJson,"\"battle\":{\"double\":true}"));
      std::puts("PASS SECOND SCREEN's battle card from a DS battle");
    }
    {
      // BATTLE WINGS on a DS game (DS LAYOUT WINGS): this battle's details split by weight, each wing drawn from the
      // read with the game's own names, every shown detail landing where a drag can pick it up.
      struct pd_ow_split sp{};pd_bt_split(PD_BT_DETAILS_DEFAULT,0,&sp);
      assert(sp.nLeft>0 && sp.nRight>0 && sp.nLeft+sp.nRight==6);
      // platinumNames has no icons, as frontend.cpp's source: the wing draws a ball in their place.
      int seen=0;
      for(int side=0;side<2;side++){
        std::vector<uint32_t> wpx(240*640,QUICK_CLEAR);pd_canvas wc;pd_canvas_init(&wc,240,640,wpx.data());
        pd_ui_bt_wing(&wc,nullptr,&fight,&platinumNames,side?sp.right:sp.left,side?sp.nRight:sp.nLeft);
        // CAUGHT reads the Pokedex: this fixture's save has none, so that detail draws nothing (no hit) and the rest do.
        int asked=0;
        for(int i=0;i<(side?sp.nRight:sp.nLeft);i++)if((side?sp.right:sp.left)[i]!=PD_BTD_CAUGHT)asked++;
        assert(pd_ui_bt_hit_count==asked);
        for(int i=0;i<pd_ui_bt_hit_count;i++){
          assert(pd_ui_bt_hits[i].y1>pd_ui_bt_hits[i].y0 && pd_ui_bt_hits[i].y0>=0);
          seen|=1<<pd_ui_bt_hits[i].detail;
        }
        bool drawn=false;for(auto p:wpx)drawn|=p!=QUICK_CLEAR;assert(drawn);
      }
      assert(seen==(PD_BT_DETAILS_DEFAULT&~(1<<PD_BTD_CAUGHT)));
      std::puts("PASS BATTLE WINGS' details from a DS battle");
    }
    // Outside a battle the table reads nothing more: no field bits at all.
    std::memset(battleRam.data()+dchild-0x02000000,0,4);
    assert(pk_nds_field_state(dp,battle_read32,nullptr,0)==PK_NDS_FIELD_KNOWN);
    ds_read_battle_companion(dp,battle_read32,battleRam.data(),battleRam.size(),dsave,fight);
    assert(!fight.inBattle);
    ds_set_diamond(0);
    battleRam=platinumBattle;
    std::puts("PASS Diamond / Pearl battle");
  }
  auto s=ds_read_companion(ram.data(),ram.size());
  assert(s.valid && s.party.size()==1);
  assert(s.party[0].species==387 && s.party[0].level==6);
  pd_snapshot hs{};hs.valid=true;hs.partyCount=1;
  hs.party[0].species=s.party[0].species;hs.party[0].level=s.party[0].level;
  hs.party[0].hp=s.party[0].hp;hs.party[0].maxHp=s.party[0].maxHp;
  std::vector<uint32_t> hpixels(341*256,QUICK_CLEAR);pd_canvas hc;pd_canvas_init(&hc,341,256,hpixels.data());
  int icons=0;
  hud_party_draw(&hc,&hs,&icons,[](pd_canvas*,void* ctx,const pd_mon* mon,int,int,bool){
    assert(mon->species==387 && mon->level==6);++*static_cast<int*>(ctx);
  });
  assert(icons==1);quick_finish(&hc);
  bool drawn=false;for(auto p:hpixels)drawn|=p!=0;assert(drawn);
  std::puts("PASS shared party HUD with captured Gen 4 data and backend asset callback");
  {
    // SECOND SCREEN (second_screen_ds.h): the DS companion's PARTY, BAG and GUIDE as the phone's page reads them.
    DsSecondScreenIn in;in.title="Platinum";in.save=&s;
    const size_t n=ds_second_screen_json(secondJson,sizeof secondJson,in,7);
    assert(n>0 && n==std::strlen(secondJson) && json_balanced(secondJson));
    assert(std::strstr(secondJson,"{\"v\":1,\"seq\":7,\"game\":\"Platinum\"") && std::strstr(secondJson,"\"ok\":true"));
    const std::string species=std::string("\"species\":\"")+ds_species(387,DsGame::Platinum)+"\",\"level\":6,";
    assert(std::strstr(secondJson,species.c_str()) && std::strstr(secondJson,"\"kinds\":[{\"n\":\""));
    assert(std::strstr(secondJson,"\"dex\":{\"caught\":1,\"seen\":2}") && std::strstr(secondJson,"\"battle\":null"));
    assert(std::strstr(secondJson,"\"bag\":[") && std::strstr(secondJson,"\"guide\":{\"place\":\""));
    // No read: "ok":false and why, for the page to say.
    DsSecondScreenIn none;none.title="Explorers";none.note="THE COMPANION DOESN'T READ THIS GAME";
    assert(ds_second_screen_json(secondJson,sizeof secondJson,none,8)>0 && json_balanced(secondJson));
    assert(std::strstr(secondJson,"\"ok\":false,\"note\":\"THE COMPANION DOESN'T READ THIS GAME\"}"));
    // Too much for the buffer: the short form, still whole.
    static char small[600];
    assert(ds_second_screen_json(small,sizeof small,in,9)>0 && json_balanced(small) && std::strstr(small,"\"ok\":false}"));
    std::puts("PASS SECOND SCREEN's state from a DS companion read");
  }
  assert(s.dexValid && s.seenCount==2 && s.caughtCount==1);
  assert(s.dexSeen[387] && s.dexSeen[390] && s.dexCaught[387] && !s.dexCaught[390]);
  assert(s.dexSeen.size()==494);

  assert(s.mapX==3 && s.mapY==27); // Player's house: use its outside exit block.
  assert(ds_map_section(s.mapX,s.mapY)==1);
  assert(std::strcmp(ds_map_name(1),"Twinleaf Town")==0);
  assert(ds_map_section(0,0)==-1 && ds_map_section(-1,0)==-1 && ds_map_section(30,0)==-1);
  assert(ds_map_art({}).background.empty());
  assert(ds_party_icons({}).empty());
  if(argc==4){
    std::ifstream cart(argv[3],std::ios::binary);std::vector<uint8_t> bytes{std::istreambuf_iterator<char>(cart),{}};
    auto icons=ds_party_icons(bytes);assert(icons.size()==495);
    for(int species: {1,387,412,493,494}){
      assert(icons[species].size()==1024);bool clear=false,opaque=false;
      for(auto p:icons[species]){clear|=p==0;opaque|=(p>>24)==255;}assert(clear && opaque);
    }
    std::puts("PASS real ROM party icons including Gen 4 species, Burmy and egg");
    auto art=ds_map_art(bytes);assert(art.width==216 && art.height==168);
    assert(art.background.size()==216*168 && art.blocks.size()==21 && art.heads.size()==2);
    bool varied=false;for(auto px:art.background)varied|=px!=art.background[0];assert(varied);
    std::puts("PASS real ROM Town Map tiles/palettes/cells and player heads decoded");
  }
  std::puts("PASS map grid blank/bounds and captured indoor exit-location fallback");
  bool potion=false,balls=false;
  for(auto i:s.bag){potion|=i.id==17 && i.count==3;balls|=i.id==4 && i.count==5;}
  assert(potion && balls);
  assert(std::strcmp(ds_species(387),"TURTWIG")==0);
  std::puts("PASS captured upstream Platinum RAM fixture: party, checksum/decryption and bag");
  {
    // A language cart (ds_ports.h): the US reader on the cart's own pointers. Spanish Platinum's sit 0x200 higher.
    const ds_port spain=ds_language_port("CPUS",0);
    assert(spain.game==DS_PORT_PLATINUM && spain.saveData==0x021C0994 && spain.system==0x021C09DC);
    auto moved=ram;
    auto word=[&](uint32_t at)->uint8_t*{return moved.data()+(at-0x02000000);};
    std::memcpy(word(spain.saveData),word(pd_ds_data::saveDataPtr),4);std::memset(word(pd_ds_data::saveDataPtr),0,4);
    std::memcpy(word(spain.system),word(pd_ds_data::fieldSystemPtr),4);std::memset(word(pd_ds_data::fieldSystemPtr),0,4);
    assert(!ds_read_companion(moved.data(),moved.size()).valid);  // the US pointer: nothing there now
    ds_set_port(spain.saveData,spain.system);
    auto t=ds_read_companion(moved.data(),moved.size());
    ds_set_port(0,0);
    assert(t.valid && t.party.size()==1 && t.party[0].species==387 && t.mapX==s.mapX && t.mapY==s.mapY);
    // Every list's cart: the derived French / German pointers match upstream's configs; US carts have their own readers.
    const ds_port fr=ds_language_port("CPUF",0),de=ds_language_port("IPGD",0),wf=ds_language_port("IRAF",0);
    assert(fr.game==DS_PORT_PLATINUM && fr.saveData==0x021C0974 && fr.system==0x021C09BC);
    assert(de.game==DS_PORT_SOULSILVER && de.saveData==0x021D2208 && de.system==0x021D4138);
    assert(wf.game==DS_PORT_WHITE && wf.saveData==0x020A7238 && wf.system==0x021461E8);
    assert(ds_language_port("IPKE",10).game==DS_PORT_HEARTGOLD && ds_language_port("IRDJ",1).game==DS_PORT_WHITE2);
    assert(ds_language_port("IREK",0).game==DS_PORT_BLACK2 && ds_language_port("IRBK",0).game==DS_PORT_BLACK);
    assert(ds_language_port("IPKE",0).game==DS_PORT_NONE && ds_language_port("IRBO",0).game==DS_PORT_NONE);
    assert(ds_language_port("IRDJ",0).game==DS_PORT_NONE && ds_language_port("ADAE",5).game==DS_PORT_NONE);
    static const char* const listed[]={"CPUD","CPUF","CPUS","IPGD","IPGF","IPGI","IPGJ","IPGK","IPGS","IPKD","IPKF","IPKI",
      "IPKJ","IPKK","IPKS","IRAD","IRAF","IRAI","IRAJ","IRAK","IRAS","IRBD","IRBF","IRBI","IRBJ","IRBK","IRBS","IRDD","IRDF",
      "IRDI","IRDK","IRDS","IRED","IREF","IREI","IREK","IRES"};
    for(const char* c:listed)assert(ds_language_port(c,0).game!=DS_PORT_NONE);
    std::puts("PASS language carts: the US reader on a port's own pointers, every listed cart mapped");
  }
  {
    // Diamond / Pearl (ds_set_diamond): the fixture's party, trainer and bag moved to Diamond's offsets read the same.
    std::vector<uint8_t> rom(0x200,0);std::memcpy(rom.data()+0x0C,"APAE",4);rom[0x1E]=5;
    assert(ds_diamond_cart(rom.data(),rom.size()));rom[0x1E]=0;assert(!ds_diamond_cart(rom.data(),rom.size()));
    const auto word=[&](const std::vector<uint8_t>& m,uint32_t at){uint32_t v;std::memcpy(&v,m.data()+(at-0x02000000),4);return v;};
    const uint32_t plat=word(ram,pd_ds_data::saveDataPtr)+pd_ds_data::bodyOff;
    std::vector<uint8_t> dp(ram.size(),0);
    const uint32_t save=0x02280000,body=save+0x214;
    std::memcpy(dp.data()+(0x021C59C8-0x02000000),&save,4);
    auto copy=[&](uint32_t to,uint32_t from,size_t n){std::memcpy(dp.data()+(to-0x02000000),ram.data()+(from-0x02000000),n);};
    copy(body+0x64,plat+pd_ds_data::trainerOff,28);copy(body+0x90,plat+pd_ds_data::partyOff,0x594);
    copy(body+0x624,plat+pd_ds_data::bagOff,0x770);
    const uint32_t jubilife=3;std::memcpy(dp.data()+(body+0x1238-0x02000000),&jubilife,4);  // header 3: Jubilife City
    // ... at its block (4, 23) on the main matrix (no field up: the save's Location's x / z, 32 tiles a block)
    const uint32_t jx=4*32+16,jz=23*32+16;
    std::memcpy(dp.data()+(body+0x1238+8-0x02000000),&jx,4);std::memcpy(dp.data()+(body+0x1238+12-0x02000000),&jz,4);
    // The Pokédex: Platinum's flags (the same layout) in Diamond's chunk at 0x12DC, its national flag at 0x139.
    copy(body+0x12DC,plat+pd_ds_data::pokedexOff,0x104);dp[body+0x12DC+0x139-0x02000000]=1;
    assert(!ds_read_companion(dp.data(),dp.size()).valid);  // Platinum's reader: no save at its pointer
    ds_set_diamond(1);
    auto d=ds_read_companion(dp.data(),dp.size());
    assert(std::strcmp(ds_place(d.map,DsGame::Platinum),"Jubilife City")==0);
    {
      // Their own GUIDE (gen_guide.py's di / pe / dp tables, from GuideGen4DiamondGen.kt): ROUTE 201's grass by day,
      // ETERNA FOREST's in each game, NEXT BOSS in their gym order with the League done once the game is cleared.
      const auto route=ds_guide_here(DsGame::Platinum,342,12,6);
      assert(route.count==2 && (route.entries[0].species==396 || route.entries[0].species==399));
      assert(route.entries[0].low==2 && route.entries[0].high==3 && route.entries[0].chance==50);
      const auto has=[](DsGuideHere h,int species){
        for(int i=0;i<h.count;++i)if(h.entries[i].species==species)return true;
        return false;
      };
      assert(has(ds_guide_here(DsGame::Platinum,203,12,6),266) && !has(ds_guide_here(DsGame::Platinum,203,12,6),268));
      ds_set_diamond(2);
      assert(has(ds_guide_here(DsGame::Platinum,203,12,6),268) && !has(ds_guide_here(DsGame::Platinum,203,12,6),266));
      ds_set_diamond(1);
      assert(!d.eventFlags.empty() && ds_guide_page_count(DsGame::Platinum)==int(GuidePage::Count));
      auto bosses=ds_guide_rows(d,GuidePage::NextBoss,false);
      assert(!bosses.empty() && bosses[0].title=="NEXT: LEADER ROARK");
      auto beaten=d;beaten.badges=1;
      assert(ds_guide_rows(beaten,GuidePage::NextBoss,false)[0].title=="NEXT: LEADER GARDENIA");
      beaten.badges=0xFF;
      assert(ds_guide_rows(beaten,GuidePage::NextBoss,false)[0].title=="NEXT: ELITE FOUR AARON");
      beaten.gameCleared=true;
      assert(ds_guide_rows(beaten,GuidePage::NextBoss,false).empty());
      const auto where=ds_guide_rows(d,GuidePage::WhereIs,false);
      assert(std::any_of(where.begin(),where.end(),[](const GuideRow& r){return r.title=="HM04 STRENGTH";}));
      d.map=385;  // ROUTE 217: its HM08 ball among HERE's items
      const auto here=ds_guide_rows(d,GuidePage::Here,false);
      assert(std::any_of(here.begin(),here.end(),[](const GuideRow& r){return r.title.rfind("HM08",0)==0;}));
      d.map=int(jubilife);
    }
    ds_set_diamond(0);
    assert(d.valid && d.party.size()==1 && d.party[0].species==387 && d.party[0].level==6);
    assert(d.trainer==s.trainer && d.money==s.money && d.bag.size()==s.bag.size());
    assert(d.dexValid && s.dexValid && d.seenCount==s.seenCount && d.caughtCount==s.caughtCount && d.seenCount>0 && d.nationalDex);
    assert(d.mapX==4 && d.mapY==23 && std::strcmp(ds_map_name(ds_map_section(d.mapX,d.mapY)),"Jubilife City")==0);
    std::puts("PASS Diamond / Pearl: party, trainer, bag and Pokedex at their own offsets; the place from their own map headers;"
              " their own GUIDE");
  }
  {
    // Diamond / Pearl's MAP (the diamond_field fixture: Diamond on Route 201, played headless, the field up): the
    // player's block live from sFieldSystem (Location 0x1C, PlayerAvatar 0x38, its MapObject 0x2C), indoors the door
    // they went in by, and the first-arrival flags that colour the towns.
    auto field=read_file_bytes((std::filesystem::path(argv[1]).parent_path().parent_path()/"diamond_field"/"mainram.bin").string());
    assert(field.size()==4*1024*1024);
    const auto word=[&](uint32_t at){uint32_t v;std::memcpy(&v,field.data()+(at-0x02000000),4);return v;};
    const auto put=[&](uint32_t at,uint32_t v){std::memcpy(field.data()+(at-0x02000000),&v,4);};
    ds_set_diamond(1);
    auto here=ds_read_companion(field.data(),field.size());
    assert(here.valid && here.map==342 && here.mapX==4 && here.mapY==26);
    assert(std::strcmp(ds_map_name(ds_map_section(here.mapX,here.mapY)),"Route 201")==0 && here.arrivals==0);
    // Live, not the save's: the MapObject moved a block west, the save's Location left where it was.
    const uint32_t fs=word(0x021C5A08),object=word(word(fs+0x38)+0x2C),x=word(object+0x64);
    put(object+0x64,x-32);
    here=ds_read_companion(field.data(),field.size());
    assert(here.mapX==3 && here.mapY==26);
    put(object+0x64,x);
    // Indoors (the player's house, header 414): the special spawn's block, Twinleaf Town.
    put(word(fs+0x1C),414);
    here=ds_read_companion(field.data(),field.size());
    assert(here.map==414 && here.mapX==3 && here.mapY==27 && std::strcmp(ds_map_name(ds_map_section(3,27)),"Twinleaf Town")==0);
    // First arrivals 0 (Twinleaf), 1 (Sandgem) and 7 (Jubilife): flag 0x9B0 on, after the 288 vars.
    const uint32_t flags=word(0x021C59C8)+0x214+0xD94+288*2;
    field[flags+0x9B0/8-0x02000000]=0x83;
    here=ds_read_companion(field.data(),field.size());
    assert(here.arrivals==((1u<<0)|(1u<<1)|(1u<<7)));
    ds_set_diamond(0);
    std::puts("PASS Diamond / Pearl MAP: the live block, indoors the door's, the first arrivals");
  }
  // Truncated/corrupt input must not become a valid companion snapshot.
  assert(!ds_read_companion(ram.data(),16).valid);
  auto invalid=ram;std::memset(invalid.data(),0,invalid.size());
  assert(!ds_read_companion(invalid.data(),invalid.size()).valid);
  // Time of day and Berry Pots (HG / SS).
  assert(std::strcmp(ds_day_period(DsGame::Johto,4),"MORNING")==0&&std::strcmp(ds_day_period(DsGame::Johto,18),"DAY")==0);
  assert(std::strcmp(ds_day_period(DsGame::Johto,3),"NIGHT")==0&&std::strcmp(ds_day_period(DsGame::Platinum,18),"EVENING")==0);
  assert(ds_berry_pot_text(DsBerryPot{})=="");
  assert(ds_berry_pot_text(DsBerryPot{149,3,200,0})=="GROWING, 3H 20M, DRY");
  assert(ds_berry_pot_text(DsBerryPot{149,5,45,0})=="READY, FALL IN 45M");
  std::puts("PASS time of day and Berry Pot lines");
  {
    // HeartFelt Gold: HeartGold's reader on its save with the bigger bag (the heartfelt_gold fixture: a new game played
    // headless). Its tables come from the cart; an empty set is enough for the save.
    std::ifstream f(std::filesystem::path(argv[1]).parent_path().parent_path()/"heartfelt_gold"/"mainram.bin",std::ios::binary);
    std::vector<uint8_t> o{std::istreambuf_iterator<char>(f),{}};
    assert(o.size()==4*1024*1024);
    assert(!ds_read_companion(o.data(),o.size(),DsGame::Johto).valid);  // HeartGold's 493 species: the party fails
    DsOrigin tables;tables.lastSpecies=dsHeartfeltLastSpecies;
    ds_set_heartfelt(&tables);
    auto t=ds_read_companion(o.data(),o.size(),DsGame::Johto);
    assert(t.valid && t.party.size()==6);
    const int species[]={155,750,25,937,445,6},levels[]={12,20,9,35,40,30};
    for(int i=0;i<6;++i)assert(t.party[i].species==species[i] && t.party[i].level==levels[i] && t.party[i].hp==t.party[i].maxHp);
    assert(t.party[2].heldItem==234);
    assert(t.money==3000 && t.map==64 && t.repelSteps==0 && !t.hasPots && t.dexValid && t.nationalDex);
    // Its Pokédex: 1534 species ids, the six given creatures caught and seen (two past 493), nothing else in the list.
    assert(t.dexSeen.size()==size_t(dsHeartfeltLastSpecies+1));
    for(int id:species)assert(t.dexSeen[id] && t.dexCaught[id]);
    // Its level-up table, made up: 41 moves a species id in the 1.0.15 build (Bulbasaur's list 164 bytes in), 34 in an
    // earlier one; each build's species 1 and 2 read whole, not the one before's tail.
    for(const size_t stride:{size_t(164),size_t(136)}){
      DsDexArt art;art.learnsets.assign(stride*1600,0);
      for(size_t id=0;id<1600;++id){art.learnsets[id*stride]=0xff;art.learnsets[id*stride+1]=0xff;}
      const auto put=[&](size_t id,int at,int move,int level){
        const size_t o=id*stride+size_t(at)*4;
        art.learnsets[o]=uint8_t(move);art.learnsets[o+1]=uint8_t(move>>8);art.learnsets[o+2]=uint8_t(level);art.learnsets[o+3]=0;
        art.learnsets[o+4]=0xff;art.learnsets[o+5]=0xff;
      };
      put(1,0,33,1);put(1,1,45,3);put(2,0,74,1);
      assert(ds_heartfelt_learnset_stride(art.learnsets)==int(stride));
      const auto one=ds_level_moves(art,DsGame::Johto,1),two=ds_level_moves(art,DsGame::Johto,2);
      assert(one.size()==2 && one[0].move==33 && one[1].level==3 && one[1].move==45);
      assert(two.size()==1 && two[0].move==74);
    }
    assert(ds_heartfelt_learnset_stride({})==136);
    assert(!t.dexSeen[1] && !t.dexCaught[154] && !t.dexCaught[751]);
    auto count=[&](int id){for(auto& i:t.bag)if(i.id==id)return i.count;return 0;};
    assert(count(17)==5 && count(4)==10 && count(155)==3 && count(79)==2 && count(328)==1 && count(450)==1 && count(420)==1);
    auto pocket=[&](int id){for(auto& i:t.bag)if(i.id==id)return i.pocket;return -1;};
    assert(pocket(79)==0 && pocket(450)==1 && pocket(328)==2 && pocket(17)==4 && pocket(155)==5 && pocket(4)==6);
    assert(ds_egg_icon(DsGame::Johto)==494);
    // BATTLE on HeartGold's battle structs (heartfelt_gold_trainer: the first gym leader's fight): the player's creature
    // and the foe's (id 570, past 493), its moves past retail's 467, and the leader's six.
    {
      const auto saved=battleRam;
      battleRam=read_file_bytes((std::filesystem::path(argv[1]).parent_path().parent_path()/"heartfelt_gold_trainer"/"mainram.bin").string());
      assert(battleRam.size()==4*1024*1024);
      const auto bsave=ds_read_companion(battleRam.data(),battleRam.size(),DsGame::Johto);
      pd_snapshot fight{};
      ds_read_battle_companion(pk_nds_field_game("IPKE",0),battle_read32,battleRam.data(),battleRam.size(),bsave,fight);
      assert(fight.valid && fight.inBattle && fight.isTrainer);
      const auto& mine=fight.battlers[PD_POS_PLAYER_LEFT];const auto& foe=fight.battlers[PD_POS_OPPONENT_LEFT];
      assert(mine.species==155 && mine.level==12 && mine.hp==32 && mine.maxHp==32 && mine.moves[0]==33 && mine.pp[3]==25);
      assert(foe.species==570 && foe.level==14 && foe.maxHp==45 && foe.moves[1]==817);
      assert(fight.foeCount==6 && fight.foes[0].species==570 && fight.foeActive==0);
      // Auto battles on HeartGold's field read: the battle is up and waits at the command menu (5), as the screen showed.
      const auto* heartGold=pk_nds_field_game("IPKE",0);
      assert(pk_nds_field_state(heartGold,battle_read32,nullptr,0)&PK_NDS_FIELD_BATTLE);
      assert(pk_nds_battle_command(heartGold,battle_read32)==pk_nds_battle_selecting(heartGold));
      battleRam=saved;
    }
    ds_set_heartfelt(nullptr);
    std::puts("PASS HeartFelt Gold's save: party past 493, its bigger bag, its shifted location");
    if(const char* path=std::getenv("PD_HEARTFELT_ROM")){
      std::ifstream cart(path,std::ios::binary);std::vector<uint8_t> rom{std::istreambuf_iterator<char>(cart),{}};
      assert(ds_heartfelt_cart(rom.data(),rom.size()) && !ds_origin_cart(rom.data(),rom.size()));
      DsOrigin c=ds_read_heartfelt(rom);
      assert(c.species[1]=="Bulbasaur" && c.species[544]=="Victini" && c.species[750]=="Sylveon" && c.species[937]=="Dragapult");
      assert(c.moves[33]=="Tackle" && c.items[234]=="Leftovers");
      assert((c.speciesTypes[750]==std::array<uint8_t,2>{9,9}) && (c.speciesTypes[937]==std::array<uint8_t,2>{16,7}));
      assert((c.moveMeta[33]==std::array<uint8_t,2>{0,40}) && c.iconPalettes.size()==1535);
      assert(c.chart[9*18+16]==8 && c.chart[16*18+9]==0 && c.chart[8*18+9]==8 && c.chart[0*18+7]==0 && c.chart[7*18+8]==4);
      ds_set_heartfelt(&c);
      auto icons=ds_party_icons(rom,DsGame::Johto);
      assert(icons.size()==size_t(dsHeartfeltLastSpecies+1));
      for(int id:{1,494,750,937,1534})assert(icons[id].size()==1024);
      assert(!std::strcmp(ds_species(750,DsGame::Johto),c.species[750].c_str()));
      // GUIDE's HERE from the cart: map header 9's set 111 by day, its own species (584 and 68 at 20% each, Lv79).
      assert(c.mapWild.size()==540 && c.wildSets.size()==147 && c.mapWild[9]==111);
      const auto day=ds_guide_here(DsGame::Johto,9,12,6);
      assert(day.count>=2 && day.entries[0].species==584 && day.entries[0].chance==20 && day.entries[0].low==79);
      assert(day.entries[1].species==68 && ds_guide_page_count(DsGame::Johto)==3 && !ds_guide_spots(DsGame::Johto,584).empty());
      // NEXT BOSS from its hg-engine trpoke: Falkner (20) opens with a Lv14 species 570, as a fight showed; Lance (244,
      // the count's top bit set, 33 bytes a mon) has six, his ace a Lv65 species 149.
      {
        DsCompanion s{};s.game=DsGame::Johto;s.eventFlags.assign(512,0);
        const auto rows=ds_guide_rows(s,GuidePage::NextBoss,false);
        assert(rows.size()>=7 && rows[0].title=="NEXT: LEADER FALKNER" && rows[1].detail=="Lv14");
        assert(rows[1].answer.rfind(std::string(ds_species(570,DsGame::Johto))+":",0)==0 && rows[6].detail=="Lv16");
        const auto lance=std::find_if(rows.begin(),rows.end(),[](const GuideRow& row){return row.title=="CHAMPION LANCE";});
        assert(lance!=rows.end() && rows.end()-lance>=7 && lance[6].detail=="Lv65");
        assert(lance[6].answer.rfind(std::string(ds_species(149,DsGame::Johto))+":",0)==0);
      }
      // DEX: national order over its ids (national 494 is id 544), sizes from the zukan to 493 and from the US text past
      // it (Sylveon 3'03" and 51.8 lbs), retail's fronts, the flat learnsets, evolutions.
      auto dex=ds_dex_art(rom,DsGame::Johto);
      assert(dex.details.size()==size_t(dsHeartfeltLastSpecies+1) && dex.regional.size()==1026);
      assert(dex.regional[493]==493 && dex.regional[494]==544 && dex.regional[1025]==dsHeartfeltLastNationalId);
      assert(dex.details[1].heightDm==7 && dex.details[1].weightHg==69 && dex.details[1].category=="Seed Pokémon");
      assert(dex.details[750].heightDm==10 && dex.details[750].weightHg==235 && dex.details[750].category.rfind("Intertwin",0)==0);
      assert(!dex.details[750].description.empty() && dex.details[750].stats[0]==95);
      for(int id:{1,750,937}){auto p=ds_dex_page(dex,DsGame::Johto,id);assert(p.side==80 && !p.sprite.empty() && !p.moves.empty());}
      const auto bulbasaur=ds_level_moves(dex,DsGame::Johto,1);
      assert(bulbasaur[0].level==1 && bulbasaur[0].move==33 && bulbasaur[1].move==45);
      assert(!ds_dex_evolutions(dex,1).empty() && ds_dex_evolutions(dex,1)[0].to==2);
      // Machines from hg-engine's code addons: Bulbasaur fits TM06 (Toxic) and TM22 (Solar Beam) and HM01 (Cut), not
      // TM01 (Focus Punch).
      {
        const auto machines=ds_dex_page(dex,DsGame::Johto,1).machines;
        const auto fits=[&](bool hm,int number,int move){
          return std::any_of(machines.begin(),machines.end(),[&](const DsDexMachine& m){return m.hm==hm && m.number==number && m.move==move;});
        };
        assert(fits(false,6,92) && fits(false,22,76) && fits(true,1,15) && !fits(false,1,264));
      }
      ds_set_heartfelt(nullptr);
      std::puts("PASS HeartFelt Gold's cart: names, types, moves, chart and icons");
    }
  }
  {
    // Origin HeartGold: HeartGold's reader on its grown save (the origin_heartgold fixture: a new game played headless,
    // OriginHeartGoldTest's values). The forms come from the cart; one is enough here.
    std::ifstream f(std::filesystem::path(argv[1]).parent_path().parent_path()/"origin_heartgold"/"mainram.bin",std::ios::binary);
    std::vector<uint8_t> o{std::istreambuf_iterator<char>(f),{}};
    assert(o.size()==4*1024*1024);
    assert(!ds_read_companion(o.data(),o.size(),DsGame::Johto).valid);  // HeartGold's offsets: no save there
    DsOrigin tables;tables.forms.push_back({6,1028,2});
    ds_set_origin(&tables);
    auto t=ds_read_companion(o.data(),o.size(),DsGame::Johto);
    assert(t.valid && t.party.size()==6);
    const int species[]={155,700,25,1028,445,887},levels[]={12,20,9,30,40,35},hp[]={32,73,28,92,139,117};
    for(int i=0;i<6;++i)assert(t.party[i].species==species[i] && t.party[i].level==levels[i] && t.party[i].hp==hp[i] && t.party[i].maxHp==hp[i]);
    assert(t.party[1].heldItem==234);
    assert((t.party[0].moves==std::array<int,4>{33,43,108,52}));
    assert(t.money==3000 && t.map==49 && t.repelSteps==0 && !t.hasPots);
    auto pocket=[&](int p){std::vector<std::pair<int,int>> v;for(auto& i:t.bag)if(i.pocket==p)v.push_back({i.id,i.count});return v;};
    assert((pocket(1)==std::vector<std::pair<int,int>>{{744,1},{450,1}}));
    assert((pocket(2)==std::vector<std::pair<int,int>>{{328,1}}));
    assert((pocket(3)==std::vector<std::pair<int,int>>{{137,1}}));
    assert((pocket(4)==std::vector<std::pair<int,int>>{{17,5},{780,1},{26,4}}));
    assert((pocket(5)==std::vector<std::pair<int,int>>{{155,3}}));
    assert((pocket(6)==std::vector<std::pair<int,int>>{{4,10},{1,1}}));
    assert((pocket(7)==std::vector<std::pair<int,int>>{{55,2}}));
    assert(t.dexValid && t.dexSeen.size()==1026 && t.seenCount==5 && t.caughtCount==5);
    for(int n:{25,155,445,700,887})assert(t.dexSeen[n] && t.dexCaught[n]);
    assert(ds_egg_icon(DsGame::Johto)==dsOriginEgg);
    {
      // Its own battle engine (OriginHeartGoldTest's origin_heartgold_battle / _trainer): the manager's objects.
      std::vector<uint8_t> cart(0x4000+0x2773C+4,0);std::memcpy(cart.data()+0x0C,"IPKJ",4);
      const uint32_t sig=0x021D11B0;std::memcpy(cart.data()+0x4000+0x2773C,&sig,4);
      const auto* origin=pk_nds_field_game_rom(cart.data(),uint32_t(cart.size()));
      assert(origin && origin->battleManagerPtr);
      const auto fixtures=std::filesystem::path(argv[1]).parent_path().parent_path();
      battleRam=read_file_bytes((fixtures/"origin_heartgold_battle"/"mainram.bin").string());
      pd_snapshot fight{};
      auto save=ds_read_companion(battleRam.data(),battleRam.size(),DsGame::Johto);
      assert(save.valid);
      ds_read_battle_companion(origin,battle_read32,battleRam.data(),battleRam.size(),save,fight);
      assert(fight.valid && fight.inBattle && !fight.isTrainer && fight.foeCount==0);
      const auto& me=fight.battlers[0];const auto& foe=fight.battlers[1];
      assert(me.species==887 && me.level==35 && me.hp==80 && me.maxHp==117 && me.type1==16 && me.type2==7);
      assert(me.moves[0]==372 && me.moves[1]==506 && me.moves[2]==97 && me.moves[3]==458);
      assert(me.stats[0]==83 && me.stats[1]==68 && me.stats[2]==112 && me.stats[3]==79 && me.stats[4]==74);
      assert(foe.species==16 && foe.level==50 && foe.type1==0 && foe.type2==2);
      {
        // Its buttons for ONE SCREEN's band: the fixture is mid-turn, so nothing waits; with a panel's handler in place, that
        // panel shows with the active slot's moves.
        auto word=[&](uint32_t a){uint32_t v;std::memcpy(&v,battleRam.data()+(a-0x02000000),4);return v;};
        auto put=[&](uint32_t a,uint32_t v){std::memcpy(battleRam.data()+(a-0x02000000),&v,4);};
        auto view=[&](bool own){return ds_read_battle(origin,battle_read32,pk_nds_field_state(origin,battle_read32,nullptr,0),own);};
        assert(view(true).panel==DsBattlePanel::Native);
        const uint32_t mgr=word(origin->battleManagerPtr);
        put(word(mgr+origin->offBattleUi)+origin->offUiHandler,0x0220368D);
        put(word(mgr+origin->offBattlePanels)+origin->offPanelFn,origin->commandsFn);
        auto v=view(true);
        assert(v.panel==DsBattlePanel::Actions && v.species==887 && !v.trainer && v.enabled(3) && v.personality);
        assert(v.moves[0]==372 && v.moves[1]==506 && v.moves[2]==97 && v.moves[3]==458 && v.pp[0]>0);
        put(word(mgr+origin->offBattlePanels)+origin->offPanelFn,origin->movesFn);
        assert(view(true).panel==DsBattlePanel::Moves);
        assert(view(false).panel==DsBattlePanel::Native);              // no names for its ids there
        put(word(mgr+origin->offBattlePanels)+origin->offPanelFn,0x0220270D);
        assert(view(true).panel==DsBattlePanel::Native);               // its party
      }
      battleRam=read_file_bytes((fixtures/"origin_heartgold_trainer"/"mainram.bin").string());
      save=ds_read_companion(battleRam.data(),battleRam.size(),DsGame::Johto);
      ds_read_battle_companion(origin,battle_read32,battleRam.data(),battleRam.size(),save,fight);
      assert(fight.valid && fight.isTrainer && fight.battlers[0].species==155 && fight.battlers[1].species==399);
      assert(fight.foeCount==1 && fight.foes[0].species==399 && fight.foeActive==0);
      std::puts("PASS Origin HeartGold's battles: its own engine's objects, a wild one and a trainer's team");
    }
    ds_set_origin(nullptr);
    assert(ds_egg_icon(DsGame::Johto)==494);
    {
      // Boundless Black 2 on Black 2's battle: a species past 649 and Fairy (its 18th type) only with its tables set.
      const auto fixtures=std::filesystem::path(argv[1]).parent_path().parent_path();
      battleRam=read_file_bytes((fixtures/"black2_wild"/"mainram.bin").string());
      const auto* black2=pk_nds_field_game("IREO",0);
      std::vector<uint8_t> cart(0x20,0);std::memcpy(cart.data(),"POKEMON B2",10);std::memcpy(cart.data()+0x0C,"IMWE",4);
      assert(pk_nds_field_game_rom(cart.data(),uint32_t(cart.size()))==black2);   // Android's way to the same table
      cart[0x1E]=1;assert(!pk_nds_field_game_rom(cart.data(),uint32_t(cart.size())));
      const auto save=ds_read_companion(battleRam.data(),battleRam.size(),DsGame::Black2);
      pd_snapshot fight{};
      ds_read_battle_companion(black2,battle_read32,battleRam.data(),battleRam.size(),save,fight);
      assert(save.valid && fight.valid && fight.battlers[1].species);
      const auto word=[&](uint32_t a){return battle_read32(a);};
      const uint32_t gs=word(black2->fieldSystemPtr),proc=word(word(gs+black2->offProcSys)+black2->offCurrentProc);
      const uint32_t foe=word(word(proc+black2->offProcWork)+0xe8)-0x02000000;
      battleRam[foe+0x0c]=700&255;battleRam[foe+0x0d]=700>>8;battleRam[foe+0xf8]=battleRam[foe+0xf9]=17;
      ds_read_battle_companion(black2,battle_read32,battleRam.data(),battleRam.size(),save,fight);
      assert(!fight.valid);
      DsOrigin b;b.lastSpecies=dsBoundlessLastSpecies;ds_set_boundless(&b);
      ds_read_battle_companion(black2,battle_read32,battleRam.data(),battleRam.size(),save,fight);
      assert(fight.valid && fight.battlers[1].species==700 && fight.battlers[1].type1==9);
      {
        // Forms: the foe's and the player's, by BTL_POKEPARAM's form byte; the player's still finds its party slot.
        const uint32_t mine=word(word(proc+black2->offProcWork)+0xcc)-0x02000000;
        const int own=battleRam[mine+0x0c]|battleRam[mine+0x0d]<<8,slot=battleRam[mine+0x19]%6;
        assert(own==save.party[slot].species);
        b.forms={{700,1301,2},{uint16_t(own),1302,1}};
        battleRam[foe+0x141]=2;battleRam[mine+0x141]=1;
        ds_read_battle_companion(black2,battle_read32,battleRam.data(),battleRam.size(),save,fight);
        assert(fight.valid && fight.battlers[1].species==1301 && fight.battlers[0].species==1302 && fight.party[slot].species==1302);
        battleRam[foe+0x141]=battleRam[mine+0x141]=0;
        // The party's own record: block B's form, over a slot the game keeps encrypted.
        const uint32_t backup=h32(battleRam.data()+h32(battleRam.data()+0x0209a338-0x02000000)+16-0x02000000);
        uint8_t* rec=battleRam.data()+h32(battleRam.data()+backup+52-0x02000000)+pd_ds_data::unova_partyOff+8-0x02000000;
        uint8_t blocks[128];std::memcpy(blocks,rec+8,128);
        const auto sum_of=[&]{uint16_t t=0;for(int i=0;i<128;i+=2)t=uint16_t(t+h16(blocks+i));return t;};
        const bool crypted=!(h16(rec+4)&2);
        if(crypted)hcrypt(blocks,128,h16(rec+6));
        assert(sum_of()==h16(rec+6));
        const char* order=pd_ds_data::orders[((h32(rec)>>13)&31)%24];
        blocks[32*(std::strchr(order,'B')-order)+24]|=1<<3;
        const uint16_t sum=sum_of();rec[6]=uint8_t(sum);rec[7]=uint8_t(sum>>8);
        if(crypted)hcrypt(blocks,128,sum);
        std::memcpy(rec+8,blocks,128);
        b.forms={{uint16_t(save.party[0].species),1303,1}};
        const auto formed=ds_read_companion(battleRam.data(),battleRam.size(),DsGame::Black2);
        assert(formed.valid && formed.party[0].species==1303 && formed.party[0].level==save.party[0].level);
      }
      ds_set_boundless(nullptr);
      std::puts("PASS Boundless Black 2's battles: Black 2's, with its added species and Fairy");
    }
    std::puts("PASS Origin HeartGold's save: party past 493 and a form's id, its bag's pockets, its wider Pokedex");
    // Its tables and art from the cart, when one is given (PD_ORIGIN_ROM; nothing of it is in the repo).
    if(const char* path=std::getenv("PD_ORIGIN_ROM")){
      std::ifstream cart(path,std::ios::binary);std::vector<uint8_t> rom{std::istreambuf_iterator<char>(cart),{}};
      assert(ds_origin_cart(rom.data(),rom.size()));
      DsOrigin cartTables=ds_read_origin(rom);
      assert(cartTables.species.size()>1025 && cartTables.species[1]=="Bulbasaur" && cartTables.species[700]=="Sylveon");
      assert(cartTables.species[887]=="Dragapult" && cartTables.species[1025]=="Pecharunt" && cartTables.items[780]=="Rash Mint");
      assert((cartTables.speciesTypes[700]==std::array<uint8_t,2>{9,9}) && (cartTables.speciesTypes[887]==std::array<uint8_t,2>{16,7}));
      assert(cartTables.moves[33]=="Tackle" && (cartTables.moveMeta[33]==std::array<uint8_t,2>{0,40}));
      assert((cartTables.moveMeta[52]==std::array<uint8_t,2>{10,40}) && cartTables.moves.size()>920);
      assert(cartTables.chart[9*18+16]==8 && cartTables.chart[16*18+9]==0 && cartTables.chart[8*18+9]==8 && cartTables.chart[7*18+8]==4);
      assert(cartTables.formSpecies(6,1)==1027 && cartTables.formSpecies(6,2)==1028 && cartTables.formSpecies(6,0)==6);
      assert(cartTables.baseSpecies(1028)==6);
      assert(cartTables.machines[0]==264 && cartTables.machines[93]==19 && cartTables.machines[100]==473 && cartTables.machines[137]==815);
      ds_set_origin(&cartTables);
      // GUIDE's HERE from the cart: map header 9's set 111 by day (Caterpie and Rattata first, Lv2), map 65's (a set
      // retail has none of), a page count of one, and where a species is found.
      assert(cartTables.mapWild.size()==540 && cartTables.wildSets.size()==149 && cartTables.mapWild[9]==111 && cartTables.mapWild[65]==89);
      const auto day=ds_guide_here(DsGame::Johto,9,12,6);
      assert(day.count>=2 && day.entries[0].method==0 && day.entries[0].species==10 && day.entries[1].species==19 && day.entries[0].low==2);
      assert(ds_guide_here(DsGame::Johto,65,12,6).count>0 && ds_guide_page_count(DsGame::Johto)==4);
      assert(!ds_guide_spots(DsGame::Johto,10).empty());
      // NEXT BOSS from its trpoke (28 bytes a mon): Kanto first by level, so Brock (253) leads with a Lv12 Geodude, as
      // a headless fight showed; Lance's Lv100 ace comes after the Elite Four, and RED (moved to 956) is in the list.
      {
        assert(cartTables.trainers.size()==1024);
        DsCompanion s{};s.game=DsGame::Johto;s.eventFlags.assign(512,0);
        const auto rows=ds_guide_rows(s,GuidePage::NextBoss,false);
        assert(rows.size()>=8 && rows[0].heading && rows[0].title=="NEXT: LEADER BROCK");
        assert(rows[1].detail=="Lv12" && rows[1].answer.rfind(std::string(ds_species(74,DsGame::Johto))+":",0)==0);
        std::vector<std::string> titles;for(const auto& row:rows)if(row.heading)titles.push_back(row.title);
        assert(titles.size()==22 && titles[1]=="LEADER MISTY" && titles.back()=="CHAMPION LANCE");
        assert(std::find(titles.begin(),titles.end(),"RED")!=titles.end());
      }
      // HERE's items from its events and scripts: map 9's item ball (its own script: item 494, flag 1395) and map 60's
      // hidden item (script 8000: item 17, flag 800, as retail's guide has it), listed under ITEMS where you stand.
      {
        const auto has=[&](int map,int item,int flag,bool hidden){
          return std::any_of(cartTables.fieldItems.begin(),cartTables.fieldItems.end(),[&](const DsOrigin::FieldItem& f){
            return f.map==map && f.item==item && f.flag==flag && f.qty==1 && f.hidden==hidden;});
        };
        assert(cartTables.fieldItems.size()>200 && has(9,494,1395,false) && has(60,17,800,true));
        DsCompanion s{};s.game=DsGame::Johto;s.eventFlags.assign(512,0);s.map=60;
        const auto rows=ds_guide_rows(s,GuidePage::Here,false);
        const auto items=std::find_if(rows.begin(),rows.end(),[](const GuideRow& row){return row.heading && row.title=="ITEMS";});
        assert(items!=rows.end() && std::any_of(items,rows.end(),[](const GuideRow& row){return row.title=="HIDDEN ITEM";}));
      }
      assert(!std::strcmp(ds_species(1028,DsGame::Johto),"Charizard") && !std::strcmp(ds_move(52,DsGame::Johto),"Ember"));
      assert(ds_species_type(700,0,DsGame::Johto)==9);
      auto icons=ds_party_icons(rom,DsGame::Johto);
      assert(int(icons.size())==dsOriginEgg+1);
      for(int id:{1,700,887,1025,1028,1440,dsOriginEgg})assert(icons[id].size()==1024);
      auto dex=ds_dex_art(rom,DsGame::Johto);
      assert(dex.details.size()==1026 && dex.details[700].category=="Intertwine Pokémon" && dex.details[700].heightDm==10 && dex.details[700].weightHg==235);
      assert(dex.regional.empty());
      auto page=ds_dex_page(dex,DsGame::Johto,700);
      assert(page.side==80 && !page.sprite.empty());
      assert(!ds_dex_page(dex,DsGame::Johto,1).moves.empty() && ds_dex_page(dex,DsGame::Johto,1).moves[0].level==1 && ds_dex_page(dex,DsGame::Johto,1).moves[0].move==33);
      assert(ds_dex_page(dex,DsGame::Johto,151).machines.size()==138);
      bool sylveon=false;for(auto& e:dex.evolutions)sylveon|=e.from==133 && e.to==700 && e.method==27 && e.param==9;
      assert(sylveon);
      // GUIDE's TIPS and WHERE IS from the cart: Sylveon's evolution (know a Fairy move) and the TMs lying around.
      {
        DsCompanion s{};s.game=DsGame::Johto;s.eventFlags.assign(512,0);
        const auto tips=ds_guide_rows(s,GuidePage::Tips,false),where=ds_guide_rows(s,GuidePage::WhereIs,false);
        std::printf("Origin cart: %zu evolutions, TIPS %zu rows, WHERE IS %zu rows\n",cartTables.evolutions.size(),tips.size(),where.size());
        assert(std::any_of(tips.begin(),tips.end(),[](const GuideRow& r){return r.hint=="Into Sylveon." && r.detail=="OTHER EVOLUTIONS";}));
        assert(std::any_of(where.begin(),where.end(),[](const GuideRow& r){return r.detail=="TMs AND HMs";}));
      }
      ds_set_origin(nullptr);
      std::puts("PASS Origin HeartGold's cart: names, types, chart, forms, machines, icons and DEX pages");
    }
    // Renegade Platinum's tables from its cart, when one is given (PD_RENEGADE_ROM; RenegadePlatinumTest's values).
    if(const char* path=std::getenv("PD_RENEGADE_ROM")){
      std::ifstream cart(path,std::ios::binary);std::vector<uint8_t> rom{std::istreambuf_iterator<char>(cart),{}};
      assert(ds_renegade_platinum(rom.data(),rom.size()));
      DsOrigin t=ds_read_renegade(rom);
      assert(!t.species.empty() && t.moves[32]=="Drill Run" && t.moves[66]=="Play Rough" && t.moves[33]=="Tackle");
      assert((t.speciesTypes[35]==std::array<uint8_t,2>{9,9}) && (t.speciesTypes[429]==std::array<uint8_t,2>{7,9}));
      assert((t.speciesTypes[330]==std::array<uint8_t,2>{6,16}) && (t.speciesTypes[387]==std::array<uint8_t,2>{12,12}));
      assert((t.moveMeta[33]==std::array<uint8_t,2>{0,40}) && (t.moveMeta[461]==std::array<uint8_t,2>{9,95}) && t.moveMeta[174][0]==7);
      assert((t.moveMeta[66]==std::array<uint8_t,2>{9,t.moveMeta[66][1]}));
      assert(t.chart[9*18+16]==8 && t.chart[16*18+9]==0 && t.chart[8*18+9]==8 && t.chart[9*18+8]==2);
      assert(t.chart[7*18+8]==4 && t.chart[17*18+8]==4 && t.chart[0*18+7]==0);
      assert(t.machines[56]==344 && t.machines[61]==405 && t.machines[82]==304 && t.machines[84]==295 && t.machines[87]==239);
      assert(t.machines[0]==264 && t.machines[92]==15);   // TM01 and HM01 as retail
      assert(t.iconPalettes.size()==0x21C);
      assert(t.mapWild.size()==593 && t.wildSets.size()==183 && t.mapWild[342]==140 && t.trainers.size()==1066);
      ds_set_renegade(&t);
      // GUIDE from the cart. HERE on Route 201 (map 342, set 140): by day its two Starly and Bidoof slots first (Lv4-5),
      // the day's Pidgey in slots 2 and 3; by night Hoothoot and Kricketot instead.
      const auto day=ds_guide_here(DsGame::Platinum,342,12,6);
      assert(day.count>=5 && day.entries[0].species==396 && day.entries[0].low==4 && day.entries[0].high==5 && day.entries[0].chance==30);
      assert(day.entries[1].species==399 && day.entries[2].species==16 && day.entries[2].chance==20);
      const auto night=ds_guide_here(DsGame::Platinum,342,22,6);
      assert(std::any_of(night.entries,night.entries+night.count,[](const DsGuideEncounter& e){return e.species==163;}));
      assert(ds_guide_page_count(DsGame::Platinum)==4 && !ds_guide_spots(DsGame::Platinum,396).empty());
      // NEXT BOSS: the leaders at retail's trainer ids with the hack's teams; Roark (246) has six, Lv15 and a Lv16 ace.
      {
        DsCompanion s{};s.game=DsGame::Platinum;s.eventFlags.assign(512,0);
        const auto rows=ds_guide_rows(s,GuidePage::NextBoss,false);
        assert(rows.size()>=8 && rows[0].heading && rows[0].title.rfind("NEXT: ",0)==0);
        assert(rows[1].detail=="Lv15" && rows[6].detail=="Lv16" && rows[7].heading);
      }
      // HERE's items from its events and scripts: map 3's hidden item (flag 891) and item ball (flag 1272), the flags
      // retail Platinum's guide data has for that place.
      {
        const auto* cart=ds_renegade();
        const auto has=[&](int map,int item,int flag,bool hidden){
          return std::any_of(cart->fieldItems.begin(),cart->fieldItems.end(),[&](const DsOrigin::FieldItem& f){
            return f.map==map && f.item==item && f.flag==flag && f.hidden==hidden;});
        };
        assert(cart->fieldItems.size()>500 && has(3,90,891,true) && has(3,17,1272,false) && has(411,111,931,true));
        DsCompanion s{};s.game=DsGame::Platinum;s.eventFlags.assign(512,0);s.map=3;
        const auto rows=ds_guide_rows(s,GuidePage::Here,false);
        const auto items=std::find_if(rows.begin(),rows.end(),[](const GuideRow& row){return row.heading && row.title=="ITEMS";});
        assert(items!=rows.end() && std::any_of(items,rows.end(),[](const GuideRow& row){return row.title=="HIDDEN ITEM";}));
      }
      assert(!std::strcmp(ds_move(66,DsGame::Platinum),"Play Rough") && ds_move_type(66,DsGame::Platinum)==9);
      assert(ds_species_type(35,0,DsGame::Platinum)==9 && ds_species_type(429,1,DsGame::Platinum)==9);
      assert(ds_party_icons(rom,DsGame::Platinum).size()>493);
      auto dex=ds_dex_art(rom,DsGame::Platinum);
      bool tm57=false;for(const auto& m:ds_dex_page(dex,DsGame::Platinum,151).machines)tm57|=!m.hm && m.number==57 && m.move==344;
      assert(tm57);
      // A wild battle in it (RenegadePlatinumTest's renegade_platinum_battle): TURTWIG against CLEFAIRY, Fairy here.
      battleRam=read_file_bytes((std::filesystem::path(argv[1]).parent_path().parent_path()/"renegade_platinum_battle"/"mainram.bin").string());
      assert(battleRam.size()==4*1024*1024);
      pd_snapshot fight{};
      const auto save=ds_read_companion(battleRam.data(),battleRam.size());
      ds_read_battle_companion(pk_nds_field_game("CPUE",1),battle_read32,battleRam.data(),battleRam.size(),save,fight);
      assert(fight.valid && fight.inBattle && !fight.isTrainer && !fight.isDouble);
      assert(fight.battlers[0].species==387 && fight.battlers[1].species==35 && fight.battlers[0].pp[0]==35);
      assert(ds_species_type(fight.battlers[1].species,0,DsGame::Platinum)==9);
      assert(!std::strcmp(ds_move(fight.battlers[0].moves[0],DsGame::Platinum),"Tackle"));
      {
        // GUIDE's TIPS and WHERE IS from the cart: its evolutions (trades turned into other ways) and its TMs, with moves.
        DsCompanion s{};s.game=DsGame::Platinum;s.eventFlags.assign(512,0);
        const auto tips=ds_guide_rows(s,GuidePage::Tips,false),where=ds_guide_rows(s,GuidePage::WhereIs,false);
        std::printf("Renegade cart: %zu evolutions, TIPS %zu rows, WHERE IS %zu rows\n",t.evolutions.size(),tips.size(),where.size());
        assert(t.evolutions.size()>100 && !tips.empty());
        assert(std::any_of(where.begin(),where.end(),[](const GuideRow& r){
          return r.detail=="TMs AND HMs" && r.title.rfind("TM",0)==0 && r.title.find(' ')!=std::string::npos;}));
      }
      ds_set_renegade(nullptr);
      assert(ds_species_type(35,0,DsGame::Platinum)!=9);
      std::puts("PASS Renegade Platinum's cart: names, Fairy types, moves, chart, machines, icon palettes and DEX machines");
    }
  }
#if PD_TEST_DSPERATE
  auto nds=std::make_unique<ds::NDS>();
  nds->bus.dma_write32(ds::Cpu::ARM9,0x02000000,0x12345678);
  assert(nds->bus.dma_read32(ds::Cpu::ARM9,0x02000000)==0x12345678);
  nds->io.set_buttons(1);assert(!(nds->io.keyinput&1));nds->io.set_buttons(0);assert(nds->io.keyinput&1);
#endif
  // The core the host runs (DSperate or melonDS), through the same interface the frontend uses.
  std::ifstream romFile(argv[2],std::ios::binary);std::vector<uint8_t> rom{std::istreambuf_iterator<char>(romFile),{}};
  auto boot=ds_core_create();std::string error;
  assert(boot->boot(argv[2],rom,error) && boot->start(error));
  // DSperate draws the cart's picture on its second frame, melonDS a few frames later: wait up to a second for it.
  for(int i=0;i<60 && boot->framebuffer(0)[96*256+128]!=0xff00fb00u;i++)boot->runFrame();
  assert(boot->framebuffer(0)[96*256+128]==0xff00fb00u);
  boot->write32(0x02010000,0x12345678);assert(boot->read32(0x02010000)==0x12345678);
  std::vector<uint8_t> state;assert(boot->saveState(state,error));
  boot->write32(0x02010000,0);
  assert(boot->loadState(state,true,error));
  assert(boot->read32(0x02010000)==0x12345678);
  assert(!boot->loadState(std::vector<uint8_t>(4),true,error));
  // CHEATS: an Action Replay DS 32-bit write (0XXXXXXX YYYYYYYY) lands each frame while it's on, and stops once cleared.
  if(boot->cheatsSupported()){
    boot->setCheats({{0x02010100u,0xCAFEF00Du}});
    boot->write32(0x02010100,0);
    for(int i=0;i<3;i++)boot->runFrame();
    assert(boot->read32(0x02010100)==0xCAFEF00Du);
    boot->setCheats({});
    boot->write32(0x02010100,0);
    for(int i=0;i<3;i++)boot->runFrame();
    assert(boot->read32(0x02010100)==0);
    std::printf("PASS Action Replay DS codes on %s\n",boot->name());
  }
  std::printf("PASS original DS diagnostic boot, video and state roundtrip on %s\n",boot->name());
}
