// GPL-3.0. Gen4Reader.kt and Gen5Reader.kt save layouts and party decoding.
#include "companion.h"
#include "data_gen.h"
#include "pk_nds_field.h"
#include "diamond_places.h"
extern "C" {
#include "pd_romart.h"
#include "pd_machines.h"
#include "pd_tables.h"
}
#include "map_art.h"
#include <cstring>
#include <algorithm>
// A language port's pointers (ds_set_port); 0 = the US cart's.
namespace { uint32_t portSave=0,portField=0; }
void ds_set_port(uint32_t saveData,uint32_t fieldSystem){portSave=saveData;portField=fieldSystem;}
namespace {
uint32_t port_save(uint32_t us){return portSave?portSave:us;}
uint32_t port_field(uint32_t us){return portField?portField:us;}
}

namespace {
uint16_t u16(const uint8_t* p) { return p[0] | uint16_t(p[1])<<8; }
uint32_t u32(const uint8_t* p) { return u16(p) | uint32_t(u16(p+2))<<16; }
void crypt(uint8_t* p, size_t n, uint32_t seed) {
  for(size_t i=0;i<n;i+=2) { seed=seed*0x41c64e6du+0x6073u; uint16_t v=u16(p+i)^(seed>>16); p[i]=v; p[i+1]=v>>8; }
}
bool checksum(const uint8_t* p, uint16_t expected) {
  uint16_t sum=0;for(int i=0;i<128;i+=2)sum+=u16(p+i);return sum==expected;
}
bool sane(const uint8_t* p) { return p[4]>=1 && p[4]<=100 && u16(p+8)>=1 && u16(p+8)<=999 && u16(p+6)<=u16(p+8); }
std::string text(const uint8_t* p, int n) {
  std::string out;
  for(int i=0;i<n;i++) { uint16_t v=u16(p+2*i);if(v==0xffff)break;
    for(auto c:pd_ds_data::chars)if(c.code==v){out+=c.text;break;}
  } return out;
}
template<size_t N> const char* name(const char* const (&a)[N],int i) { return i>=0 && size_t(i)<N && *a[i]?a[i]:"?"; }
std::string utf16_text(const uint8_t* p,int count){
  std::string out;
  for(int i=0;i<count;++i){
    const unsigned ch=u16(p+2*i);
    if(ch==0||ch==0xffff)break;
    if(ch<0x80)out+=char(ch);
    else if(ch<0x800){out+=char(0xc0|(ch>>6));out+=char(0x80|(ch&63));}
    else if(ch<0xd800||ch>0xdfff){out+=char(0xe0|(ch>>12));out+=char(0x80|((ch>>6)&63));out+=char(0x80|(ch&63));}
  }
  return out;
}
}
namespace {
const DsOrigin* originData=nullptr;
const DsOrigin* heartfeltData=nullptr;
// The tables a Johto cart brings of its own: Origin HeartGold's or HeartFelt Gold's.
const DsOrigin* origin_for(DsGame game){return game!=DsGame::Johto?nullptr:originData?originData:heartfeltData;}
// HeartGold / SoulSilver's SaveData and FieldSystem layout, or Origin HeartGold's grown one (Gen4Reader.kt's
// GEN4_ORIGIN_HEARTGOLD: the bag's TM pocket holds 151, and everything after the trainer's block moved).
// HeartFelt Gold keeps retail's pointers and the blocks before the bag; its bigger bag (245 items, 92 key items)
// moves the rest by 496 bytes (checked on a new game: the player's room, the event flags, the Pokédex's magic). Its
// Pokédex holds 1534 species ids: caught bits at +4, seen bits at +0x400 (checked on six given creatures, two past 493;
// it lists the National Dex alone, so the national flag is read off the magic). The repel counter and the Pokégear
// word sit past blocks whose growth nobody has checked: 0, not read.
struct JohtoLayout {
  uint32_t saveDataPtr,fieldSystemPtr,locationOff,pokedexOff,nationalOff,dexStride,dexCount,repelOff,flagsOff,wordOff;
  const int* pockets;
  size_t pocketCount;
};
constexpr int originPockets[]={165,50,151,12,40,64,24,30};
constexpr int heartfeltPockets[]={245,92,101,12,40,64,24,30};
constexpr uint32_t heartfeltShift=496;
JohtoLayout johto_layout(){
  using namespace pd_ds_data;
  if(originData)return {0x021D11B4,0x021D31F4,0x1324,0x13A8,0x367,0xC8,dsOriginLastNational,0x6A48+0x65,0xEAC+0x170*2,
                        0xBC84+4,originPockets,8};
  if(heartfeltData)return {johto_saveDataPtr,uint32_t(pg_fieldSystemPtr),johto_locationOff+heartfeltShift,
                           johto_pokedexOff+heartfeltShift,0,0x3FC,dsHeartfeltLastSpecies,0,
                           uint32_t(pg_flagsOff)+heartfeltShift,0,heartfeltPockets,8};
  return {port_save(johto_saveDataPtr),port_field(uint32_t(pg_fieldSystemPtr)),johto_locationOff,johto_pokedexOff,johto_nationalDexOff,64,493,
          johto_repelStepsOff,uint32_t(pg_flagsOff),uint32_t(pg_wordOff),johtoPockets,8};
}
}
void ds_set_origin(const DsOrigin* data){originData=data;}
const DsOrigin* ds_origin(){return originData;}
namespace { const DsOrigin* renegadeData=nullptr; }
void ds_set_renegade(const DsOrigin* data){renegadeData=data;}
const DsOrigin* ds_renegade(){return renegadeData;}
namespace { int diamondData=0; }
void ds_set_diamond(int which){diamondData=which;}
int ds_diamond(){return diamondData;}
bool ds_diamond_cart(const uint8_t* rom,size_t size){
  return size>=0x200 && (!std::memcmp(rom+0x0C,"ADAE",4) || !std::memcmp(rom+0x0C,"APAE",4)) && rom[0x1E]==5;
}
namespace { const DsOrigin* sacredData=nullptr; const DsOrigin* reduxData=nullptr; const DsOrigin* boundlessData=nullptr; const DsOrigin* unovaHackData=nullptr; }
void ds_set_unova_hack(const DsOrigin* data){unovaHackData=data;}
const DsOrigin* ds_unova_hack(){return unovaHackData;}
void ds_set_boundless(const DsOrigin* data){boundlessData=data;}
namespace { const DsOrigin* kalosData=nullptr; const char* kalosTitle=nullptr; int kalosEgg=722; }
void ds_set_kalos(const DsOrigin* data,const char* title,int eggIcon){kalosData=data;kalosTitle=title;kalosEgg=eggIcon;}
const DsOrigin* ds_kalos(){return kalosData;}
const char* ds_kalos_title(){return kalosTitle;}
bool ds_five_pockets(DsGame game){return ds_unova(game)||game==DsGame::Kalos;}
const DsOrigin* ds_boundless(){return boundlessData;}
const DsBoundlessBuild* ds_boundless_builds(size_t* count){
  // PokeDaisy 1.7.1's BoundlessBlack2.BUILDS: each build's ARM9 (stored again past retail's, at 0x1D0DA000 until v1.1.0
  // moved it), the tables its added code keeps in the unpacked ARM9 and the shift of its buffers (the dex block, the
  // flag banks) past v1.0's. The Definitive Edition over v1.0.9 is told apart by the CRC32 of its packed part only.
  static constexpr DsBoundlessBuild builds[]={
    {"1.0",0x1D0DA000,0x900A4,0xA36811EFu,0,0xADCB2,0xA3DD2,0},
    {"1.0.8",0x1D0DA000,0x900A4,0x5790C029u,0,0xADD26,0xA3E46,0x74},
    {"Definitive Edition 1.0.9",0x1D0DA000,0x93D90,0x4D66F901u,0x4000,0xADD26,0xA3E46,0x74},
    {"Overworld Encounters 1.0.9",0x1D0DA000,0x91564,0x15CCAF85u,0,0xADD26,0xA3E46,0x74},
    {"1.0.9",0x1D0DA000,0x902A4,0xE9603220u,0,0xADD26,0xA3E46,0x74},
    {"1.0.10",0x1D0DA000,0x910A4,0x11BBA091u,0,0xAE396,0xA3ED2,0x620},
    {"1.1.0",0x1D176000,0x920A4,0x33D61749u,0,0xAEAAA,0xA4462,0xD34},
    {"Definitive Edition 1.1.0",0x1D176000,0x96790,0x7685FF09u,0,0xAEAAA,0xA4462,0xD34},
  };
  if(count)*count=std::size(builds);
  return builds;
}
int ds_boundless_build(const uint8_t* rom,size_t size){
  // BoundlessBlack2.buildOf: its header (POKEMON B2, IMWE rev 0, the ARM9's place and size) and that ARM9's CRC32, so a
  // build whose code moved is never read with another's offsets.
  if(size<0x200 || std::memcmp(rom,"POKEMON B2",10) || std::memcmp(rom+0x0C,"IMWE",4) || rom[0x1E]!=0)return 0;
  const uint32_t arm9=u32(rom+0x20),arm9Size=u32(rom+0x2C);
  size_t count=0;
  const auto* builds=ds_boundless_builds(&count);
  for(size_t i=0;i<count;++i){
    const auto& b=builds[i];
    if(b.arm9Offset!=arm9 || b.arm9Size!=arm9Size || size<size_t(arm9)+arm9Size || b.crcFrom>=arm9Size)continue;
    if(pd_crc32(rom+arm9+b.crcFrom,arm9Size-b.crcFrom)==b.crc)return int(i)+1;
  }
  return 0;
}
void ds_set_redux(const DsOrigin* data){reduxData=data;}
const DsOrigin* ds_redux(){return reduxData;}
int ds_redux_cart(const uint8_t* rom,size_t size){
  // BlackRedux.kt's check: overlay 167's entry in the overlay table (moved to cart 0x9EE00) holds its RAM address.
  constexpr size_t sig=0x9EE00+167*32+4;
  if(size<sig+4 || rom[0x1E]!=0)return 0;
  if(!std::memcmp(rom+0x0C,"IREO",4) && u32(rom+sig)==0x02199740u)return 1;
  if(!std::memcmp(rom+0x0C,"IRDO",4) && u32(rom+sig)==0x02199780u)return 2;
  return 0;
}
namespace { bool moonBlack2=false; }
void ds_set_moon_black2(bool on){moonBlack2=on;}
bool ds_moon_black2(){return moonBlack2;}
bool ds_moon_black2_cart(const uint8_t* rom,size_t size){
  // Moon Black 2: Black 2's header (IREO rev 0) on a repacked file system: a 0x73540-byte ARM9, the ARM7 at 0x7A200
  // (retail's sits at 0x33A400). Retail's code and RAM; species, moves, items, trainers and wild sets of its own.
  return size>=0x200 && !std::memcmp(rom+0x0C,"IREO",4) && rom[0x1E]==0 && u32(rom+0x2C)==0x73540u && u32(rom+0x30)==0x7A200u;
}
bool ds_unova_hack_cart(const uint8_t* rom,size_t size){
  // A Black / White hack rebuilt on retail's file system (Blaze Black / Volt White): retail's code and rev 0, but its
  // header's game title padded with spaces where the retail carts have zeros (0x09, 0x0A).
  return size>=0x200 && (!std::memcmp(rom+0x0C,"IRBO",4) || !std::memcmp(rom+0x0C,"IRAO",4)) && rom[0x1E]==0 &&
         rom[0x09]==' ' && rom[0x0A]==' ';
}
void ds_set_sacred(const DsOrigin* data){sacredData=data;}
const DsOrigin* ds_sacred(){return sacredData;}
bool ds_sacred_cart(const uint8_t* rom,size_t size){
  return size>=0x200 && (!std::memcmp(rom+0x0C,"IPKE",4) || !std::memcmp(rom+0x0C,"IPGE",4)) && rom[0x1E]==0 &&
         u32(rom+0x2C)==0xBA148u && u32(rom+0x40)==0xE6A00u;
}
void ds_set_heartfelt(const DsOrigin* data){heartfeltData=data;}
const DsOrigin* ds_heartfelt(){return heartfeltData;}
bool ds_heartfelt_cart(const uint8_t* rom,size_t size){
  return size>=0x200 && !std::memcmp(rom+0x0C,"IPKE",4) && rom[0x1E]==0 && u32(rom+0x2C)==0x111EF8u;
}
namespace {
// The tables a cart brings of its own: Origin HeartGold's on Johto's reader, Renegade Platinum's on Platinum's,
// Sacred Gold's (names, types and moves only: retail's RAM and layout) on Johto's.
const DsOrigin* tables_for(DsGame game){
  if(game==DsGame::Kalos)return kalosData;
  if(game==DsGame::Platinum)return renegadeData;
  const DsOrigin* own=origin_for(game);
  if(own)return own;
  if(game==DsGame::Black||game==DsGame::White)return unovaHackData;  // Blaze Black / Volt White (ds_unova_hack_cart)
  return game==DsGame::Johto?sacredData:ds_unova_sequel(game)?(reduxData?reduxData:boundlessData):nullptr;
}
}
int DsOrigin::formSpecies(int id,int form) const{
  if(!form)return id;
  for(const auto& f:forms)if(f[0]==id&&f[2]==form)return f[1];
  return id;
}
int DsOrigin::baseSpecies(int id) const{
  if(id<=dsOriginLastNational && lastSpecies!=dsBoundlessLastSpecies)return id;  // Boundless Black 2's are below it too
  for(const auto& f:forms)if(f[1]==id)return f[0];
  return id;
}
bool ds_origin_cart(const uint8_t* rom,size_t size){
  constexpr size_t sig=0x4000+0x2773C;
  return size>=sig+4 && !std::memcmp(rom+0x0C,"IPKJ",4) && rom[0x1E]==0 && u32(rom+sig)==0x021D11B0u;
}
bool ds_unova(DsGame game){return game==DsGame::Black||game==DsGame::White||ds_unova_sequel(game);}
bool ds_unova_sequel(DsGame game){return game==DsGame::Black2||game==DsGame::White2;}
int ds_egg_icon(DsGame game){return game==DsGame::Kalos?kalosEgg:ds_unova(game)?650:game==DsGame::Johto&&originData?dsOriginEgg:pd_ds_data::iconEgg;}
const char* ds_canonical_sha1(const char* digest){
  using namespace pd_ds_data;
  // Decrypted dumps: the secure area differs, the rest of the file (every offset the
  // companion reads) is the retail layout. Listed per dump, so only ROMs somebody
  // has checked are accepted.
  if(!std::strcmp(digest,"1492557711d8cd46628fe3eeceae1dec52d33e70"))return heartGoldSha1;  // HeartGold (IPKE rev 0)
  if(!std::strcmp(digest,"d94d02ec44c8e2dfc9b744bb888cb64c49678dc2"))return black2Sha1;     // Black 2 (IREO rev 0)
  return digest;
}
bool ds_platinum_cart(const uint8_t* rom,size_t size){
  return size>=0x200 && !std::memcmp(rom+0x0C,"CPUE",4) && rom[0x1E]<=1;
}
bool ds_renegade_platinum(const uint8_t* rom,size_t size){
  return ds_platinum_cart(rom,size) && rom[0x1E]==1 && size>=0x221064 && u32(rom+0x221060)==0x021E9F81u;
}
std::string ds_cart_label(const uint8_t* rom,size_t size){
  if(size<0x200)return "an unknown cart";
  static const struct { const char* code; const char* name; } games[]={
    {"CPU","Platinum"},{"IPK","HeartGold"},{"IPG","SoulSilver"},{"ADA","Diamond"},{"APA","Pearl"},
    {"IRB","Black"},{"IRA","White"},{"IRE","Black 2"},{"IRD","White 2"}};
  static const struct { char letter; const char* name; } regions[]={
    {'E',"USA"},{'O',"USA / Europe"},{'P',"Europe"},{'F',"France"},{'D',"Germany"},{'S',"Spain"},{'I',"Italy"},
    {'J',"Japan"},{'K',"Korea"}};
  char code[5]={};std::memcpy(code,rom+0x0C,4);
  for(char& ch:code)if(ch && (ch<0x20||ch>0x7e))ch='?';
  std::string name;
  for(auto& g:games)if(!std::strncmp(code,g.code,3))name=g.name;
  if(name.empty())return std::string("a cart coded ")+code;
  if(ds_renegade_platinum(rom,size))return "Renegade Platinum";
  for(auto& r:regions)if(code[3]==r.letter){name+=std::string(" (")+r.name+")";break;}
  return name+" rev "+std::to_string(int(rom[0x1E]))+" ("+code+")";
}
DsGame ds_companion_game(const char* digest){
  using namespace pd_ds_data;
  if(!std::strcmp(digest,sha1))return DsGame::Platinum;
  if(!std::strcmp(digest,heartGoldSha1)||!std::strcmp(digest,soulSilverSha1))return DsGame::Johto;
  if(!std::strcmp(digest,blackSha1))return DsGame::Black;
  if(!std::strcmp(digest,whiteSha1))return DsGame::White;
  if(!std::strcmp(digest,black2Sha1))return DsGame::Black2;
  if(!std::strcmp(digest,white2Sha1))return DsGame::White2;
  return DsGame::Unsupported;
}
namespace {
bool decode_mon(const uint8_t* raw,size_t size,DsMon& mon,DsGame game) {
  const bool unova=ds_unova(game);
  const size_t record=unova?pd_ds_data::unova_monSize:pd_ds_data::monSize;
  if(size<record)return false;
  uint32_t pid=u32(raw);uint16_t flags=u16(raw+4),sum=u16(raw+6);
  uint8_t blocks[128];std::memcpy(blocks,raw+8,128);
  if(flags&2) { if(!checksum(blocks,sum))return false; }
  else { crypt(blocks,128,sum);if(!checksum(blocks,sum)){std::memcpy(blocks,raw+8,128);if(!checksum(blocks,sum))return false;} }
  const char* order=pd_ds_data::orders[((pid>>13)&31)%24];
  auto block=[&](char c){return blocks+32*(std::strchr(order,c)-order);};
  const uint8_t *a=block('A'),*b=block('B'),*c=block('C');
  const DsOrigin* origin=origin_for(game);
  const DsOrigin* boundless=ds_unova_sequel(game)&&!reduxData?boundlessData:nullptr;
  const int unovaLast=boundless?boundless->lastSpecies:649;
  int species=u16(a);if(species<1 || species>(unova?unovaLast:origin?origin->lastSpecies:493))return false;
  if(origin)species=origin->formSpecies(species,b[24]>>3);
  else if(boundless)species=boundless->formSpecies(species,b[24]>>3);
  uint8_t party[100];static_assert(pd_ds_data::monSize-pd_ds_data::boxSize==sizeof party);
  const size_t partySize=record-pd_ds_data::boxSize;
  std::memcpy(party,raw+pd_ds_data::boxSize,partySize);
  if(flags&1) { if(!sane(party))return false; }
  else {crypt(party,partySize,pid);if(!sane(party)){std::memcpy(party,raw+pd_ds_data::boxSize,partySize);if(!sane(party))return false;} }
  mon={};mon.species=species;mon.personality=pid;mon.level=party[4];mon.hp=u16(party+6);mon.maxHp=u16(party+8);
  mon.status=u32(party);mon.heldItem=u16(a+2);mon.experience=u32(a+8);mon.egg=(u32(b+16)>>30)&1;
  mon.gender=(b[24]&4)?0:(b[24]&2)?2:1;
  mon.nature=unova?b[25]:pid%25;
  mon.friendship=a[12]; // hatch counter for eggs, which the summary omits
  const uint32_t ivWord=u32(b+16);
  for(int i=0;i<6;++i){
    mon.stats[i]=u16(party+8+2*i);
    mon.ivs[i]=(ivWord>>(5*i))&31;
    mon.evs[i]=a[16+i];
  }
  mon.nickname=unova?utf16_text(c,11):text(c,11);
  if(mon.nickname.empty())mon.nickname=ds_species(species,game);
  for(int i=0;i<4;i++){mon.moves[i]=u16(b+2*i);mon.pp[i]=b[8+i];}return true;
}
struct Ram {
  const uint8_t* bytes;
  size_t size;
  const uint8_t* at(uint32_t a,size_t n) const {
    if(a<0x02000000 || a-0x02000000>size || n>size-(a-0x02000000))return nullptr;
    return bytes+a-0x02000000;
  }
  uint32_t word(uint32_t addr) const {
    const auto* p=at(addr,4);return p?u32(p):0;
  }
};

bool read_party(const Ram& ram,uint32_t addr,DsCompanion& out){
  using namespace pd_ds_data;
  const auto* head=ram.at(addr,8);
  if(!head||u32(head)>6||u32(head+4)>u32(head))return false;
  const size_t size=ds_unova(out.game)?unova_monSize:monSize;
  out.partyAddr=addr;
  for(uint32_t i=0;i<u32(head+4);++i){
    const auto* record=ram.at(addr+8+i*size,size);
    DsMon mon;
    if(!record||!decode_mon(record,size,mon,out.game))return false;
    out.party.push_back(std::move(mon));
  }
  return true;
}

bool read_bag(const Ram& ram,uint32_t addr,const int* capacities,size_t N,DsCompanion& out){
  size_t slot=0;
  for(size_t pocket=0;pocket<N;++pocket)
    for(int i=0;i<capacities[pocket];++i,++slot){
      const auto* p=ram.at(addr+slot*4,4);
      if(!p)return false;
      if(u16(p)&&u16(p+2))out.bag.push_back({u16(p),u16(p+2),int(pocket)});
    }
  return true;
}
template<size_t N> bool read_bag(const Ram& ram,uint32_t addr,const int (&capacities)[N],DsCompanion& out){
  return read_bag(ram,addr,capacities,N,out);
}

void read_dex(const Ram& ram,uint32_t address,DsCompanion& out,unsigned nationalOff,unsigned dexCount=0,unsigned dexStride=0){
  using namespace pd_ds_data;
  const bool unova=ds_unova(out.game);
  const unsigned count=unova?649:dexCount?dexCount:dexMax;
  const unsigned stride=unova?0x54:dexStride?dexStride:64, caughtBase=unova?8:dexCaughtBase;
  const auto* dex=ram.at(address,unova?caughtBase+5*stride:std::max<size_t>(dexSize,std::max(caughtBase+2*stride,nationalOff+1)));
  if(!dex||u32(dex)!=dexMagic)return;
  out.dexValid=true;
  out.nationalDex=!unova&&dex[nationalOff]!=0;
  out.dexSeen.resize(count+1);out.dexCaught.resize(count+1);
  for(unsigned n=1;n<=count;++n){
    const auto bit=[&](unsigned base){return (dex[base+(n-1)/8]>>((n-1)%8))&1;};
    bool caught=bit(caughtBase),seen=bit(caughtBase+stride);
    if(unova)seen=seen||caught||bit(caughtBase+2*stride)||bit(caughtBase+3*stride)||bit(caughtBase+4*stride);
    out.dexSeen[n]=seen;out.dexCaught[n]=seen&&caught;
    out.seenCount+=seen;out.caughtCount+=out.dexCaught[n];
  }
}

uint32_t unova_save(const Ram& ram,DsGame game){
  using namespace pd_ds_data;
  const uint32_t controlPtr=port_save(game==DsGame::Black?unova_saveControlPtr:
    game==DsGame::White?0x020a72b8:game==DsGame::Black2?0x0209a338:0x0209a378);
  const uint32_t control=ram.word(controlPtr);
  if(!ram.at(control,unova_offBackupSystem+4))return 0;
  const uint32_t backup=ram.word(control+unova_offBackupSystem);
  if(!ram.at(backup,unova_offImage+4))return 0;
  return ram.word(backup+unova_offImage);
}

// Boundless Black 2's reads past retail Black 2's (PokeDaisy 1.7.1's Gen5ExtraDex and Gen5FlagBank):
//  - its flags past the save's (Johto's arrival flags among them), kept in its code's own banks, put after the save's
//    in eventFlags (the gap between them stays clear);
//  - the species it added (710 .. 1085) in its own Pokédex block, "B2DEXEXT" then the save's five sets in the save's
//    order (caught, then the four seen), each dsBoundlessDexSetBytes long, bit n species id n;
//  - its Town Map's place for the zone (its own table, read from the cart: ds_read_boundless), and a word for the Town
//    Map's marks (each place's arrival flag or the flag that shows it), so the MAP draws them again when one changes.
constexpr size_t dsBoundlessDexSetBytes=0x9A;
void read_boundless(const Ram& ram,DsCompanion& out,const DsOrigin& b){
  size_t end=out.eventFlags.size();
  for(const auto& bank:b.flagBanks)end=std::max<size_t>(end,bank[1]/8+1);
  out.eventFlags.resize(end,0);
  for(const auto& bank:b.flagBanks){
    const size_t bytes=(bank[1]-bank[0])/8+1;
    if(const auto* bits=ram.at(bank[2],bytes))std::copy_n(bits,bytes,out.eventFlags.begin()+bank[0]/8);
  }
  if(out.dexValid && b.dexHeader){
    // Every species id has a bit, the added ones clear until its block is there (a new game before it saved).
    out.dexSeen.resize(dsBoundlessLastSpecies+1);out.dexCaught.resize(dsBoundlessLastSpecies+1);
    const auto* head=ram.at(b.dexHeader,8);
    const auto* sets=ram.at(b.dexData,5*dsBoundlessDexSetBytes);
    if(head && sets && !std::memcmp(head,"B2DEXEXT",8)){
      for(int species=dsBoundlessFirstNew;species<=dsBoundlessLastSpecies;++species){
        const auto bit=[&](size_t set){return (sets[set*dsBoundlessDexSetBytes+species/8]>>(species%8))&1;};
        const bool caught=bit(0),seen=caught||bit(1)||bit(2)||bit(3)||bit(4);
        out.dexSeen[species]=seen;out.dexCaught[species]=caught;
        out.seenCount+=seen;out.caughtCount+=caught;
      }
    }
  }
  out.mapX=out.mapY=-1;
  if(size_t(out.map)<b.townZones.size() && b.townZones[out.map]>=0 && size_t(b.townZones[out.map])<b.townPlaces.size()){
    const auto& p=b.townPlaces[b.townZones[out.map]];
    out.mapX=p[2]/8;out.mapY=p[3]/8;
  }
  uint64_t marks=1469598103934665603ull;
  for(const auto& p:b.townPlaces){
    const int flag=p[4]==4?(p[6]>=0 && p[6]<0xF000?p[6]:-1):(p[4]==0 || p[4]==3 || p[4]==5)?p[5]:-1;
    if(flag>=0)marks=(marks^uint64_t(ds_event_flag(out,unsigned(flag))?flag*2+1:flag*2))*1099511628211ull;
  }
  out.arrivals=marks;
}

DsCompanion read_other_companion(const Ram& ram,DsGame game){
  using namespace pd_ds_data;
  DsCompanion out;
  out.game=game;
  if(game==DsGame::Johto){
    const JohtoLayout lay=johto_layout();
    const uint32_t save=ram.word(lay.saveDataPtr);
    if(!ram.at(save,lay.locationOff+johto_bodyOff+4))return out;
    const uint32_t body=save+johto_bodyOff;
    const auto* trainer=ram.at(body+johto_trainerOff,johto_kantoBadgesOff+1);
    if(!trainer||!read_party(ram,body+johto_partyOff,out)||
       !read_bag(ram,body+johto_bagOff,lay.pockets,lay.pocketCount,out))return {};
    out.trainerId=u32(trainer+0x10);
    out.trainer=text(trainer,8);out.money=u32(trainer+20);
    out.badges=trainer[26]|(trainer[johto_kantoBadgesOff]<<8);out.playerGender=trainer[24];
    if(const auto* t=ram.at(body+johto_trainerOff+0x22,3)){out.playHours=t[0]|t[1]<<8;out.playMinutes=t[2];}
    out.map=ram.word(body+lay.locationOff);
    if(const auto* flags=ram.at(body+lay.flagsOff,gen4FlagBytes))
      out.eventFlags.assign(flags,flags+gen4FlagBytes);
    if(const auto* steps=lay.repelOff?ram.at(body+lay.repelOff,1):nullptr)out.repelSteps=*steps;
    if(lay.pokedexOff)read_dex(ram,body+lay.pokedexOff,out,lay.nationalOff,lay.dexCount,lay.dexStride);
    // SAVE_MISC_DATA follows the Pal Pad: 128 apricorn trees (4 bytes each), then the four 12-byte Berry Pots. Its
    // offset was checked on a SoulSilver save (the rival's name sits at +0x270, the 31 trees' first state at +0).
    // Origin HeartGold's grown save moved it, and no save of it has been checked: no pots there.
    constexpr uint32_t miscOff=8292,potsOff=0x200;
    out.hasPots=!origin_for(game)&&std::any_of(out.bag.begin(),out.bag.end(),[](const DsItem& i){return i.id==470;});
    if(const auto* pot=out.hasPots?ram.at(body+miscOff+potsOff,4*12):nullptr)
      for(int i=0;i<4;++i,pot+=12)
        if(pot[0]&&pot[1]>=1&&pot[1]<=5)
          out.pots[i]={pot[0]+148,pot[1],int(pot[2]|pot[3]<<8),std::min(100,int(pot[9]))};
    const uint32_t gear=lay.wordOff?ram.word(body+lay.wordOff):0;
    out.mapSkin=std::min(5u,(gear>>18)&127);out.mapUnlock=(gear>>27)&3;
    for(unsigned i=0;i<38;++i){
      const unsigned bit=pg_firstFlag+i;
      const auto* p=ram.at(body+lay.flagsOff+bit/8,1);
      if(p&&((*p>>(bit%8))&1))out.arrivals|=uint64_t(1)<<i;
    }
    const auto point=std::find_if(std::begin(pgWorld),std::end(pgWorld),[&](const auto& p){return p[0]==out.map;});
    const bool main=std::find(std::begin(pgHeaders),std::end(pgHeaders),out.map)!=std::end(pgHeaders);
    const uint32_t field=ram.word(lay.fieldSystemPtr), avatar=ram.word(field+pg_offPlayerAvatar);
    const uint32_t object=ram.word(avatar+pg_offAvatarMapObject);
    if(main&&ram.at(object,pg_offObjectZ+4)){
      out.mapX=ram.word(object+pg_offObjectX)/32;out.mapY=ram.word(object+pg_offObjectZ)/32+2;
    }else if(point!=std::end(pgWorld)){
      out.mapX=(*point)[1];out.mapY=(*point)[2]+2;
    }else{
      out.mapX=ram.word(body+lay.locationOff+pg_offSpecialSpawn+8)/32;
      out.mapY=ram.word(body+lay.locationOff+pg_offSpecialSpawn+12)/32+2;
    }
  }else if(ds_unova(game)){
    const uint32_t save=unova_save(ram,game);
    const bool sequel=ds_unova_sequel(game);
    if(!ram.at(save,sequel?0x26000:0x24000))return out;
    const auto* trainer=ram.at(save+unova_trainerOff,0x28);
    if(!trainer||!read_party(ram,save+unova_partyOff,out)||!read_bag(ram,save+unova_bagOff,unovaPockets,out))return {};
    out.trainerId=u32(trainer+0x14);
    out.trainer=utf16_text(trainer+4,8);out.money=ram.word(save+(sequel?0x21100:unova_moneyOff));
    out.badges=ram.word(save+(sequel?0x21104:unova_badgesOff))&255;
    out.playerGender=trainer[0x21];out.map=ram.word(save+unova_locationOff+4)&0xffff;
    out.playHours=trainer[0x24]|trainer[0x25]<<8;out.playMinutes=trainer[0x26];
    const char* code=game==DsGame::Black?"IRBO":game==DsGame::White?"IRAO":game==DsGame::Black2?"IREO":"IRDO";
    const auto* field=pk_nds_field_game(code,0);
    if(field){
      const uint32_t system=ram.word(port_field(field->fieldSystemPtr));
      if(ram.at(system,field->offGameData+4)){
        const uint32_t gd=ram.word(system+field->offGameData);
        if(ram.at(gd,field->offZone+2))out.map=u16(ram.at(gd+field->offZone,2));
      }
    }
    const auto* zones=sequel?sequelMapZones:unovaMapZones;
    const size_t zoneCount=sequel?std::size(sequelMapZones):std::size(unovaMapZones);
    if(size_t(out.map)<zoneCount&&zones[out.map]>=0){
      const auto* points=sequel?sequelMapPoints:unovaMapPoints;
      const auto& p=points[zones[out.map]];
      out.mapX=p[2]/8;out.mapY=p[3]/8;
    }
    // Gen5Reader's event-work layout (u16 vars followed by flags).
    const uint32_t flags=save+(sequel?sequel_flagsOff:unova_flagsOff);
    const size_t flagBytes=sequel?sequel_flagBytes:unova_flagBytes;
    if(const auto* bits=ram.at(flags,flagBytes))out.eventFlags.assign(bits,bits+flagBytes);
    const unsigned first=sequel?2469:2480;
    const auto flag=[&](unsigned n){
      const auto* p=ram.at(flags+n/8,1);
      return p&&((*p>>(n%8))&1);
    };
    for(unsigned i=0;i<62;++i)if(flag(first+i))out.arrivals|=uint64_t(1)<<i;
    if(sequel){
      if(flag(2463))out.arrivals|=uint64_t(1)<<62;
      if(flag(2464))out.arrivals|=uint64_t(1)<<63;
    }else if(std::any_of(out.bag.begin(),out.bag.end(),[](const DsItem& i){return i.id==574;})){
      out.arrivals|=uint64_t(1)<<62; // Liberty Pass
    }
    if(const auto* steps=ram.at(save+(sequel?0x2192d:unova_repelStepsOff),1))out.repelSteps=*steps;
    read_dex(ram,save+(sequel?0x21400:unova_pokedexOff),out,0);
    if(sequel && boundlessData && !reduxData)read_boundless(ram,out,*boundlessData);
  }else return out;
  out.valid=true;
  return out;
}
}

bool ds_decode_mon(const uint8_t* raw,size_t size,DsMon& mon,DsGame game){
  return decode_mon(raw,size,mon,game);
}
namespace {
// Diamond / Pearl (ds_set_diamond): the party, bag and trainer as Platinum's at their own offsets; the place from the
// header's section, put on the Town Map grid where that section has a cell (an indoor one's falls back on its exit).
DsCompanion read_diamond(const Ram& ram){
  constexpr uint32_t saveDataPtr=0x021C59C8,bodyOff=0x214,trainerOff=0x64,partyOff=0x90,bagOff=0x624,locationOff=0x1238;
  // The Pokédex: pokediamond's save chunk 7 (save_arrays.c; each chunk's size rounded up as SaveArray_sizeof does: the
  // field state at 0x1238 is 0xA0 bytes, so 0x12DC), its national flag Pokedex.unlockedNationalDex at 0x139.
  constexpr uint32_t pokedexOff=0x12DC,nationalDexOff=0x139;
  // SaveVarsFlags (pokediamond's save chunk 4, after the bag): 288 vars, then Platinum's 2912 flag bits.
  constexpr uint32_t varsFlagsOff=0xD94,numVars=288;
  DsCompanion out;
  const uint32_t save=ram.word(saveDataPtr);
  if(save<0x02000000 || save>=0x023e0000)return out;
  const uint32_t base=save+bodyOff;
  if(!read_party(ram,base+partyOff,out))return {};
  const auto* trainer=ram.at(base+trainerOff,32);if(!trainer)return {};
  out.trainerId=u32(trainer+0x10);
  out.trainer=text(trainer,8);out.money=u32(trainer+20);out.badges=trainer[26];out.playerGender=trainer[24];
  out.gameCleared=trainer[29]&1;
  if(const auto* t=ram.at(base+trainerOff+0x22,3)){out.playHours=t[0]|t[1]<<8;out.playMinutes=t[2];}
  if(!read_bag(ram,base+bagOff,pd_ds_data::pockets,out))return {};
  read_dex(ram,base+pokedexOff,out,nationalDexOff);
  if(const auto* bits=ram.at(base+varsFlagsOff+numVars*2,pd_ds_data::gen4FlagBytes))
    out.eventFlags.assign(bits,bits+pd_ds_data::gen4FlagBytes);
  // The Town Map (pokediamond's TownMap_Init, ARM9 0x0205F7A0): the player's own block while the map they're on is on
  // the main matrix, else the special spawn's (LocalFieldData + 0x50, the door they went in by). Live from sFieldSystem
  // (0x021C5A08): its Location at 0x1C and PlayerAvatar at 0x38 (Platinum's 0x3C), the avatar's MapObject at 0x2C
  // (Platinum's 0x30), its x / z at Platinum's 0x64 / 0x6C (checked headless on Route 201 and at home: diamond_field).
  // The main matrix, its blocks' places and the fly locations are Platinum's (gen_gen4_tables.py diamond checks them).
  if(ram.at(base+locationOff,16)){
    out.map=ram.word(base+locationOff);
    uint32_t header=out.map,x=ram.word(base+locationOff+8),z=ram.word(base+locationOff+12);
    const uint32_t field=ram.word(0x021C5A08);
    if(ram.at(field,0x40)){
      const uint32_t location=ram.word(field+0x1C),avatar=ram.word(field+0x38);
      const uint32_t object=ram.at(avatar,0x30)?ram.word(avatar+0x2C):0;
      if(ram.at(location,4) && ram.at(object,0x70)){
        header=ram.word(location);x=ram.word(object+pd_ds_data::map_offObjectX);z=ram.word(object+pd_ds_data::map_offObjectZ);
        out.map=header;
      }
    }
    if(std::find(std::begin(pd_ds_data::mainHeaders),std::end(pd_ds_data::mainHeaders),int(header))==std::end(pd_ds_data::mainHeaders)){
      x=ram.word(base+locationOff+pd_ds_data::map_offExitLocation+8);z=ram.word(base+locationOff+pd_ds_data::map_offExitLocation+12);
    }
    if(x/32<30 && z/32<30){out.mapX=int(x/32);out.mapY=int(z/32);}
  }
  // The first-arrival flags that colour the towns: 0x9B0 on (pokediamond's sub_0205F2E4), Platinum's.
  const uint32_t flags=base+varsFlagsOff+numVars*2;
  for(unsigned i=0;i<56;i++){
    const unsigned bit=pd_ds_data::map_firstArrivalFlag+i;
    const auto* p=ram.at(flags+bit/8,1);
    if(p && ((*p>>(bit%8))&1))out.arrivals|=uint64_t(1)<<i;
  }
  out.valid=true;return out;
}
}
DsCompanion ds_read_companion(const uint8_t* ram,size_t size,DsGame game) {
  const Ram memory{ram,size};
  if(game!=DsGame::Platinum)return read_other_companion(memory,game);
  DsCompanion out;
  auto at=[&](uint32_t a,size_t n){return memory.at(a,n);};
  if(diamondData)return read_diamond(memory);
  const uint8_t* ptr=at(port_save(pd_ds_data::saveDataPtr),4);if(!ptr)return out;
  uint32_t base=u32(ptr);if(base<0x02000000 || base>=0x023e0000)return out;base+=pd_ds_data::bodyOff;
  if(!read_party(memory,base+pd_ds_data::partyOff,out))return {};
  auto trainer=at(base+pd_ds_data::trainerOff,28);if(!trainer)return {};out.trainerId=u32(trainer+0x10);out.trainer=text(trainer,8);out.money=u32(trainer+20);out.badges=trainer[26];
  if(const auto* t=at(base+pd_ds_data::trainerOff+0x22,3)){out.playHours=t[0]|t[1]<<8;out.playMinutes=t[2];}
  auto loc=at(base+pd_ds_data::locationOff,4);if(loc)out.map=u32(loc);
  if(!read_bag(memory,base+pd_ds_data::bagOff,pd_ds_data::pockets,out))return {};
  if(const auto* steps=at(base+pd_ds_data::repelStepsOff,1))out.repelSteps=*steps;
  read_dex(memory,base+pd_ds_data::pokedexOff,out,pd_ds_data::nationalDexOff);
  out.playerGender=trainer[24];
  auto read=[&](uint32_t addr)->uint32_t{auto p=at(addr,4);return p?u32(p):0;};
  uint32_t fs=read(port_field(pd_ds_data::fieldSystemPtr)),header=out.map;
  uint32_t x=read(base+pd_ds_data::locationOff+8),z=read(base+pd_ds_data::locationOff+12);
  if(at(fs,4)){
    uint32_t location=read(fs+pd_ds_data::map_offLocation),avatar=read(fs+pd_ds_data::map_offPlayerAvatar);
    uint32_t obj=at(avatar,4)?read(avatar+pd_ds_data::map_offAvatarMapObject):0;
    if(at(location,4) && at(obj,4)){header=read(location);x=read(obj+pd_ds_data::map_offObjectX);z=read(obj+pd_ds_data::map_offObjectZ);out.map=header;}
  }
  if(std::find(std::begin(pd_ds_data::mainHeaders),std::end(pd_ds_data::mainHeaders),int(header))==std::end(pd_ds_data::mainHeaders)){
    x=read(base+pd_ds_data::locationOff+pd_ds_data::map_offExitLocation+8);z=read(base+pd_ds_data::locationOff+pd_ds_data::map_offExitLocation+12);
  }
  if(x/32<30 && z/32<30){out.mapX=x/32;out.mapY=z/32;}
  uint32_t flags=base+pd_ds_data::map_varsOff+pd_ds_data::map_numVars*2;
  if(const auto* bits=at(flags,pd_ds_data::gen4FlagBytes))
    out.eventFlags.assign(bits,bits+pd_ds_data::gen4FlagBytes);
  for(unsigned i=0;i<56;i++){unsigned bit=pd_ds_data::map_firstArrivalFlag+i;auto p=at(flags+bit/8,1);if(p && ((*p>>(bit%8))&1))out.arrivals|=uint64_t(1)<<i;}
  out.valid=true;return out;
}
const char* ds_day_period(DsGame game,int hour){
  if(ds_unova(game)||hour<0)return nullptr;
  hour%=24;
  if(hour>=4&&hour<10)return "MORNING";
  if(game==DsGame::Platinum&&hour>=17&&hour<20)return "EVENING";
  if(hour>=10&&hour<20)return "DAY";
  return "NIGHT";
}
std::string ds_berry_pot_text(const DsBerryPot& pot){
  static const char* const STAGE[]={"","PLANTED","SPROUTED","GROWING","BLOOMING","READY"};
  if(!pot.item||pot.stage<1||pot.stage>5)return "";
  std::string t=STAGE[pot.stage];
  const int m=std::max(0,pot.minutes);
  t+=pot.stage==5?", FALL IN ":", ";
  t+=m>=60?std::to_string(m/60)+"H "+std::to_string(m%60)+"M":std::to_string(m)+"M";
  if(pot.moisture==0&&pot.stage<5)t+=", DRY";
  return t;
}
bool ds_event_flag(const DsCompanion& s,unsigned flag){
  return flag>0 && flag/8<s.eventFlags.size() && (s.eventFlags[flag/8]&(1u<<(flag%8)));
}
int ds_unova_month(const uint8_t* ram,size_t size,DsGame game){
  if(!ds_unova(game))return 0;
  const Ram memory{ram,size};
  const auto save=unova_save(memory,game);
  // GuideGen5's GEN5_VAR_MONTH is variable 1 in the save's u16 event-work array.
  const auto vars=ds_unova_sequel(game)?pd_ds_data::sequel_varsOff:pd_ds_data::unova_varsOff;
  const auto* month=memory.at(save+vars+2,2);
  return month?u16(month):0;
}
namespace {
const char* cart_name(const std::vector<std::string>& names,int id){
  return id>0 && size_t(id)<names.size() && !names[id].empty()?names[id].c_str():"?";
}
}
const char* ds_species(int id,DsGame game){
  if(const auto* o=tables_for(game))return cart_name(o->species,o->baseSpecies(id));
  return ds_unova(game)?name(pd_ds_data::unovaSpecies,id):name(pd_ds_data::species,id);
}
int ds_base_species(int id,DsGame game){const auto* o=tables_for(game);return o?o->baseSpecies(id):id;}
const char* ds_move(int id,DsGame game){
  if(const auto* o=tables_for(game))return cart_name(o->moves,id);
  return ds_unova(game)?name(pd_ds_data::unovaMoves,id):name(pd_ds_data::moves,id);
}
const char* ds_item(int id,DsGame game){
  using namespace pd_ds_data;
  if(const auto* o=tables_for(game))return cart_name(o->items,id);
  if(game==DsGame::Johto)return name(johtoItems,id);
  if(ds_unova_sequel(game)&&id>=0&&size_t(id)<std::size(sequelItems)&&*sequelItems[id])return sequelItems[id];
  return ds_unova(game)?name(unovaItems,id):name(items,id);
}
const char* ds_place(int id,DsGame game){
  using namespace pd_ds_data;
  if(game==DsGame::Johto)return name(johtoPlaces,id);
  if(ds_unova_sequel(game) && boundlessData && !reduxData){  // Boundless Black 2: its zones' places, from its cart
    const unsigned place=size_t(id)<boundlessData->zonePlaces.size()?boundlessData->zonePlaces[id]:0xFFFF;
    return place<boundlessData->places.size() && !boundlessData->places[place].empty()?boundlessData->places[place].c_str():"?";
  }
  if(ds_unova_sequel(game))return name(sequelPlaces,id);
  if(game==DsGame::Platinum && diamondData){  // Diamond / Pearl: their own headers' sections
    const char* place=size_t(id)<std::size(dsDiamondHeaderPlaces)?ds_map_name(dsDiamondHeaderPlaces[id]):"";
    return *place?place:"?";
  }
  return ds_unova(game)?name(unovaPlaces,id):name(places,id);
}

const char* ds_nature(int id){return name(pd_ds_data::natures,id);}
const char* ds_status(const DsMon& m){
  if(m.hp==0)return "FAINTED";
  if(m.status&7)return "SLEEP";
  if(m.status&0x88)return "POISON";
  if(m.status&0x10)return "BURN";
  if(m.status&0x20)return "FREEZE";
  if(m.status&0x40)return "PARALYSIS";
  return "OK";
}

bool ds_retail_moves(DsGame game){return game!=DsGame::Unsupported && !tables_for(game) && !(game==DsGame::Johto && ds_heartfelt());}
int ds_move_type(int id,DsGame game){
  using namespace pd_ds_data;
  if(const auto* o=tables_for(game))return id>0&&size_t(id)<o->moveMeta.size()?o->moveMeta[id][0]:-1;
  if(ds_unova(game))return id>0&&size_t(id)<std::size(unovaTypes)?unovaTypes[id]:-1;
  return id>0&&size_t(id)<std::size(moveMeta)?moveMeta[id][0]:-1;
}
int ds_move_power(int id,DsGame game){
  using namespace pd_ds_data;
  if(const auto* o=tables_for(game))return id>0&&size_t(id)<o->moveMeta.size()?o->moveMeta[id][1]:0;
  if(ds_unova(game))return id>0 && size_t(id)<std::size(unovaPower)?unovaPower[id]:0;
  return id>0 && size_t(id)<std::size(moveMeta)?moveMeta[id][1]:0;
}
int ds_move_kind(int id,DsGame game){
  if(id<=0)return -1;
  if(const auto* o=tables_for(game))return size_t(id)<o->moveKinds.size() && o->moveKinds[id]<=2?o->moveKinds[id]:-1;
  int accuracy,pp,kind;
  return ds_retail_moves(game) && pd_ds_move_facts(ds_unova(game),id,&accuracy,&pp,&kind)?kind:-1;
}
int ds_species_type(int id,int slot,DsGame game){
  using namespace pd_ds_data;
  if(id<1||slot<0||slot>1)return -1;
  if(const auto* o=tables_for(game))return size_t(id)<o->speciesTypes.size()?o->speciesTypes[id][slot]:-1;
  if(ds_unova(game))return size_t(id)<std::size(unovaSpeciesTypes)?unovaSpeciesTypes[id][slot]:-1;
  return size_t(id)<std::size(speciesTypes)?speciesTypes[id][slot]:-1;
}

DsRepelResult ds_use_repel(const uint8_t* bytes,size_t size,DsGame game,int item,
                         void (*write8)(uint32_t,uint8_t)){
  using namespace pd_ds_data;
  using R=DsRepelResult;
  const int steps=item==79?100:item==76?200:item==77?250:0;
  if(!steps||!write8||game==DsGame::Unsupported)return R::NotAvailable;
  const Ram ram{bytes,size};
  uint32_t bag=0,counter=0;
  int slots=0;
  if(ds_unova(game)){
    const uint32_t save=unova_save(ram,game);
    if(!ram.at(save,ds_unova_sequel(game)?0x26000:0x24000))return R::NotAvailable;
    bag=save+unova_bagOff;counter=save+(ds_unova_sequel(game)?0x2192d:unova_repelStepsOff);
    slots=unovaPockets[0];
  }else{
    const bool johto=game==DsGame::Johto;
    const JohtoLayout lay=johto_layout();
    const uint32_t save=ram.word(johto?lay.saveDataPtr:port_save(saveDataPtr));
    if(save<0x02000000||save>=0x023e0000)return R::NotAvailable;
    const uint32_t body=save+(johto?johto_bodyOff:bodyOff);
    if(johto && !lay.repelOff)return R::NotAvailable;  // HeartFelt Gold: its repel counter isn't mapped
    bag=body+(johto?johto_bagOff:bagOff);counter=body+(johto?lay.repelOff:repelStepsOff);
    slots=johto?lay.pockets[0]:pockets[0];
  }
  const auto* items=ram.at(bag,slots*4);
  const auto* active=ram.at(counter,1);
  if(!items||!active)return R::NotAvailable;
  if(*active)return R::StillActive;
  // Validate both ranges before touching RAM, then complete the update between emulation frames.
  for(int i=0;i<slots;++i){
    if(u16(items+i*4)!=item||!u16(items+i*4+2))continue;
    const unsigned left=u16(items+i*4+2)-1;
    if(left){
      write8(bag+i*4+2,left&255);
      write8(bag+i*4+3,left>>8);
    }else{
      for(int j=i*4;j<(slots-1)*4;++j)write8(bag+j,items[j+4]);
      for(int j=(slots-1)*4;j<slots*4;++j)write8(bag+j,0);
    }
    write8(counter,steps);
    return R::Used;
  }
  return R::NoneLeft;
}

// BAG USE of a healing item (companion.h; the Android app's Gen4ItemUse.kt, the same table and the same checks).
namespace {
struct DsHeal { int hp=0,cures=0,revive=0,pp=0; bool allMoves=false; };
constexpr int HEAL_FULL=-1,HEAL_QUARTER=-4,REVIVE_HALF=-2;
constexpr int SLP=0x07,PSN=0x88,BRN=0x10,FRZ=0x20,PAR=0x40,ALL_STATUS=0xFF;
// pret pokeplatinum's item data: the same ids in Platinum, HeartGold and SoulSilver.
const DsHeal* heal_for(int item){
  static const struct { int id; DsHeal heal; } table[]={
    {17,{20}},{18,{0,PSN}},{19,{0,BRN}},{20,{0,FRZ}},{21,{0,SLP}},{22,{0,PAR}},{23,{HEAL_FULL,ALL_STATUS}},
    {24,{HEAL_FULL}},{25,{200}},{26,{50}},{27,{0,ALL_STATUS}},{28,{0,0,REVIVE_HALF}},{29,{0,0,HEAL_FULL}},
    {30,{50}},{31,{60}},{32,{80}},{33,{100}},{34,{50}},{35,{200}},{36,{0,ALL_STATUS}},{37,{0,0,HEAL_FULL}},
    {38,{0,0,0,10}},{39,{0,0,0,HEAL_FULL}},{40,{0,0,0,10,true}},{41,{0,0,0,HEAL_FULL,true}},{42,{0,ALL_STATUS}},
    {43,{20}},{54,{0,ALL_STATUS}},{149,{0,PAR}},{150,{0,SLP}},{151,{0,PSN}},{152,{0,BRN}},{153,{0,FRZ}},
    {154,{0,0,0,10}},{155,{10}},{157,{0,ALL_STATUS}},{158,{HEAL_QUARTER}},
  };
  for(const auto& t:table)if(t.id==item)return &t.heal;
  return nullptr;
}
// One party record, open: blocks and party fields as plaintext, and whether the game held each so.
struct HealRecord {
  uint8_t raw[pd_ds_data::monSize];
  uint8_t blocks[128],party[100];
  bool blocksPlain=false,partyPlain=false;
  size_t size=pd_ds_data::monSize; // Gen 5's record is shorter (unova_monSize): the party fields' tail
  uint32_t pid=0;
  size_t partySize() const {return size-pd_ds_data::boxSize;}
  uint8_t* block(char c){const char* o=pd_ds_data::orders[((pid>>13)&31)%24];return blocks+32*(std::strchr(o,c)-o);}
  int hp() const {return u16(party+6);}
  int maxHp() const {return u16(party+8);}
  int status() const {return int(u32(party));}
  void set_hp(int v){party[6]=uint8_t(v);party[7]=uint8_t(v>>8);}
  void set_status(int v){party[0]=uint8_t(v);party[1]=uint8_t(v>>8);party[2]=uint8_t(v>>16);party[3]=uint8_t(v>>24);}
  int move(int i){return u16(block('B')+2*i);}
  int pp(int i){return block('B')[8+i];}
  int ups(int i){return block('B')[12+i];}
  bool egg(){return (u32(block('B')+16)>>30)&1;}
  bool decode(const uint8_t* r){
    using namespace pd_ds_data;
    std::memcpy(raw,r,size);
    pid=u32(r);const uint16_t flags=u16(r+4),sum=u16(r+6);
    std::memcpy(blocks,r+8,128);
    blocksPlain=flags&2;
    if(!blocksPlain){crypt(blocks,128,sum);if(!checksum(blocks,sum)){std::memcpy(blocks,r+8,128);blocksPlain=true;}}
    if(!checksum(blocks,sum))return false;
    if(!u16(block('A')))return false;
    std::memcpy(party,r+boxSize,partySize());
    partyPlain=flags&1;
    if(!partyPlain){crypt(party,partySize(),pid);if(!sane(party)){std::memcpy(party,r+boxSize,partySize());partyPlain=true;}}
    return sane(party);
  }
  void encode(uint8_t* out){
    using namespace pd_ds_data;
    std::memcpy(out,raw,size);
    uint16_t sum=0;for(int i=0;i<128;i+=2)sum=uint16_t(sum+u16(blocks+i));
    out[6]=uint8_t(sum);out[7]=uint8_t(sum>>8);
    std::memcpy(out+8,blocks,128);if(!blocksPlain)crypt(out+8,128,sum);
    std::memcpy(out+boxSize,party,partySize());if(!partyPlain)crypt(out+boxSize,partySize(),pid);
  }
};
int max_pp(HealRecord& r,int i,const std::vector<uint8_t>& movePp){
  const int m=r.move(i);const int base=m>0&&size_t(m)<movePp.size()?movePp[m]:0;
  return base+base*r.ups(i)/5;
}
bool heal_helps(const DsHeal& h,HealRecord& r,int move,const std::vector<uint8_t>& movePp){
  if(r.egg())return false;
  if(r.hp()==0)return h.revive!=0;
  if(h.revive)return false;
  if(h.hp && r.hp()<r.maxHp())return true;
  if(h.cures && (r.status()&h.cures))return true;
  if(h.pp)for(int i=h.allMoves?0:move;i<=(h.allMoves?3:move);++i){
    const int full=max_pp(r,i,movePp);
    if(r.move(i) && full>0 && r.pp(i)<full)return true;
  }
  return false;
}
void heal_apply(const DsHeal& h,HealRecord& r,int move,const std::vector<uint8_t>& movePp){
  if(r.hp()==0){r.set_hp(h.revive==HEAL_FULL?r.maxHp():std::max(1,r.maxHp()/2));r.set_status(0);return;}
  if(h.hp){
    const int amount=h.hp==HEAL_FULL?r.maxHp():h.hp==HEAL_QUARTER?std::max(1,r.maxHp()/4):h.hp;
    r.set_hp(std::min(r.maxHp(),r.hp()+amount));
  }
  if(h.cures)r.set_status(r.status()&~h.cures);
  if(h.pp)for(int i=h.allMoves?0:move;i<=(h.allMoves?3:move);++i){
    const int full=max_pp(r,i,movePp);
    if(!r.move(i)||full<=0)continue;
    r.block('B')[8+i]=uint8_t(h.pp==HEAL_FULL?full:std::min(full,r.pp(i)+h.pp));
  }
}
struct HealSpot { uint32_t party=0,bag=0; const int* pockets=nullptr; size_t pocketCount=0; };
HealSpot heal_spot(const Ram& ram,DsGame game){
  using namespace pd_ds_data;
  if(game==DsGame::Johto){
    const JohtoLayout lay=johto_layout();
    const uint32_t save=ram.word(lay.saveDataPtr);
    if(save<0x02000000||save>=0x023e0000)return {};
    const uint32_t body=save+johto_bodyOff;
    return {body+johto_partyOff,body+johto_bagOff,lay.pockets,lay.pocketCount};
  }
  if(game!=DsGame::Platinum||diamondData)return {};
  const uint32_t save=ram.word(port_save(saveDataPtr));
  if(save<0x02000000||save>=0x023e0000)return {};
  return {save+bodyOff+partyOff,save+bodyOff+bagOff,pockets,std::size(pockets)};
}
// Party slot [slot]'s record (the game is held between frames while the companion reads and writes it).
bool heal_read(const Ram& ram,const HealSpot& at,int slot,HealRecord& out,uint32_t* addr=nullptr){
  const uint32_t a=at.party+8+uint32_t(slot)*pd_ds_data::monSize;
  const auto* r=ram.at(a,pd_ds_data::monSize);
  if(!r||!out.decode(r))return false;
  if(addr)*addr=a;
  return true;
}
int heal_party_count(const Ram& ram,const HealSpot& at){
  const auto* head=ram.at(at.party,8);
  if(!head||u32(head)>6||u32(head+4)>u32(head))return -1;
  return int(u32(head+4));
}
}
bool ds_heals(int item){return heal_for(item)!=nullptr;}
bool ds_heal_picks_move(int item){const auto* h=heal_for(item);return h&&h->pp&&!h->allMoves;}
bool ds_heal_supported(DsGame game){return game==DsGame::Johto||(game==DsGame::Platinum&&!diamondData);}
int ds_bag_quantity(const DsCompanion& s,int item){
  int n=0;for(const auto& i:s.bag)if(i.id==item)n+=i.count;
  return n;
}
DsHealTargets ds_heal_targets(const uint8_t* bytes,size_t size,DsGame game,int item,const std::vector<uint8_t>& movePp){
  DsHealTargets t;
  const DsHeal* h=heal_for(item);
  const Ram ram{bytes,size};
  const HealSpot at=heal_spot(ram,game);
  if(!h||!at.party)return t;
  const int count=heal_party_count(ram,at);
  if(count<0)return t;
  for(int i=0;i<count;++i){
    HealRecord r;
    if(!heal_read(ram,at,i,r))return t;
    t.pid[i]=r.pid;
    if(r.egg()){t.verdict[i]=DsHealVerdict::Egg;continue;}
    bool any=false;
    if(h->pp&&!h->allMoves&&r.hp()>0)
      for(int m=0;m<4;++m)any|=t.moves[i][m]=heal_helps(*h,r,m,movePp);
    else any=heal_helps(*h,r,0,movePp);
    t.verdict[i]=any?DsHealVerdict::Ok:DsHealVerdict::NoEffect;
    t.need+=any;
  }
  t.count=count;t.ok=true;
  return t;
}
DsPartyHeal ds_heal_party(const uint8_t* bytes,size_t size,DsGame game,const std::vector<uint8_t>& movePp,
                          void (*write8)(uint32_t,uint8_t)){
  using R=DsPartyHeal;
  if(!write8 || movePp.empty())return R::NotAvailable;
  const DsCompanion s=ds_read_companion(bytes,size,game);
  const size_t n=s.party.size();
  if(!s.valid || !s.partyAddr || n<1 || n>6)return R::NotAvailable;
  const Ram ram{bytes,size};
  const size_t record=ds_unova(game)?pd_ds_data::unova_monSize:pd_ds_data::monSize;
  uint8_t before[6][pd_ds_data::monSize],after[6][pd_ds_data::monSize];
  for(size_t i=0;i<n;++i){
    HealRecord r;r.size=record;
    const auto* at=ram.at(s.partyAddr+8+uint32_t(i*record),record);
    if(!at || !r.decode(at))return R::NotAvailable;
    std::memcpy(before[i],at,record);
    std::memcpy(after[i],at,record);
    if(r.egg())continue;
    r.set_hp(r.maxHp());r.set_status(0);
    for(int m=0;m<4;++m){
      if(!r.move(m))continue;
      const int full=max_pp(r,m,movePp);
      if(full<=0 || full>255)return R::NotAvailable;
      r.block('B')[8+m]=uint8_t(full);
    }
    r.encode(after[i]);
  }
  auto put=[&](size_t i,const uint8_t* rec){
    const uint32_t a=s.partyAddr+8+uint32_t(i*record);
    for(size_t k=0;k<record;++k)if(ram.at(a,record)[k]!=rec[k])write8(a+uint32_t(k),rec[k]);
    return !std::memcmp(ram.at(a,record),rec,record);
  };
  for(size_t i=0;i<n;++i)
    if(!put(i,after[i])){for(size_t j=0;j<=i;++j)put(j,before[j]);return R::WriteFailed;}
  return R::Done;
}
DsHealResult ds_heal_use(const uint8_t* bytes,size_t size,DsGame game,int item,int slot,uint32_t pid,int move,
                         const std::vector<uint8_t>& movePp,void (*write8)(uint32_t,uint8_t)){
  using R=DsHealResult;
  const DsHeal* h=heal_for(item);
  const Ram ram{bytes,size};
  const HealSpot at=heal_spot(ram,game);
  if(!h||!write8||!at.party||!at.pockets)return R::NotAvailable;
  const int count=heal_party_count(ram,at);
  if(slot<0||slot>=count)return R::PartyChanged;
  HealRecord r;uint32_t addr=0;
  if(!heal_read(ram,at,slot,r,&addr))return R::NotAvailable;
  if(r.pid!=pid)return R::PartyChanged;
  if(!heal_helps(*h,r,move,movePp))return R::NoEffect;
  // The bag slot first, so nothing is written for an item that's gone.
  size_t total=0;for(size_t p=0;p<at.pocketCount;++p)total+=size_t(at.pockets[p]);
  const auto* items=ram.at(at.bag,total*4);
  if(!items)return R::NotAvailable;
  size_t start=0,found=SIZE_MAX,pocketEnd=0;
  for(size_t p=0;p<at.pocketCount && found==SIZE_MAX;start+=size_t(at.pockets[p++]))
    for(size_t i=start;i<start+size_t(at.pockets[p]);++i)
      if(u16(items+i*4)==item&&u16(items+i*4+2)){found=i;pocketEnd=start+size_t(at.pockets[p]);break;}
  if(found==SIZE_MAX)return R::NoneLeft;
  uint8_t before[pd_ds_data::monSize],after[pd_ds_data::monSize];
  std::memcpy(before,r.raw,sizeof before);
  heal_apply(*h,r,move,movePp);
  r.encode(after);
  auto put=[&](const uint8_t* rec){for(size_t i=0;i<sizeof after;++i)if(ram.at(addr,sizeof after)[i]!=rec[i])write8(addr+uint32_t(i),rec[i]);};
  put(after);
  if(std::memcmp(ram.at(addr,sizeof after),after,sizeof after)){put(before);return R::WriteFailed;}
  // One off the slot; an emptied slot moves to its pocket's end (Pocket_SortEmpty), as the Repel's does.
  const unsigned left=u16(items+found*4+2)-1;
  uint8_t pocket[4*256];const size_t n=pocketEnd-found;
  std::memcpy(pocket,items+found*4,std::min(sizeof pocket,n*4));
  if(left){write8(at.bag+uint32_t(found*4+2),left&255);write8(at.bag+uint32_t(found*4+3),left>>8);}
  else{
    for(size_t j=0;j+4<n*4 && j+4<sizeof pocket;++j)write8(at.bag+uint32_t(found*4+j),pocket[j+4]);
    for(size_t j=(n-1)*4;j<n*4;++j)write8(at.bag+uint32_t(found*4+j),0);
  }
  if(u16(items+found*4)==item && u16(items+found*4+2)!=left){put(before);return R::WriteFailed;}
  return R::Used;
}
