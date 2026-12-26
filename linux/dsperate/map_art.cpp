// GPL-3.0. Container/tile decoding adapted from upstream NdsArt.kt.
#include "map_art.h"
#include "data_gen.h"
#include "pd_tables.h"
#include "../blz.h"
#include <algorithm>
#include <stdexcept>
#include <string>
#include <cstdio>
namespace {
using Bytes=std::vector<uint8_t>;
uint16_t u16(const Bytes& b,size_t p){return b.at(p)|(uint16_t(b.at(p+1))<<8);}
uint32_t u32(const Bytes& b,size_t p){return u16(b,p)|(uint32_t(u16(b,p+2))<<16);}
Bytes slice(const Bytes& b,size_t p,size_t n){if(p>b.size() || n>b.size()-p)throw std::runtime_error("short art");return {b.begin()+p,b.begin()+p+n};}
size_t block(const Bytes& b,const std::string& tag){auto i=std::search(b.begin(),b.end(),tag.begin(),tag.end());if(i==b.end())throw std::runtime_error("missing block");return i-b.begin();}
Bytes file(const Bytes& rom,std::string path){
 auto fnt=slice(rom,u32(rom,0x40),u32(rom,0x44));unsigned id=0xf000;
 size_t begin=1;
 while(begin<path.size()){
  auto end=path.find('/',begin);std::string name=path.substr(begin,end-begin);
  size_t entry=(id&0xfff)*8,p=u32(fnt,entry);unsigned next=u16(fnt,entry+4);bool found=false;
  for(;;){int len=fnt.at(p++);if(!len)break;int n=len&127;auto bytes=slice(fnt,p,n);p+=n;std::string label(bytes.begin(),bytes.end());unsigned value=(len&128)?u16(fnt,p):next++;
   if(len&128)p+=2;
   if(label==name){id=value;found=true;break;}}
  if(!found)throw std::runtime_error("missing ROM file");
  if(end==std::string::npos)break;
  begin=end+1;
 }
 size_t fat=u32(rom,0x48)+id*8,start=u32(rom,fat),end=u32(rom,fat+4);
 // Origin HeartGold's front pictures (/data/pokepic_m.narc) take 53 MB.
 if(end<start || end-start>128*1024*1024)throw std::runtime_error("bad FAT");
 return slice(rom,start,end-start);
}
Bytes member(const Bytes& narc,unsigned id){
 if(std::string(narc.begin(),narc.begin()+std::min(size_t(4),narc.size()))!="NARC")throw std::runtime_error("bad NARC");
 size_t fat=u16(narc,12);if(id>=u16(narc,fat+8))throw std::runtime_error("missing member");
 size_t offsets=fat+12+id*8,btnf=fat+u32(narc,fat+4),base=btnf+u32(narc,btnf+4)+8;
 size_t a=u32(narc,offsets),b=u32(narc,offsets+4);if(b<a)throw std::runtime_error("bad member");return slice(narc,base+a,b-a);
}
Bytes tiles(const Bytes& b){size_t o=block(b,"RAHC");return slice(b,o+8+u32(b,o+28),u32(b,o+24));}
std::vector<uint32_t> palette(const Bytes& b){size_t p=block(b,"TTLP")+24;std::vector<uint32_t> out;for(;p+1<b.size();p+=2){unsigned v=u16(b,p);out.push_back(0xff000000u|((v&31)*255/31)<<16|(((v>>5)&31)*255/31)<<8|(((v>>10)&31)*255/31));}return out;}
int pixel(const Bytes& b,int tile,int x,int y){size_t p=tile*32+y*4+x/2;if(p>=b.size())throw std::runtime_error("short tiles");return (b[p]>>(x%2*4))&15;}
std::vector<uint32_t> cell(const Bytes& cells,const Bytes& tile,const std::vector<uint32_t>& pal,int index,int overridePal,int side=16,bool mapped=false){
 size_t o=block(cells,"KBEC"),count=u16(cells,o+8),data=o+8+u32(cells,o+12),stride=u16(cells,o+10)==1?16:8,base=data+count*stride;
 if(index<0 || size_t(index)>=count)throw std::runtime_error("bad cell");
 size_t e=data+index*stride;int num=u16(cells,e);size_t start=base+u32(cells,e+4);
 static const int dims[3][4][2]={{{8,8},{16,16},{32,32},{64,64}},{{16,8},{32,8},{32,16},{64,32}},{{8,16},{8,32},{16,32},{32,64}}};
 const int shift=mapped?(u32(cells,o+16)&3):0;
 std::vector<uint32_t> out(side*side,0);
 for(int k=num-1;k>=0;k--){size_t p=start+k*6;unsigned a=u16(cells,p),b=u16(cells,p+2),c=u16(cells,p+4),shape=a>>14,size=b>>14;if(shape>=3)continue;
  int w=dims[shape][size][0],h=dims[shape][size][1],ox=b&511,oy=a&255;if(ox>=256)ox-=512;if(oy>=128)oy-=256;
  int bank=overridePal>=0?overridePal:c>>12;
  for(int y=0;y<h;y++)for(int x=0;x<w;x++){
   int dx=side/2+ox+x,dy=side/2+oy+y;if(dx<0 || dx>=side || dy<0 || dy>=side)continue;
   int sx=(b&4096)?w-1-x:x,sy=(b&8192)?h-1-y:y;
   int v=pixel(tile,((c&1023)<<shift)+(sy/8)*(w/8)+sx/8,sx%8,sy%8);
   if(v)out[dy*side+dx]=pal.at(bank*16+v);
  }
 }
 return out;
}
}
static void draw_screen8(DsMapArt& art,const Bytes& tiles,const Bytes& screen,const std::vector<uint32_t>& pal,bool opaque){
  const size_t base=block(screen,"NRCS");
  const int cols=u16(screen,base+8)/8,rows=u16(screen,base+10)/8;
  for(int y=0;y<std::min(rows*8,art.height);++y)for(int x=0;x<std::min(cols*8,art.width);++x){
    const unsigned entry=u16(screen,base+20+2*((y/8)*cols+x/8));
    const size_t i=(entry&1023)*64+((entry&2048)?7-y%8:y%8)*8+((entry&1024)?7-x%8:x%8);
    const unsigned v=i<tiles.size()?tiles[i]:0;
    const unsigned color=(entry>>12)*256+v;
    if((v||opaque)&&color<pal.size())art.background[y*art.width+x]=pal[color];
  }
}
DsMapArt ds_map_art(const std::vector<uint8_t>& rom,DsGame game){
 using namespace pd_ds_data;
 try{
  if(ds_unova(game)){
    const auto narc=file(rom,ds_unova_sequel(game)?"/a/0/8/4":"/a/0/8/5");
    DsMapArt art;
    if(ds_unova_sequel(game) && ds_boundless() && !ds_redux()){
      // Boundless Black 2's Town Map (NdsArt.townMapWide): one map 512 x 168, Unova on the left and the region it added
      // on the right. Member 23 the picture (a 256-colour palette, then 512 x 256 pixels a byte each), member 24 the
      // routes and places drawn on it (a 64-wide screen over member 22's 8bpp tiles in member 21's palettes); its
      // sprites Black 2's.
      constexpr int wide=512,cols=wide/8;
      const auto picture=member(narc,23),screen=member(narc,24);
      if(picture.size()<size_t(512+wide*168) || screen.size()<size_t(cols*21*2))throw std::runtime_error("short Town Map");
      const auto pal=palette(member(narc,21));
      const auto chars=tiles(member(narc,22));
      art.width=wide;art.height=168;art.background.resize(wide*168);
      for(int y=0;y<168;++y)for(int x=0;x<wide;++x){
        const unsigned v=u16(picture,picture[512+y*wide+x]*2);
        art.background[y*wide+x]=0xff000000u|((v&31)*255/31)<<16|(((v>>5)&31)*255/31)<<8|(((v>>10)&31)*255/31);
      }
      for(int ty=0;ty<21;++ty)for(int tx=0;tx<cols;++tx){
        const unsigned e=u16(screen,(ty*cols+tx)*2);
        for(int y=0;y<8;++y)for(int x=0;x<8;++x){
          const size_t i=(e&1023)*64+((e&2048)?7-y:y)*8+((e&1024)?7-x:x);
          const unsigned v=i<chars.size()?chars[i]:0,color=(e>>12)*256+v;
          if(v && color<pal.size())art.background[(ty*8+y)*wide+tx*8+x]=pal[color];
        }
      }
    }else{
      const auto pal=palette(member(narc,0));
      art.width=256;art.height=168;art.background.resize(256*168,pal.at(0));
      draw_screen8(art,tiles(member(narc,7)),member(narc,16),pal,false);
      draw_screen8(art,tiles(member(narc,5)),member(narc,17),pal,false);
    }
    const auto headTiles=tiles(member(narc,8)),cells=member(narc,12);
    const auto headPal=palette(member(narc,2));
    auto head=cell(cells,headTiles,headPal,8,-1,48,true);
    const auto arrow=cell(cells,headTiles,headPal,7,-1,48,true);
    for(size_t i=0;i<head.size();++i)if(arrow[i]>>24)head[i]=arrow[i];
    art.heads.push_back(std::move(head));
    art.cursor=cell(cells,headTiles,headPal,12,-1,32,true);
    art.blocks.resize(6);
    art.blocks[0]=cell(cells,headTiles,headPal,4,-1,16,true);
    art.blocks[3]=ds_unova_sequel(game)?art.blocks[0]:cell(cells,headTiles,headPal,19,-1,16,true);
    art.blocks[4]=cell(cells,headTiles,headPal,20,-1,16,true);
    art.blocks[5]=cell(cells,headTiles,headPal,23,-1,16,true);
    const auto middle=cell(cells,headTiles,headPal,19,-1,16,true);
    for(size_t i=0;i<middle.size();++i)if(middle[i]>>24)art.blocks[5][i]=middle[i];
    art.base=art.background;
    return art;
  }
  if(game==DsGame::Johto){
    const auto narc=file(rom,"/a/1/4/4");
    DsMapArt art;art.width=47*8;art.height=20*8;art.background.resize(art.width*art.height);
    art.tiles=tiles(member(narc,10));art.screen=member(narc,11);
    block(art.screen,"NRCS");
    for(int i=0;i<6;++i)art.skins.push_back(palette(member(narc,20+i)));
    const auto headTiles=tiles(member(narc,1)),cells=member(narc,2);
    const auto headPal=palette(member(narc,0));
    art.cursor=cell(cells,headTiles,headPal,1,-1);
    for(int i=2;i<=3;++i)art.heads.push_back(cell(cells,headTiles,headPal,i,-1));
    return art;
  }
  auto narc=file(rom,mapPath);auto pal=palette(member(narc,mapAssets[0])),sprPal=palette(member(narc,mapAssets[1]));auto tile=tiles(member(narc,mapAssets[2]));
  std::vector<uint32_t> full(256*192,pal.at(0));
  for(int id:mapScreens){auto screen=member(narc,id);size_t o=block(screen,"NRCS");int cols=u16(screen,o+8)/8,rows=u16(screen,o+10)/8;
   for(int ty=0;ty<std::min(rows,24);ty++)for(int tx=0;tx<std::min(cols,32);tx++){
    unsigned e=u16(screen,o+20+(ty*cols+tx)*2);
    for(int y=0;y<8;y++)for(int x=0;x<8;x++){int v=pixel(tile,e&1023,(e&1024)?7-x:x,(e&2048)?7-y:y);if(v)full[(ty*8+y)*256+tx*8+x]=pal.at((e>>12)*16+v);}
   }
  }
  DsMapArt art;art.width=mapWidth;art.height=mapHeight;art.background.resize(art.width*art.height);
  for(int y=0;y<art.height;y++)std::copy_n(full.begin()+(y+mapTop)*256+mapLeft,art.width,art.background.begin()+y*art.width);
  auto blockTiles=tiles(member(narc,mapAssets[3])),cells=member(narc,mapAssets[4]);
  for(int shape=0;shape<7;shape++)for(int variant=0;variant<3;variant++)art.blocks.push_back(cell(cells,blockTiles,sprPal,shape,5+variant));
  auto headTiles=tiles(member(narc,mapAssets[5])),heads=member(narc,mapAssets[6]);
  for(int i=0;i<2;i++)art.heads.push_back(cell(heads,headTiles,sprPal,i,-1));
  art.base=art.background;
  return art;
 }catch(const std::exception& e){std::fprintf(stderr,"DS map art: %s\n",e.what());return {};}
}
void ds_map_update(DsMapArt& art,const DsCompanion& s){
  auto sprite=[&](const std::vector<uint32_t>& pixels,int cx,int cy){
    for(int y=0;y<16;++y)for(int x=0;x<16;++x){
      const int dx=cx-8+x,dy=cy-8+y;
      const auto v=pixels[y*16+x];
      if((v>>24)&&dx>=0&&dx<art.width&&dy>=0&&dy<art.height)art.background[dy*art.width+dx]=v;
    }
  };
  if(s.game==DsGame::Platinum&&s.valid&&!art.base.empty()&&(art.skin<0||art.arrivals!=s.arrivals)){
    art.skin=0;art.arrivals=s.arrivals;
    art.background=art.base;
    for(const auto& mark:pd_ds_data::mapMarks){
      const bool visited=mark.arrival<56&&((s.arrivals>>mark.arrival)&1);
      if(mark.hidden&&!visited)continue;
      const int index=mark.shape*3+(visited?1+mark.palette:0);
      if(index>=0&&size_t(index)<art.blocks.size())
        sprite(art.blocks[index],mark.x-int(pd_ds_data::mapLeft),mark.y-int(pd_ds_data::mapTop));
    }
    return;
  }
  if(ds_unova(s.game)&&s.valid&&!art.base.empty()&&art.arrivals!=s.arrivals){
    art.arrivals=s.arrivals;
    art.background=art.base;
    const bool sequel=ds_unova_sequel(s.game);
    if(const DsOrigin* b=sequel && !ds_redux()?ds_boundless():nullptr){
      // Boundless Black 2: its own places (BoundlessBlack2.markFlags): a town, Victory Road or Unity Tower once its
      // arrival flag is set, a place the story shows once its flag is (the game's own checks, 0xF000 on, aren't read).
      for(const auto& p:b->townPlaces){
        const int kind=p[4],flag=kind==4?(p[6]<0xF000?p[6]:-1):(kind==0 || kind==3 || kind==5)?p[5]:-1;
        if(flag<0 || size_t(kind)>=art.blocks.size() || art.blocks[kind].empty() || !ds_event_flag(s,unsigned(flag)))continue;
        sprite(art.blocks[kind],p[2],p[3]);
      }
      return;
    }
    const auto* points=sequel?pd_ds_data::sequelMapPoints:pd_ds_data::unovaMapPoints;
    const size_t count=sequel?std::size(pd_ds_data::sequelMapPoints):std::size(pd_ds_data::unovaMapPoints);
    for(size_t i=0;i<count;++i){
      const auto& p=points[i];
      const int kind=p[4],flag=p[5];
      int bit=-1;
      if(kind==4)bit=!sequel||p[6]==2463?62:p[6]==2464?63:-1;
      else if((kind==0||kind==3||kind==5)&&flag>=0)bit=flag-(sequel?2469:2480);
      if(bit<0||bit>=64||!(s.arrivals>>bit&1))continue;
      sprite(art.blocks[kind],p[2],p[3]);
    }
    return;
  }
  if(s.game!=DsGame::Johto||!s.valid||art.skins.empty()||
     (art.skin==s.mapSkin&&art.unlock==s.mapUnlock&&art.arrivals==s.arrivals))return;
  art.skin=s.mapSkin;art.unlock=s.mapUnlock;art.arrivals=s.arrivals;
  const auto& pal=art.skins[art.skin];
  const size_t base=block(art.screen,"NRCS")+20;
  // Pokégear composes a 47x20 view from a 64-wide grid of cartridge tiles.
  auto copy=[&](int dx,int dy,int w,int h,int sx,int sy){
    for(int ty=0;ty<h;++ty)for(int tx=0;tx<w;++tx){
      if(dx+tx<0||dx+tx>=47||dy+ty<0||dy+ty>=20)continue;
      const size_t entry=base+2*((sy+ty)*64+sx+tx);
      if(entry+1>=art.screen.size())continue;
      const unsigned e=u16(art.screen,entry),tile=e&1023;
      for(int y=0;y<8;++y)for(int x=0;x<8;++x){
        const size_t i=tile*64+((e&2048)?7-y:y)*8+((e&1024)?7-x:x);
        const unsigned color=i<art.tiles.size()?art.tiles[i]:0;
        art.background[((dy+ty)*8+y)*art.width+(dx+tx)*8+x]=color<pal.size()?pal[color]:0;
      }
    }
  };
  copy(0,0,47,20,0,0);
  if(!art.unlock)copy(22,0,6,20,48,0);
  if(art.unlock==1)copy(29,0,3,20,54,0);
  for(const auto& p:pd_ds_data::pgCovers){
    if(art.unlock<2&&p[7]==0)continue;
    if(!(art.arrivals>>(p[0]-pd_ds_data::pg_firstFlag)&1))copy(p[1],p[2],p[3],p[4],p[5],p[6]);
  }
  if(!(art.arrivals>>15&1))copy(1,9,5,6,48,27);
}
int ds_map_section(int x,int y){if(x<0 || x>=30 || y<0 || y>=30)return -1;int s=pd_ds_data::mapGrid[y*30+x];return s==65535?-1:s;}
const char* ds_map_name(int s){return s>=0 && size_t(s)<std::size(pd_ds_data::mapSections)?pd_ds_data::mapSections[s]:"";}

namespace {
// The LZ10/LZ11 front-picture members use the same format as Android's Gen5Lz.
Bytes unpack_picture(const Bytes& packed){
  const int type=packed.at(0);
  if(type!=0x10 && type!=0x11)return {};
  size_t len=u32(packed,0)>>8,pos=4;
  if(!len){len=u32(packed,4);pos=8;}
  if(!len || len>65536)return {};
  Bytes out;
  out.reserve(len);
  while(out.size()<len){
    const int flags=packed.at(pos++);
    for(int bit=7;bit>=0 && out.size()<len;--bit){
      const int a=packed.at(pos++);
      if(!(flags&(1<<bit))){out.push_back(a);continue;}
      int n=(a>>4)+1,offset=a&15;
      if(type==0x10)n+=2;
      else if((a>>4)==0){
        const int b=packed.at(pos++);
        n=offset*16+(b>>4)+0x11;offset=b&15;
      }else if((a>>4)==1){
        const int b=packed.at(pos++),c=packed.at(pos++);
        n=offset*4096+b*16+(c>>4)+0x111;offset=c&15;
      }
      const size_t back=offset*256+packed.at(pos++)+1;
      if(back>out.size())return {};
      for(int i=0;i<n && out.size()<len;++i)out.push_back(out[out.size()-back]);
    }
  }
  return out;
}

void read_regional(DsDexArt& art,const Bytes& numbers,bool unova,int speciesCount){
  std::vector<int> order(unova?speciesCount:speciesCount+1);
  int last=0;
  for(int species=1;species<=speciesCount && size_t(species*2+2)<=numbers.size();++species){
    const int number=u16(numbers,species*2);
    if(number>=int(order.size()) || (!unova && number==0))continue;
    if(order[number])return; // inconsistent numbering
    order[number]=species;
    last=std::max(last,number);
  }
  const auto first=order.begin()+(!unova);
  const auto end=order.begin()+last+1;
  if(last>0 && std::find(first,end,0)==end){
    order.resize(last+1);
    art.regional=std::move(order);
  }
}

// Message-bank formats from Android's Gen4Text.kt and Gen5Text.kt.
std::vector<std::string> dex_text(const Bytes& bank,bool unova,int speciesCount){
  const size_t count=std::min<int>(u16(bank,unova?2:0),speciesCount+1);
  const size_t section=unova?u32(bank,12):0;
  const unsigned key=unova?0:u16(bank,2);
  std::vector<std::string> lines(count);
  for(size_t i=0;i<count;++i){
    const size_t record=section+4+i*8;
    if(record+8>bank.size())break;
    const uint32_t mask=(765u*(i+1)*key)&0xffff;
    const uint32_t repeated=mask|(mask<<16);
    const size_t start=section+(u32(bank,record)^repeated);
    const size_t length=unova?u16(bank,record+4):u32(bank,record+4)^repeated;
    if(!length || start>bank.size() || length>(bank.size()-start)/2)continue;
    std::vector<uint16_t> codes(length);
    if(unova){
      uint16_t seed=u16(bank,start+2*(length-1))^0xffff;
      for(size_t j=length;j>0;--j){
        codes[j-1]=u16(bank,start+2*(j-1))^seed;
        seed=(seed>>3)|(seed<<13);
      }
    }else{
      uint16_t seed=(i+1)*596947u;
      for(size_t j=0;j<length;++j,seed+=18749)
        codes[j]=u16(bank,start+2*j)^seed;
    }
    auto& out=lines[i];
    for(size_t j=0;j<length;){
      const uint16_t code=codes[j++];
      if(code==0xffff)break;
      if(code==(unova?0xf000:0xfffe)){
        if(j+1>=length)break;
        j+=2+codes[j+1];
        continue;
      }
      if(code==(unova?0xfffe:0xe000)){
        if(!out.empty() && out.back()!=' ')out+=' ';
      }else if(unova){
        if(code>=32 && code<127)out+=char(code);
        else if(code==0x2019)out+='\'';
        else if(code==0x00e9)out+="é";
        else if(code==0x246d || code==0x246e)out+=code==0x246d?"♂":"♀";
      }else{
        if(code==0x188){out+="é";continue;}
        if(code==0x1b3){out+='\'';continue;}
        if(code==0x1b4 || code==0x1b5){out+='"';continue;}
        if(code==0x1bb || code==0x1bc){out+=code==0x1bb?"♂":"♀";continue;}
        for(const auto& c:pd_ds_data::chars)if(c.code==code){out+=c.text;break;}
      }
    }
  }
  return lines;
}
}

namespace {
// Where a cart keeps what GUIDE's item lists read.
struct FieldItemLayout {
  size_t headers;unsigned maps,scriptsAt;const char *events,*scripts;unsigned itemFile;uint8_t setvar;
  size_t hidden;unsigned hiddenCount,hiddenFlags;bool ownScripts;
};
// GUIDE's TIPS: a cart's evolutions, up to `per` 6-byte { u16 method, u16 param, u16 target } entries a species. A failure
// only costs the list.
void cart_evolutions(DsOrigin& o,const Bytes& rom,const char* path,int last,int per){
  try{
    const auto evo=file(rom,path);
    const int count=std::min<int>(last,int(u16(evo,24))-1);
    for(int species=1;species<=count;++species){
      const auto record=member(evo,unsigned(species));
      for(size_t i=0;i+6<=record.size() && i<size_t(per)*6;i+=6){
        const int method=u16(record,i),param=u16(record,i+2),to=u16(record,i+4);
        if(method && to>0 && to<=last && to!=species)
          o.evolutions.push_back({uint16_t(species),uint16_t(to),uint16_t(method),uint16_t(param)});
      }
    }
  }catch(const std::exception&){o.evolutions.clear();}
}
// The item balls and hidden items, map by map: each map header's events (the u16 at 16) and scripts (the u16 at
// scriptsAt). An item ball is an object with sprite 87: script 7000+n is the item script file's script n (setvar 0x8008
// item, 0x8009 count), and, with ownScripts (Origin HeartGold), the map's own script (playse, lockall, setvar 0x8004
// item, 0x8005 count). A hidden item is a background event with script 8000+n, the ARM9's table entry n { u16 item,
// u8 count, u8, u16, u16 index }, its flag hiddenFlags + index. A failure only costs the lists.
// The map headers and the hidden item table are read from `tables` (the cart itself when its ARM9 is stored unpacked, the
// offsets then counting from the cart's start; or the unpacked ARM9).
void field_items(DsOrigin& o,const Bytes& rom,const Bytes& tables,const FieldItemLayout& l){
  try{
    const auto events=file(rom,l.events),scripts=file(rom,l.scripts);
    const auto starts=[](const Bytes& code){
      std::vector<size_t> at;
      for(size_t p=0;p+4<=code.size() && u16(code,p)!=0xFD13;p+=4)at.push_back(p+4+u32(code,p));
      return at;
    };
    const auto matches=[](const Bytes& code,size_t at,std::initializer_list<uint8_t> want){
      return at+want.size()<=code.size() && std::equal(want.begin(),want.end(),code.begin()+at);
    };
    const auto itemScripts=member(scripts,l.itemFile);
    const auto itemStarts=starts(itemScripts);
    const unsigned banks=u16(events,24);
    for(uint16_t map=0;map<l.maps;++map){
      const unsigned bank=u16(tables,l.headers+map*24+16);
      if(bank>=banks)continue;
      const auto ev=member(events,bank);
      const size_t bgs=u32(ev,0),objs=4+bgs*20+4,objCount=u32(ev,4+bgs*20);
      for(size_t i=0;i<bgs;++i){
        const unsigned script=u16(ev,4+i*20);
        if(script<8000 || script>=8000+l.hiddenCount)continue;
        const size_t entry=l.hidden+(script-8000)*8;
        if(const uint16_t item=u16(tables,entry))
          o.fieldItems.push_back({map,item,uint16_t(l.hiddenFlags+u16(tables,entry+6)),tables.at(entry+2),true});
      }
      Bytes own;
      std::vector<size_t> local;
      if(l.ownScripts){own=member(scripts,u16(tables,l.headers+map*24+l.scriptsAt));local=starts(own);}
      for(size_t i=0;i<objCount;++i){
        const size_t ob=objs+i*32;
        if(u16(ev,ob+2)!=87)continue;
        const unsigned script=u16(ev,ob+10);
        const uint16_t flag=u16(ev,ob+8);
        if(script>=7000 && script<7000+itemStarts.size()){
          const size_t at=itemStarts[script-7000];
          if(matches(itemScripts,at,{l.setvar,0,0x08,0x80}) && matches(itemScripts,at+6,{l.setvar,0,0x09,0x80}))
            o.fieldItems.push_back({map,u16(itemScripts,at+4),flag,uint8_t(u16(itemScripts,at+10)),false});
        }else if(script>=1 && script<=local.size()){
          const size_t at=local[script-1];
          if(matches(own,at,{0x49,0,0xdc,0x05,0x60,0,l.setvar,0,0x04,0x80}) && matches(own,at+12,{l.setvar,0,0x05,0x80}))
            o.fieldItems.push_back({map,u16(own,at+10),flag,uint8_t(u16(own,at+16)),false});
        }
      }
    }
  }catch(const std::exception&){o.fieldItems.clear();}
}
}

DsOrigin ds_read_origin(const std::vector<uint8_t>& rom){
  DsOrigin o;
  auto rom32=[&](size_t off){return u32(rom,off);};
  auto rom16=[&](size_t off){return u16(rom,off);};
  try{
    // NdsArt.readNames' NAMES_ORIGIN: HeartGold's message archive, its banks renumbered.
    const auto messages=file(rom,"/a/0/2/7");
    o.species=dex_text(member(messages,232),false,4000);
    o.moves=dex_text(member(messages,739),false,4000);
    o.items=dex_text(member(messages,219),false,4000);
    const auto personal=file(rom,"/a/0/0/2");
    o.speciesTypes.assign(dsOriginLastSpecies+1,{255,255});
    for(int id=1;id<=dsOriginLastSpecies;++id){
      try{const auto p=member(personal,id);if(p.size()>=8)o.speciesTypes[id]={p[6],p[7]};}catch(const std::exception&){}
    }
    // Its own move records: 40 bytes a move, the type at 0 and the power at 3.
    const auto moves=file(rom,"/extra/new_move_data.narc");
    o.moveMeta.assign(o.moves.size(),{255,0});
    for(size_t id=1;id<o.moveMeta.size();++id){
      try{const auto m=member(moves,unsigned(id));if(m.size()>=4)o.moveMeta[id]={m[0],m[3]};}catch(const std::exception&){}
    }
    // Overlay 14's chart: OriginHeartGold.TYPE_CHART_OFFSET is the mapped build's cart offset, but other dumps of the
    // same build keep their overlays elsewhere, so it's found in the overlay (Normal's row first: Rock and Steel 1/2,
    // Ghost 0), each of its 324 bytes 0, 2, 4 or 8.
    {
      const size_t entry=u32(rom,0x50)+14*32;
      if(u32(rom,0x54)<15*32)throw std::runtime_error("no overlay 14");
      const size_t id=u32(rom,entry+0x18),start=u32(rom,u32(rom,0x48)+id*8),end=u32(rom,u32(rom,0x48)+id*8+4);
      static const uint8_t normal[18]={4,4,4,4,4,2,4,0,2,4,4,4,4,4,4,4,4,4};
      bool found=false;
      for(size_t at=start;!found && at+324<=std::min(end,rom.size());++at){
        if(!std::equal(normal,normal+18,rom.begin()+at))continue;
        found=std::all_of(rom.begin()+at,rom.begin()+at+324,[](uint8_t v){return v==0||v==2||v==4||v==8;});
        if(found)std::copy_n(rom.begin()+at,324,o.chart.begin());
      }
      if(!found)throw std::runtime_error("no type chart");
    }
    // The forms and the machines from the uncompressed ARM9.
    constexpr size_t forms=0x4000+0xFEDC0;
    for(size_t i=0;i<0x19F;++i){
      const uint16_t species=rom16(forms+i*6),target=rom16(forms+i*6+2);
      if(species&&target)o.forms.push_back({species,target,rom.at(forms+i*6+4)});
    }
    for(int i=0;i<138;++i)o.machines[i]=i<100?rom16(0x4000+0xFFFF8+i*2):rom16(0x4000+0xFFFAC+(i-100)*2);
    (void)rom32;
    // GUIDE's wild encounters: the map headers (540 of 24 bytes in the ARM9, the encounter set first, as retail's; the
    // hack gives 7 more maps a set) and /a/0/3/7's sets in HeartGold's format. A failure only costs the guide.
    try{
      constexpr size_t headers=0x4000+0xF37C4;
      o.mapWild.resize(540);
      for(size_t i=0;i<o.mapWild.size();++i)o.mapWild[i]=rom.at(headers+i*24);
      const auto sets=file(rom,"/a/0/3/7");
      for(unsigned i=0;i<u16(sets,24);++i){
        auto set=member(sets,i);
        if(set.size()<196)set.resize(196,0);
        o.wildSets.push_back(std::move(set));
      }
    }catch(const std::exception&){o.mapWild.clear();o.wildSets.clear();}
    // NEXT BOSS: trdata (/a/0/5/5) and trpoke (/a/0/5/6), retail's ids kept with the hack's own teams, each mon a fixed
    // 28 bytes. A failure only costs the boss list.
    try{
      const auto trdata=file(rom,"/a/0/5/5"),trpoke=file(rom,"/a/0/5/6");
      for(unsigned i=0;i<std::min(u16(trdata,24),u16(trpoke,24));++i){
        o.trainers.push_back(member(trdata,i));
        o.trainerParties.push_back(member(trpoke,i));
      }
    }catch(const std::exception&){o.trainers.clear();o.trainerParties.clear();}
    // GUIDE's items (field_items): the map headers' events (/a/0/3/2) and scripts (/a/0/1/2), retail's item scripts in
    // scr_seq 141, the hidden item table at ARM9 0xF7194 (231 entries, flags 800 + index, retail HeartGold's).
    field_items(o,rom,rom,{0x4000+0xF37C4,540,6,"/a/0/3/2","/a/0/1/2",141,0x29,0x4000+0xF7194,231,800,true});
    cart_evolutions(o,rom,"/a/0/3/4",dsOriginLastNational,10);
  }catch(const std::exception& e){std::fprintf(stderr,"Origin HeartGold tables: %s\n",e.what());o.species.clear();}
  return o;
}

namespace {
// An ARM9 overlay as the game loads it: the overlay table (header 0x50) entry's file, BLZ-unpacked when flagged
// (Gen5Lz.blz: the backward LZ the NDS SDK packs overlays with).
Bytes nds_overlay(const Bytes& rom,unsigned id){
  if(u32(rom,0x54)<(id+1)*32)throw std::runtime_error("no such overlay");
  const size_t entry=u32(rom,0x50)+id*32;
  const size_t file=u32(rom,entry+0x18);
  const bool packed=rom.at(entry+0x1F)&1;
  const size_t start=u32(rom,u32(rom,0x48)+file*8),end=u32(rom,u32(rom,0x48)+file*8+4);
  if(end<=start || end>rom.size() || end-start>(4u<<20))throw std::runtime_error("bad overlay");
  Bytes d=slice(rom,start,end-start);
  return packed?blz_unpack(d):d;
}
// The ARM9 as it runs (Gen5Lz.arm9): its packed part, which the module parameters (0x1C before the nitro code's magic)
// say ends at +0x14 in RAM, BLZ-unpacked; the rest as stored.
Bytes nds_arm9(const Bytes& rom,size_t off,size_t size,uint32_t ram){
  const Bytes raw=slice(rom,off,size);
  for(size_t i=0x1C;i+8<=raw.size();i+=4){
    if(u32(raw,i)!=0xDEC00621u || u32(raw,i+4)!=0x2106C0DEu)continue;
    const uint32_t end=u32(raw,i-0x1C+0x14);
    if(!end)return raw;
    if(end<ram+8 || end-ram>raw.size())throw std::runtime_error("bad ARM9");
    const size_t packedEnd=end-ram;
    Bytes out=blz_unpack(Bytes(raw.begin(),raw.begin()+packedEnd));
    out.insert(out.end(),raw.begin()+packedEnd,raw.end());
    return out;
  }
  return raw;
}
}
std::vector<uint8_t> ds_overlay(const std::vector<uint8_t>& rom,unsigned id){return nds_overlay(rom,id);}
std::vector<uint8_t> ds_arm9(const std::vector<uint8_t>& rom){return nds_arm9(rom,u32(rom,0x20),u32(rom,0x2C),u32(rom,0x28));}
namespace {
// Gen 5's type ids to the app's (Gen 4's): Fairy (17) in ???'s slot (9), the rest past it one up (Gen5Reader's gen5Type).
uint8_t gen5_type(uint8_t t){return t==17?9:t>=9?uint8_t(t+1):t;}
// A Gen 5 move record's kind (byte 2: 0 status, 1 physical, 2 special) as PD_MOVE_PHYSICAL / SPECIAL / STATUS.
uint8_t gen5_kind(uint8_t k){return k==1?PD_MOVE_PHYSICAL:k==2?PD_MOVE_SPECIAL:k==0?PD_MOVE_STATUS:255;}
// Where a Gen 5 cart keeps GUIDE's data (scripts/gen_gen5_guide.py's FILES_BW / FILES_B2W2): the wild sets, the trainers
// and their Pokemon, the zones' event files, the item balls' scripts (archive and member), the bits of the zone's +0x14
// that hold its wild set (all set: none), and whether a zone's event file is its +0x16 (Black / White's is the zone id).
struct UnovaFiles {const char* wild;const char* trdata;const char* trpoke;const char* events;const char* scripts;
                   unsigned balls;unsigned wildMask;bool eventsByHeader;};
constexpr UnovaFiles filesBW{"/a/1/2/6","/a/0/9/2","/a/0/9/3","/a/1/2/5","/a/0/5/7",864,0xFFFF,false};
constexpr UnovaFiles filesB2W2{"/a/1/2/7","/a/0/9/1","/a/0/9/2","/a/1/2/6","/a/0/5/6",1240,0x1FFF,true};
void redux_guide(DsOrigin& o,const Bytes& rom,const UnovaFiles& f=filesB2W2);  // below, beside Sacred Gold's
void boundless_town_map(DsOrigin& o,const Bytes& rom);  // below, after it
}

DsOrigin ds_read_redux(const std::vector<uint8_t>& rom,bool ownChart){
  // NdsArt.readRedux / hackTables: Black 2's names (/a/0/0/2: species 90, moves 403, items 64), the personal records'
  // types at 6 / 7, the move records' type at 0 and power at 3, and overlay 167's 18 x 18 chart (4 = 1x), all by Gen 5's
  // type ids, turned into the app's.
  DsOrigin o;
  o.lastSpecies=649;
  try{
    const auto messages=file(rom,"/a/0/0/2");
    o.species=dex_text(member(messages,90),true,1200);
    o.moves=dex_text(member(messages,403),true,1200);
    o.items=dex_text(member(messages,64),true,1200);
    const auto personal=file(rom,"/a/0/1/6");
    o.speciesTypes.assign(650,{255,255});
    for(int id=1;id<=649;++id){
      try{const auto p=member(personal,id);if(p.size()>=8)o.speciesTypes[id]={gen5_type(p[6]),gen5_type(p[7])};}
      catch(const std::exception&){}
    }
    const auto moves=file(rom,"/a/0/2/1");
    o.moveMeta.assign(std::max<size_t>(o.moves.size(),u16(moves,24)),{255,0});o.moveKinds.assign(o.moveMeta.size(),255);
    for(size_t id=1;id<o.moveMeta.size();++id){
      try{const auto m=member(moves,unsigned(id));if(m.size()>=4){o.moveMeta[id]={gen5_type(m[0]),m[3]};o.moveKinds[id]=gen5_kind(m[2]);}}
      catch(const std::exception&){}
    }
    // The Redux builds' 18 x 18 chart (Moon Black 2 keeps retail's, so ownChart is false and the chart isn't used).
    if(ownChart){
      const auto chart=nds_overlay(rom,167);
      if(chart.size()<18*18)throw std::runtime_error("no type chart");
      for(int atk=0;atk<18;++atk)for(int def=0;def<18;++def)o.chart[gen5_type(uint8_t(atk))*18+gen5_type(uint8_t(def))]=chart[atk*18+def];
    }
    redux_guide(o,rom);
    cart_evolutions(o,rom,"/a/0/1/9",649,7);
  }catch(const std::exception& e){std::fprintf(stderr,"Redux tables: %s\n",e.what());o.species.clear();}
  return o;
}

DsOrigin ds_read_unova_hack(const std::vector<uint8_t>& rom){
  // A Black / White hack on retail's file system (Drayano's Blaze Black / Volt White, ds_unova_hack_cart): Black's names
  // (/a/0/0/2: species 70, moves 203, items 54), the personal records' types at 6 / 7 and the move records' type at 0
  // and power at 3, read from the cart since the hack changes them. Gen 5's 17 types and chart are kept (no Fairy).
  // Blaze Black's GUIDE from its cart too: retail Black's files and formats (FILES_BW) with the hack's own wild sets,
  // trainers at retail's ids, item balls and evolutions. Volt White (IRAO) isn't read for it: no cart of it was checked.
  DsOrigin o;
  o.lastSpecies=649;
  try{
    const auto messages=file(rom,"/a/0/0/2");
    o.species=dex_text(member(messages,70),true,1200);
    o.moves=dex_text(member(messages,203),true,1200);
    o.items=dex_text(member(messages,54),true,1200);
    const auto personal=file(rom,"/a/0/1/6");
    o.speciesTypes.assign(650,{255,255});
    for(int id=1;id<=649;++id){
      try{const auto p=member(personal,id);if(p.size()>=8)o.speciesTypes[id]={gen5_type(p[6]),gen5_type(p[7])};}
      catch(const std::exception&){}
    }
    const auto moves=file(rom,"/a/0/2/1");
    o.moveMeta.assign(std::max<size_t>(o.moves.size(),u16(moves,24)),{255,0});o.moveKinds.assign(o.moveMeta.size(),255);
    for(size_t id=1;id<o.moveMeta.size();++id){
      try{const auto m=member(moves,unsigned(id));if(m.size()>=4){o.moveMeta[id]={gen5_type(m[0]),m[3]};o.moveKinds[id]=gen5_kind(m[2]);}}
      catch(const std::exception&){}
    }
    if(rom.size()>=0x10 && std::equal(rom.begin()+0x0C,rom.begin()+0x10,"IRBO")){
      redux_guide(o,rom,filesBW);
      cart_evolutions(o,rom,"/a/0/1/9",649,7);
    }
  }catch(const std::exception& e){std::fprintf(stderr,"Black / White hack tables: %s\n",e.what());o.species.clear();}
  return o;
}

namespace {
// Boundless Black 2's forms (PokeDaisy 1.7.2's read_forms, boundless.cpp): a species' personal record has its first form's
// record at +0x1C, the place of that one's picture at +0x1E and how many forms there are at +0x20. The added forms' party
// icons are in a table of the added code, a fixed distance before the species' words in every build; retail's go by Black
// 2's own rule. If the table isn't where it should be there are no forms: each shows as its species, never as another.
void boundless_forms(DsOrigin& o,const Bytes& arm9,const Bytes& personal,size_t newSpecies){
  constexpr size_t rowCount=307,rowSize=14,rowsBefore=0x148A;
  constexpr int fronts=22585,icons=2262;
  if(newSpecies<rowsBefore || newSpecies-rowsBefore+rowCount*rowSize>arm9.size())return;
  const size_t table=newSpecies-rowsBefore;  // rows of { species, form, front, icon, palette, two more }
  for(size_t i=0;i<rowCount;++i){
    const size_t row=table+i*rowSize;
    if(u16(arm9,row+4)!=fronts+int(i)*20 || u16(arm9,row+6)!=icons+int(i)*2 || u16(arm9,row+8)>2)return;
  }
  o.speciesTypes.resize(dsBoundlessLastForm+1,{255,255});
  for(int species=1;species<=dsBoundlessLastSpecies;++species){
    if(species>=650 && species<dsBoundlessFirstNew)continue;
    try{
      const auto record=member(personal,species);
      if(record.size()<0x38)continue;
      const int first=u16(record,0x1C),sprite=u16(record,0x1E),count=record[0x20];
      for(int form=1;first && form<count;++form){
        const int id=first+form-1;
        if(!((id>650 && id<dsBoundlessFirstNew) || (id>=dsBoundlessFirstNewForm && id<=dsBoundlessLastForm)))continue;
        const auto own=member(personal,id);
        if(own.size()!=record.size() || own[6]>17 || own[7]>17)continue;
        const bool added=species>=dsBoundlessFirstNew;
        int icon=added?species+41:species,palette=o.iconPalettes[species];
        size_t row=table;
        const size_t end=table+rowCount*rowSize;
        while(row<end && (u16(arm9,row)!=species || u16(arm9,row+2)!=form))row+=rowSize;
        const size_t retail=size_t(684+sprite+form);
        if(row<end){icon=(u16(arm9,row+6)-8)/2;palette=u16(arm9,row+8);}
        else if(sprite && !added && retail+2<std::size(pd_ds_data::sequelIconPalettes)){
          icon=int(retail);palette=pd_ds_data::sequelIconPalettes[retail+2]&15;
        }
        o.forms.push_back({uint16_t(species),uint16_t(id),uint16_t(form)});
        o.formIcons.push_back({uint16_t(id),uint16_t(icon),uint16_t(palette)});
        o.speciesTypes[id]={gen5_type(own[6]),gen5_type(own[7])};
      }
    }catch(const std::exception&){}
  }
}
}
DsOrigin ds_read_boundless(const std::vector<uint8_t>& rom,int build){
  // NdsArt.readBoundless / hackTables: Black 2's banks (species 90, moves 403, items 64, places 109) to its own ids, the
  // personal records' types to 1085, the move records' type and power, the zones' places (/a/0/1/2 member 0, 48 bytes
  // each, +0x1A) and what its added code keeps in the unpacked ARM9 at its build's offsets (ds_boundless_builds): the
  // 18 x 18 chart and a u16 for each added species (its National Dex number in the low 14 bits, its party icon's
  // palette in the top 2). Then its DEX's RAM (the dex block and flag banks, PokeDaisy 1.7.1's BoundlessBlack2.Build),
  // its machines (the ARM9's TM table, found as on Android), its Town Map (boundless_town_map) and its GUIDE (Black 2's
  // files, read as the Redux builds' are: redux_guide).
  DsOrigin o;
  o.lastSpecies=dsBoundlessLastSpecies;
  size_t buildCount=0;
  const auto* builds=ds_boundless_builds(&buildCount);
  if(build<1 || size_t(build)>buildCount)return o;
  const DsBoundlessBuild& b=builds[build-1];
  try{
    const auto messages=file(rom,"/a/0/0/2");
    o.species=dex_text(member(messages,90),true,4000);
    o.moves=dex_text(member(messages,403),true,4000);
    o.items=dex_text(member(messages,64),true,4000);
    o.places=dex_text(member(messages,109),true,4000);
    const auto personal=file(rom,"/a/0/1/6");
    o.speciesTypes.assign(dsBoundlessLastSpecies+1,{255,255});
    for(int id=1;id<=dsBoundlessLastSpecies;++id){
      try{const auto p=member(personal,id);if(p.size()>=8)o.speciesTypes[id]={gen5_type(p[6]),gen5_type(p[7])};}
      catch(const std::exception&){}
    }
    const auto moves=file(rom,"/a/0/2/1");
    o.moveMeta.assign(std::max<size_t>(o.moves.size(),u16(moves,24)),{255,0});o.moveKinds.assign(o.moveMeta.size(),255);
    for(size_t id=1;id<o.moveMeta.size();++id){
      try{const auto m=member(moves,unsigned(id));if(m.size()>=4){o.moveMeta[id]={gen5_type(m[0]),m[3]};o.moveKinds[id]=gen5_kind(m[2]);}}
      catch(const std::exception&){}
    }
    try{
      const auto zones=member(file(rom,"/a/0/1/2"),0);
      for(size_t z=0;z+48<=zones.size();z+=48)o.zonePlaces.push_back(u16(zones,z+0x1A)&0x1FF);
    }catch(const std::exception&){o.zonePlaces.clear();}
    const auto arm9=nds_arm9(rom,u32(rom,0x20),u32(rom,0x2C),u32(rom,0x28));
    constexpr int added=dsBoundlessLastSpecies-dsBoundlessFirstNew+1;
    if(arm9.size()<std::max<size_t>(b.chart+18*18,b.newSpecies+added*2))throw std::runtime_error("no type chart");
    for(int atk=0;atk<18;++atk)for(int def=0;def<18;++def)
      o.chart[gen5_type(uint8_t(atk))*18+gen5_type(uint8_t(def))]=arm9[b.chart+atk*18+def];
    o.national.assign(dsBoundlessLastSpecies+1,0);
    o.iconPalettes.assign(dsBoundlessLastSpecies+1,0);
    for(int id=1;id<=650;++id){
      if(id<650)o.national[id]=uint16_t(id);
      if(size_t(id)<std::size(pd_ds_data::sequelIconPalettes))o.iconPalettes[id]=uint8_t(pd_ds_data::sequelIconPalettes[id]);
    }
    for(int i=0;i<added;++i){
      const unsigned word=u16(arm9,b.newSpecies+i*2);
      o.national[dsBoundlessFirstNew+i]=uint16_t(word&0x3FFF);
      o.iconPalettes[dsBoundlessFirstNew+i]=uint8_t(word>>14);
    }
    boundless_forms(o,arm9,personal,b.newSpecies);
    // NdsArt.gen5TmMoves: the ARM9's TM / HM table, found by retail's TM01..TM18, stored TM01..TM92, HM01..HM06,
    // TM93..TM95; kept in tmMovesBlack's order (TM01..TM95, HM01..HM06). Left at 0 when it isn't found.
    for(size_t at=0;at+101*2<=arm9.size();at+=2){
      bool match=true;
      for(int k=0;k<18 && match;++k)match=u16(arm9,at+k*2)==unsigned(pd_ds_data::tmMovesBlack[k]);
      if(!match)continue;
      std::array<int,101> cart{};
      for(int i=0;i<101;++i)cart[i]=u16(arm9,at+i*2);
      if(std::any_of(cart.begin(),cart.end(),[](int m){return m<1 || m>1023;}))continue;
      for(int i=0;i<101;++i)o.machines[i]=i<92?cart[i]:i<95?cart[98+i-92]:cart[92+i-95];
      break;
    }
    o.dexHeader=0x02208804u+b.ramShift;o.dexData=0x02208904u+b.ramShift;
    o.flagBanks={{0x3000,0x33FF,0x0220B680u+b.ramShift},{0x3400,0x3FFF,0x0220B3E8u+b.ramShift}};
    boundless_town_map(o,rom);
    redux_guide(o,rom);
    cart_evolutions(o,rom,"/a/0/1/9",dsBoundlessLastSpecies,7);
  }catch(const std::exception& e){std::fprintf(stderr,"Boundless Black 2 tables: %s\n",e.what());o.species.clear();}
  return o;
}

namespace {
// Sacred Gold / Storm Silver's GUIDE. Drayano's hacks keep HeartGold / SoulSilver's formats and only change what's in them,
// so it's Origin HeartGold's read on a packed ARM9:
//  - the map headers (540 of 24 bytes: the wild set a u8 at 0, 0xFF none; the scripts bank at 6, the events bank at 16)
//    in the unpacked ARM9, at retail's 0xF6BE0, or else wherever 540 records' scripts and events banks all fit the cart's
//    archives and over a hundred of their wild sets do;
//  - the wild sets in HeartGold's 196-byte format: Sacred Gold's in /a/0/3/7 (gs_enc_data), Storm Silver's in /a/1/3/6
//    (ss_enc_data), as retail HeartGold and SoulSilver keep them; trdata / trpoke (/a/0/5/5, /a/0/5/6) at retail's trainer ids;
//  - the item balls (retail's item scripts, scr_seq 141) and the hidden items: retail's table { u16 item, u8 count, u8,
//    u16, u16 index } (flags 800 + index), where Origin HeartGold's layout puts it or found past the map headers.
// Each part that fails only costs itself.
void sacred_guide(DsOrigin& o,const Bytes& rom){
  Bytes arm9;
  size_t headers=0;
  try{
    arm9=nds_arm9(rom,u32(rom,0x20),u32(rom,0x2C),u32(rom,0x28));
    const bool stormSilver=rom.size()>0x0F && rom[0x0C]=='I' && rom[0x0D]=='P' && rom[0x0E]=='G';
    const auto sets=file(rom,stormSilver?"/a/1/3/6":"/a/0/3/7"),events=file(rom,"/a/0/3/2"),scripts=file(rom,"/a/0/1/2");
    const unsigned setCount=u16(sets,24),eventCount=u16(events,24),scriptCount=u16(scripts,24);
    const auto fits=[&](size_t at){
      if(at+540*24>arm9.size())return false;
      int wild=0;
      for(size_t i=0;i<540;++i){
        const size_t h=at+i*24;
        if(u16(arm9,h+16)>=eventCount || u16(arm9,h+6)>=scriptCount)return false;
        wild+=arm9[h]<setCount;
      }
      return wild>100;
    };
    if(fits(0xF6BE0))headers=0xF6BE0;
    else for(size_t at=0;at+540*24<=arm9.size() && !headers;at+=4)if(fits(at))headers=at;
    if(!headers)throw std::runtime_error("no map headers");
    o.mapWild.resize(540);
    for(size_t i=0;i<o.mapWild.size();++i)o.mapWild[i]=arm9[headers+i*24];
    for(unsigned i=0;i<setCount;++i){
      auto set=member(sets,i);
      if(set.size()<196)set.resize(196,0);
      o.wildSets.push_back(std::move(set));
    }
  }catch(const std::exception& e){
    std::fprintf(stderr,"Sacred Gold guide: %s\n",e.what());o.mapWild.clear();o.wildSets.clear();return;
  }
  try{
    const auto trdata=file(rom,"/a/0/5/5"),trpoke=file(rom,"/a/0/5/6");
    for(unsigned i=0;i<std::min(u16(trdata,24),u16(trpoke,24));++i){
      o.trainers.push_back(member(trdata,i));
      o.trainerParties.push_back(member(trpoke,i));
    }
  }catch(const std::exception&){o.trainers.clear();o.trainerParties.clear();}
  // The hidden items: 231 entries { u16 item, u8 count, u8, u16, u16 index } (flags 800 + index), 0x730 past the map
  // headers' end as in Origin HeartGold's ARM9 (its headers 0xF37C4, its table 0xF7194); else the first run of 231
  // entries that all look like one (an item id under 1000, a count under 100, an index under 256, most items set).
  constexpr unsigned hiddenCount=231;
  const auto plausible=[&](size_t at){
    if(at+hiddenCount*8>arm9.size())return false;
    unsigned items=0;
    for(unsigned n=0;n<hiddenCount;++n){
      const size_t e=at+n*8;
      if(u16(arm9,e)>=1000 || arm9[e+2]>=100 || u16(arm9,e+6)>=256)return false;
      items+=u16(arm9,e)!=0;
    }
    return items>=hiddenCount*9/10;
  };
  size_t hidden=headers+540*24+0x730;
  if(!plausible(hidden)){
    hidden=0;
    for(size_t at=headers+540*24;at+hiddenCount*8<=arm9.size() && !hidden;at+=2)if(plausible(at))hidden=at;
  }
  field_items(o,rom,arm9,{headers,540,6,"/a/0/3/2","/a/0/1/2",141,0x29,hidden,hidden?hiddenCount:0,800,false});
}

// Blaze Black 2 / Volt White 2 Redux's GUIDE, as scripts/gen_gen5_guide.py reads retail Black 2 (FILES_B2W2): the zones
// (/a/0/1/2 member 0, 48 bytes each: the wild set in +0x14's bits 0-12, 0x1FFF none; the event file at +0x16), the wild
// sets (/a/1/2/7: one 0xE8-byte block, or four for spring, summer, autumn and winter), the trainers (/a/0/9/1 and
// /a/0/9/2) at retail's ids, and the item balls: a person (0x24 bytes after the 0x14-byte furniture) running script
// 7000 + n of /a/0/5/6 member 1240, which sets 0x800C to the item and 0x800D to the count; its hide flag at +8. Blaze
// Black's the same in Black's files (filesBW: the whole +0x14, the zone's own event file). Each part that fails only
// costs itself.
void redux_guide(DsOrigin& o,const Bytes& rom,const UnovaFiles& f){
  Bytes zones;
  try{
    zones=member(file(rom,"/a/0/1/2"),0);
    const auto sets=file(rom,f.wild);
    for(size_t z=0;z+48<=zones.size();z+=48){
      const unsigned set=u16(zones,z+0x14)&f.wildMask;
      o.mapWild.push_back(set==f.wildMask?0xFFFF:uint16_t(set));
    }
    for(unsigned i=0;i<u16(sets,24);++i)o.wildSets.push_back(member(sets,i));
  }catch(const std::exception& e){
    std::fprintf(stderr,"Redux guide: %s\n",e.what());o.mapWild.clear();o.wildSets.clear();return;
  }
  try{
    const auto trdata=file(rom,f.trdata),trpoke=file(rom,f.trpoke);
    for(unsigned i=0;i<std::min(u16(trdata,24),u16(trpoke,24));++i){
      o.trainers.push_back(member(trdata,i));
      o.trainerParties.push_back(member(trpoke,i));
    }
  }catch(const std::exception&){o.trainers.clear();o.trainerParties.clear();}
  try{
    const auto events=file(rom,f.events);
    const auto scripts=member(file(rom,f.scripts),f.balls);
    std::vector<size_t> starts;
    for(size_t p=0;p+4<=scripts.size() && u16(scripts,p)!=0xFD13;p+=4)starts.push_back(p+4+u32(scripts,p));
    const auto at=[&](size_t p,std::initializer_list<uint8_t> want){
      return p+want.size()<=scripts.size() && std::equal(want.begin(),want.end(),scripts.begin()+p);
    };
    const unsigned eventCount=u16(events,24);
    for(uint16_t zone=0;size_t(zone+1)*48<=zones.size();++zone){
      const unsigned ev=f.eventsByHeader?u16(zones,zone*48+0x16):zone;
      if(ev>=eventCount)continue;
      const auto d=member(events,ev);
      if(d.size()<8)continue;
      for(size_t i=0,p=8+d[4]*0x14;i<d[5] && p+0x24<=d.size();++i,p+=0x24){
        const unsigned script=u16(d,p+10);
        const uint16_t flag=u16(d,p+8);
        if(script<7000 || script>=7000+starts.size() || !flag)continue;
        const size_t s=starts[script-7000];
        if(at(s+2,{0x28,0,0x0C,0x80}) && at(s+8,{0x28,0,0x0D,0x80}) && s+14<=scripts.size())
          o.fieldItems.push_back({zone,u16(scripts,s+6),flag,uint8_t(u16(scripts,s+12)),false});
      }
    }
  }catch(const std::exception&){o.fieldItems.clear();}
}

// Boundless Black 2's Town Map places (NdsArt.boundlessTownMap): /a/0/8/5 member 1, a 54-byte record a place as Black
// 2's (zone, point +4 / +6, kind +0x16, arrival flag +0x1E, what shows it +0x20, 0xFFFF none), White Forest's (zone 424)
// left out as Black 2 does; a zone's place its own record, else its parent zone's (+0x18: a house, a cave's floors),
// else the first with the same place name. A failure costs only the Town Map.
void boundless_town_map(DsOrigin& o,const Bytes& rom){
  try{
    const auto zones=member(file(rom,"/a/0/1/2"),0);
    const auto town=member(file(rom,"/a/0/8/5"),1);
    const auto placeName=[&](int zone)->std::string{
      const unsigned place=size_t(zone)<o.zonePlaces.size()?o.zonePlaces[zone]:0xFFFF;
      return place<o.places.size()?o.places[place]:std::string();
    };
    for(size_t at=0;at+54<=town.size();at+=54){
      const int zone=u16(town,at);
      if(zone==424)continue;
      const int flag=u16(town,at+0x1E),shown=u16(town,at+0x20);
      const int place=size_t(zone)<o.zonePlaces.size()?o.zonePlaces[zone]:0;
      o.townPlaces.push_back({zone,place,int(u16(town,at+4)),int(u16(town,at+6)),int(u16(town,at+0x16)),
                              flag==0xFFFF?-1:flag,shown==0xFFFF?-1:shown});
    }
    const auto byZone=[&](int zone){
      for(size_t k=0;k<o.townPlaces.size();++k)if(o.townPlaces[k][0]==zone)return int(k);
      return -1;
    };
    const auto byPlace=[&](const std::string& name){
      for(size_t k=0;k<o.townPlaces.size() && !name.empty();++k)if(placeName(o.townPlaces[k][0])==name)return int(k);
      return -1;
    };
    const size_t count=zones.size()/48;
    o.townZones.assign(count,-1);
    for(size_t z=0;z<count;++z){
      int k=byZone(int(z));
      if(k<0)k=byZone(u16(zones,z*48+0x18));
      if(k<0)k=byPlace(placeName(int(z)));
      o.townZones[z]=int16_t(k);
    }
  }catch(const std::exception& e){
    std::fprintf(stderr,"Boundless Black 2 Town Map: %s\n",e.what());o.townPlaces.clear();o.townZones.clear();
  }
}
}

DsOrigin ds_read_sacred(const std::vector<uint8_t>& rom){
  // NdsArt.readSacredGold: HeartGold's message archive (species 237, moves 750, items 222), the personal records' types
  // at 6 / 7 and the move records' power at 3, type at 4. Gen 4's 17 types and chart are kept (v1.05 has no Fairy).
  DsOrigin o;
  o.lastSpecies=493;
  try{
    const auto messages=file(rom,"/a/0/2/7");
    o.species=dex_text(member(messages,237),false,600);
    o.moves=dex_text(member(messages,750),false,600);
    o.items=dex_text(member(messages,222),false,600);
    const auto personal=file(rom,"/a/0/0/2");
    o.speciesTypes.assign(494,{255,255});
    for(int id=1;id<=493;++id){
      try{const auto p=member(personal,id);if(p.size()>=8)o.speciesTypes[id]={p[6],p[7]};}catch(const std::exception&){}
    }
    const auto moves=file(rom,"/a/0/1/1");
    o.moveMeta.assign(std::max<size_t>(o.moves.size(),u16(moves,24)),{255,0});o.moveKinds.assign(o.moveMeta.size(),255);
    for(size_t id=1;id<o.moveMeta.size();++id){
      try{const auto m=member(moves,unsigned(id));if(m.size()>=5){o.moveMeta[id]={m[4],m[3]};o.moveKinds[id]=m[2]<=2?m[2]:255;}}catch(const std::exception&){}
    }
    sacred_guide(o,rom);
    cart_evolutions(o,rom,"/a/0/3/4",493,7);
  }catch(const std::exception& e){std::fprintf(stderr,"Sacred Gold tables: %s\n",e.what());o.species.clear();}
  return o;
}

DsOrigin ds_read_heartfelt(const std::vector<uint8_t>& rom){
  DsOrigin o;
  o.lastSpecies=dsHeartfeltLastSpecies;
  try{
    // HeartGold's message archive with its banks renumbered (species 237, moves 750, items 222), indexed by the
    // build's own ids.
    const auto messages=file(rom,"/a/0/2/7");
    o.species=dex_text(member(messages,237),false,4000);
    o.moves=dex_text(member(messages,750),false,4000);
    o.items=dex_text(member(messages,222),false,4000);
    // Personal records by species id, types at 6 / 7 (Fairy is 9); move records with the power at 3, the type at 4.
    const auto personal=file(rom,"/a/0/0/2");
    o.speciesTypes.assign(dsHeartfeltLastSpecies+1,{255,255});
    for(int id=1;id<=dsHeartfeltLastSpecies;++id){
      try{const auto p=member(personal,id);if(p.size()>=8)o.speciesTypes[id]={p[6],p[7]};}catch(const std::exception&){}
    }
    const auto moves=file(rom,"/a/0/1/1");
    o.moveMeta.assign(std::max<size_t>(o.moves.size(),u16(moves,24)),{255,0});o.moveKinds.assign(o.moveMeta.size(),255);
    for(size_t id=1;id<o.moveMeta.size();++id){
      try{const auto m=member(moves,unsigned(id));if(m.size()>=5){o.moveMeta[id]={m[4],m[3]};o.moveKinds[id]=m[2]<=2?m[2]:255;}}catch(const std::exception&){}
    }
    // The chart in overlay 130: retail's { attacker, defender, x10 } triples with Fairy's rows added, found by its
    // first triples (Normal on Rock and on Steel, 1/2), 0xFE before the foresight pair, 0xFF at the end.
    {
      if(u32(rom,0x54)<131*32)throw std::runtime_error("no overlay 130");
      const size_t id=u32(rom,u32(rom,0x50)+130*32+0x18);
      const size_t start=u32(rom,u32(rom,0x48)+id*8),end=std::min<size_t>(u32(rom,u32(rom,0x48)+id*8+4),rom.size());
      static const uint8_t first[6]={0,5,5,0,8,5};
      size_t at=start;
      while(at+6<=end && !std::equal(first,first+6,rom.begin()+at))++at;
      if(at+6>end)throw std::runtime_error("no type chart");
      o.chart.fill(4);
      for(;at+3<=end && rom[at]!=0xFF;at+=3){
        const uint8_t atk=rom[at],def=rom[at+1],x10=rom[at+2];
        if(atk<18 && def<18)o.chart[atk*18+def]=uint8_t(x10*4/10);
      }
    }
    // Each species' icon palette: /a/0/2/8 member 9, a byte per species id.
    o.iconPalettes=member(file(rom,"/a/0/2/8"),9);
    // GUIDE's wild encounters: HeartGold's 540 map headers, kept at retail's ARM9 0xF6BE0 (the encounter set first; all
    // 135 of Android's HeartGold map-to-set lines match), and /a/0/3/7's sets in HeartGold's 196-byte format with the
    // build's own species ids. A failure only costs the guide.
    try{
      constexpr size_t headers=0x4000+0xF6BE0;
      o.mapWild.resize(540);
      for(size_t i=0;i<o.mapWild.size();++i)o.mapWild[i]=rom.at(headers+i*24);
      const auto sets=file(rom,"/a/0/3/7");
      for(unsigned i=0;i<u16(sets,24);++i){
        auto set=member(sets,i);
        if(set.size()<196)set.resize(196,0);
        o.wildSets.push_back(std::move(set));
      }
    }catch(const std::exception&){o.mapWild.clear();o.wildSets.clear();}
    // NEXT BOSS: trdata (/a/0/5/5) and trpoke (/a/0/5/6) in hg-engine's format, retail's ids kept for the gym leaders,
    // the Elite Four and the champion. A failure only costs the boss list.
    try{
      const auto trdata=file(rom,"/a/0/5/5"),trpoke=file(rom,"/a/0/5/6");
      for(unsigned i=0;i<std::min(u16(trdata,24),u16(trpoke,24));++i){
        o.trainers.push_back(member(trdata,i));
        o.trainerParties.push_back(member(trpoke,i));
      }
    }catch(const std::exception&){o.trainers.clear();o.trainerParties.clear();}
    cart_evolutions(o,rom,"/a/0/3/4",dsHeartfeltLastSpecies,9);
  }catch(const std::exception& e){std::fprintf(stderr,"HeartFelt Gold tables: %s\n",e.what());o.species.clear();}
  return o;
}

DsOrigin ds_read_renegade(const std::vector<uint8_t>& rom){
  DsOrigin o;
  try{
    // Its own text (NdsArt.readNames' NAMES_PLATINUM): new moves in old slots, renamed items, mixed-case species.
    const auto messages=file(rom,"/msgdata/pl_msg.narc");
    o.species=dex_text(member(messages,412),false,4000);
    o.moves=dex_text(member(messages,647),false,4000);
    o.items=dex_text(member(messages,392),false,4000);
    // NdsArt.readRenegade: pl_personal.narc's types at 6 / 7 (Fairy is 9), pl_waza_tbl.narc's power at 3, type at 4.
    const auto personal=file(rom,"/poketool/personal/pl_personal.narc");
    const size_t speciesCount=u16(personal,24);
    o.speciesTypes.assign(speciesCount,{255,255});
    for(size_t id=1;id<speciesCount;++id){
      try{const auto p=member(personal,unsigned(id));if(p.size()>=8)o.speciesTypes[id]={p[6],p[7]};}catch(const std::exception&){}
    }
    const auto moves=file(rom,"/poketool/waza/pl_waza_tbl.narc");
    o.moveMeta.assign(std::max<size_t>(o.moves.size(),u16(moves,24)),{255,0});o.moveKinds.assign(o.moveMeta.size(),255);
    for(size_t id=1;id<o.moveMeta.size();++id){
      try{const auto m=member(moves,unsigned(id));if(m.size()>=5){o.moveMeta[id]={m[4],m[3]};o.moveKinds[id]=m[2]<=2?m[2]:255;}}catch(const std::exception&){}
    }
    // The chart in overlay 21 (RenegadePlatinum.TYPE_CHART_OFFSET; the build is pinned by its signature): { attacker,
    // defender, x10 } triples, 0xFE before the foresight pair, 0xFF at the end. In quarters as the core keeps it.
    o.chart.fill(4);
    for(size_t at=0x2AFC00;at+3<=rom.size() && at<0x2AFC00+0x400 && rom[at]!=0xFF;at+=3){
      const uint8_t atk=rom[at],def=rom[at+1],x10=rom[at+2];
      if(atk<18 && def<18)o.chart[atk*18+def]=uint8_t(x10*4/10);
    }
    // sTMHMMoves (TM01..TM92, HM01..HM08) and sPokemonIconPaletteIndex from the uncompressed ARM9.
    for(int i=0;i<100;++i)o.machines[i]=u16(rom,0x4000+0xF0BFC+i*2);
    o.iconPalettes.assign(rom.begin()+0x4000+0xF0780,rom.begin()+0x4000+0xF0780+0x21C);
    // GUIDE: the map headers (593 of 24 bytes in the ARM9 at retail's 0xE601C, the encounter set a u16 at +14, 0xFFFF
    // none), pl_enc_data.narc's sets (Platinum's 424-byte record; the hack trims some to 380, no super rod) and the
    // trainers (trdata / trpoke, retail's ids kept for the gym leaders, the Elite Four and the champion). A failure
    // only costs the guide.
    try{
      constexpr size_t headers=0x4000+0xE601C;
      o.mapWild.resize(593);
      for(size_t i=0;i<o.mapWild.size();++i)o.mapWild[i]=u16(rom,headers+i*24+14);
      const auto sets=file(rom,"/fielddata/encountdata/pl_enc_data.narc");
      for(unsigned i=0;i<u16(sets,24);++i){
        auto set=member(sets,i);
        if(set.size()<424)set.resize(424,0);
        o.wildSets.push_back(std::move(set));
      }
      const auto trdata=file(rom,"/poketool/trainer/trdata.narc"),trpoke=file(rom,"/poketool/trainer/trpoke.narc");
      for(unsigned i=0;i<std::min(u16(trdata,24),u16(trpoke,24));++i){
        o.trainers.push_back(member(trdata,i));
        o.trainerParties.push_back(member(trpoke,i));
      }
    }catch(const std::exception&){o.mapWild.clear();o.wildSets.clear();o.trainers.clear();o.trainerParties.clear();}
    // GUIDE's items (field_items): Platinum's events and scripts, its item scripts in scr_seq 404 (setvar is 0x28), the
    // hidden item table at ARM9 0xEA378 (257 entries, flags 730 + index, as retail Platinum's guide data has them).
    field_items(o,rom,rom,{0x4000+0xE601C,593,4,"/fielddata/eventdata/zone_event.narc","/fielddata/script/scr_seq.narc",404,
                       0x28,0x4000+0xEA378,257,730,false});
    cart_evolutions(o,rom,"/poketool/personal/evo.narc",493,7);
  }catch(const std::exception& e){std::fprintf(stderr,"Renegade Platinum tables: %s\n",e.what());o.species.clear();}
  return o;
}

DsDexArt ds_dex_art(const std::vector<uint8_t>& rom,DsGame game){
  DsDexArt art;
  if(game==DsGame::Unsupported)return art;
  if(game==DsGame::Johto && ds_origin()){
    // NdsArt.dexOrigin: HeartGold's archives grown to the National Dex's 1025, the text banks renumbered, its own
    // fronts (/data/pokepic_m.narc), its machines' fit rule (/data/tutor_moves.narc); no regional dex.
    constexpr int count=dsOriginLastNational;
    try{
      const auto personal=file(rom,"/a/0/0/2");
      Bytes heights,weights;
      try{const auto zukan=file(rom,"/a/0/7/4");heights=member(zukan,0);weights=member(zukan,1);}catch(const std::exception&){}
      std::vector<DsDexDetails> details(count+1);
      for(int species=1;species<=count;++species){
        const auto record=member(personal,species);
        if(record.size()<0x1c)continue;
        auto& entry=details[species];
        std::copy_n(record.begin(),6,entry.stats.begin());
        if(record[0x13]<6)entry.growth=record[0x13];
        if(size_t(species*4+4)<=std::min(heights.size(),weights.size())){
          entry.heightDm=u32(heights,species*4);entry.weightHg=u32(weights,species*4);
        }
      }
      art.details=std::move(details);
      const auto messages=file(rom,"/a/0/2/7");
      auto descriptions=dex_text(member(messages,791),false,count);
      auto categories=dex_text(member(messages,803),false,count);
      for(size_t i=1;i<art.details.size();++i){
        if(i<descriptions.size())art.details[i].description=std::move(descriptions[i]);
        if(i<categories.size())art.details[i].category=std::move(categories[i]);
      }
    }catch(const std::exception&){}
    try{art.pictures=file(rom,"/data/pokepic_m.narc");}catch(const std::exception&){}
    try{art.learnsets=file(rom,"/a/0/3/3");}catch(const std::exception&){}
    try{art.tutors=file(rom,"/data/tutor_moves.narc");}catch(const std::exception&){}
    try{
      const auto evo=file(rom,"/a/0/3/4");
      for(int species=1;species<=count;++species){
        const auto record=member(evo,species);
        for(size_t i=0;i+6<=record.size() && i<60;i+=6){
          const int method=u16(record,i),param=u16(record,i+2),to=u16(record,i+4);
          if(method && to>0 && to<=count && to!=species)art.evolutions.push_back({species,to,method,param});
        }
      }
    }catch(const std::exception&){}
    return art;
  }
  if(game==DsGame::Johto && ds_heartfelt()){
    // HeartFelt Gold (hg-engine): HeartGold's archives grown to its 1534 species ids (Gen 5 on sit at national + 50,
    // 494..543 the egg and blanks, past national 1025 the forms), retail's text banks (descriptions 803, categories
    // 816; the US heights and weights as text in 814 / 812), retail's encrypted fronts (6 a species in /a/0/0/4), its
    // evolutions 9 to a 56-byte record, and its learnsets one flat table (ds_level_moves). Its machine compatibility
    // isn't in the personal records but in hg-engine's code addons (/a/0/2/8): member 14 the learnsets (a bit per
    // machine, rounded up to words, by species id) and member 20 the machines' moves.
    constexpr int count=dsHeartfeltLastSpecies;
    try{
      const auto personal=file(rom,"/a/0/0/2");
      Bytes heights,weights;
      try{const auto zukan=file(rom,"/a/0/7/4");heights=member(zukan,0);weights=member(zukan,1);}catch(const std::exception&){}
      const auto messages=file(rom,"/a/0/2/7");
      std::vector<std::string> heightText,weightText;
      try{heightText=dex_text(member(messages,814),false,count);weightText=dex_text(member(messages,812),false,count);}
      catch(const std::exception&){}
      const auto numbers=[](const std::string& text){
        std::vector<int> out;
        for(size_t i=0;i<text.size();){
          if(text[i]<'0' || text[i]>'9'){++i;continue;}
          int n=0;
          while(i<text.size() && text[i]>='0' && text[i]<='9')n=n*10+(text[i++]-'0');
          out.push_back(n);
        }
        return out;
      };
      std::vector<DsDexDetails> details(count+1);
      for(int species=1;species<=count;++species){
        const auto record=member(personal,species);
        if(record.size()<0x1c)continue;
        auto& entry=details[species];
        std::copy_n(record.begin(),6,entry.stats.begin());
        if(record[0x13]<6)entry.growth=record[0x13];
        if(species<=493 && size_t(species*4+4)<=std::min(heights.size(),weights.size())){
          entry.heightDm=u32(heights,species*4);entry.weightHg=u32(weights,species*4);
        }else{
          // "2'04"" and "15.2 lbs." to decimetres and hectograms.
          const auto h=size_t(species)<heightText.size()?numbers(heightText[species]):std::vector<int>{};
          const auto w=size_t(species)<weightText.size()?numbers(weightText[species]):std::vector<int>{};
          if(h.size()==2)entry.heightDm=int(((h[0]*12+h[1])*2.54+5)/10);
          if(w.size()==2)entry.weightHg=int((w[0]+w[1]/10.0)*4.5359237+0.5);
        }
      }
      art.details=std::move(details);
      auto descriptions=dex_text(member(messages,803),false,count);
      auto categories=dex_text(member(messages,816),false,count);
      for(size_t i=1;i<art.details.size();++i){
        if(i<descriptions.size())art.details[i].description=std::move(descriptions[i]);
        if(i<categories.size())art.details[i].category=std::move(categories[i]);
      }
      // The list in National Dex order: index n holds national n's species id (index 0 unused, as read_regional's).
      art.regional.push_back(0);
      for(int id=1;id<=493;++id)art.regional.push_back(id);
      for(int id=544;id<=dsHeartfeltLastNationalId;++id)art.regional.push_back(id);
    }catch(const std::exception&){}
    try{art.pictures=file(rom,"/a/0/0/4");}catch(const std::exception&){}
    try{art.learnsets=member(file(rom,"/a/0/3/3"),0);}catch(const std::exception&){}
    try{
      const auto addons=file(rom,"/a/0/2/8");
      art.machineBits=member(addons,14);
      const auto moves=member(addons,20);
      for(size_t i=0;i+2<=moves.size();i+=2)art.machineMoves.push_back(u16(moves,i));
    }catch(const std::exception&){art.machineBits.clear();art.machineMoves.clear();}
    try{
      const auto evo=file(rom,"/a/0/3/4");
      for(int species=1;species<=count;++species){
        const auto record=member(evo,species);
        for(size_t i=0;i+6<=record.size() && i<54;i+=6){
          const int method=u16(record,i),param=u16(record,i+2),to=u16(record,i+4);
          if(method && to>0 && to<=count && to!=species)art.evolutions.push_back({species,to,method,param});
        }
      }
    }catch(const std::exception&){}
    return art;
  }
  if(const DsOrigin* b=ds_unova_sequel(game) && !ds_redux()?ds_boundless():nullptr){
    // Boundless Black 2 (NdsArt.dexBlack on boundlessFiles): Black 2's archives grown to its 1085 species ids, retail's
    // 1..649 and the added 710..1085 (650..709 the egg and retail's forms); the added species' categories (bank 464)
    // from line 650 and descriptions (bank 442) from line 733, their fronts (/a/0/0/4, 20 members each) from member
    // 15065, each in species id order. The list is the National Dex: index n the species of National Dex number n.
    constexpr int count=dsBoundlessLastSpecies,first=dsBoundlessFirstNew;
    const auto listed=[](int species){return species<650 || species>=first;};
    try{
      const auto personal=file(rom,"/a/0/1/6");
      std::vector<DsDexDetails> details(count+1);
      for(int species=1;species<=count;++species){
        if(!listed(species))continue;
        const auto record=member(personal,species);
        if(record.size()<0x28+13)continue;
        auto& entry=details[species];
        std::copy_n(record.begin(),6,entry.stats.begin());
        if(record[0x15]<6)entry.growth=record[0x15];
        std::copy_n(record.begin()+0x28,entry.machineBits.size(),entry.machineBits.begin());
        entry.hasMachines=b->machines[0]>0;
        entry.heightDm=u16(record,0x24);entry.weightHg=u16(record,0x26);
      }
      const auto messages=file(rom,"/a/0/0/2");
      const auto descriptions=dex_text(member(messages,442),true,4000);
      const auto categories=dex_text(member(messages,464),true,4000);
      for(int species=1;species<=count;++species){
        if(!listed(species))continue;
        const size_t d=species>=first?size_t(733+species-first):size_t(species),c=species>=first?size_t(650+species-first):size_t(species);
        if(d<descriptions.size())details[species].description=descriptions[d];
        if(c<categories.size())details[species].category=categories[c];
      }
      // A form's growth and machines are its own record's (the DEX lists species, so it has no page).
      if(!b->forms.empty())details.resize(dsBoundlessLastForm+1);
      for(const auto& f:b->forms){
        const auto record=member(personal,f[1]);
        if(record.size()<0x28+13)continue;
        auto& entry=details[f[1]];
        std::copy_n(record.begin(),6,entry.stats.begin());
        if(record[0x15]<6)entry.growth=record[0x15];
        std::copy_n(record.begin()+0x28,entry.machineBits.size(),entry.machineBits.begin());
        entry.hasMachines=b->machines[0]>0;
      }
      art.details=std::move(details);
      art.regional.assign(dsBoundlessLastNational+1,0);
      for(int species=1;species<=count && size_t(species)<b->national.size();++species){
        const int n=b->national[species];
        if(listed(species) && n>0 && n<=dsBoundlessLastNational && !art.regional[n])art.regional[n]=species;
      }
    }catch(const std::exception&){}
    try{art.pictures=file(rom,"/a/0/0/4");}catch(const std::exception&){}
    try{art.learnsets=file(rom,"/a/0/1/8");}catch(const std::exception&){}
    try{
      const auto evo=file(rom,"/a/0/1/9");
      for(int species=1;species<=count;++species){
        if(!listed(species))continue;
        const auto record=member(evo,species);
        for(size_t i=0;i+6<=record.size() && i<42;i+=6){
          const int method=u16(record,i),param=u16(record,i+2),to=u16(record,i+4);
          if(method && to>0 && to<=count && to!=species)art.evolutions.push_back({species,to,method,param});
        }
      }
      // The trade pair (method 7) keeps 0 as its partner, as retail's does.
      std::vector<int> pair;
      for(const auto& link:art.evolutions)
        if(link.method==7 && std::find(pair.begin(),pair.end(),link.from)==pair.end())pair.push_back(link.from);
      if(pair.size()==2)for(auto& link:art.evolutions)
        if(link.method==7 && !link.param)link.param=link.from==pair[0]?pair[1]:pair[0];
    }catch(const std::exception&){}
    return art;
  }
  const bool unova=ds_unova(game),johto=game==DsGame::Johto;
  // Diamond / Pearl (ds_set_diamond): pret/pokediamond's file system (filesystem.mk): Pearl's personal records apart,
  // the dex data in zukan_data, the Sinnoh numbers in pokezukan, msg's 615 / 616 descriptions (Diamond's, Pearl's)
  // and 621 categories.
  const bool dp=game==DsGame::Platinum && ds_diamond();
  const int count=unova?649:493;
  try{
    // The same archives and member indices used by Android's NdsArt.kt.
    const auto personal=file(rom,unova?"/a/0/1/6":johto?"/a/0/0/2":
                         dp?(ds_diamond()==2?"/poketool/personal_pearl/personal.narc":"/poketool/personal/personal.narc"):
                         "/poketool/personal/pl_personal.narc");
    Bytes heights,weights;
    if(!unova){
      try{
        const auto zukan=file(rom,johto?"/a/0/7/4":dp?"/application/zukanlist/zkn_data/zukan_data.narc":
                              "/application/zukanlist/zkn_data/zukan_data_gira.narc");
        heights=member(zukan,0);weights=member(zukan,1);
      }catch(const std::exception&){}
    }
    std::vector<DsDexDetails> details(count+1);
    for(int species=1;species<=count;++species){
      const auto record=member(personal,species);
      if(record.size()<6)throw std::runtime_error("short personal record");
      auto& entry=details[species];
      std::copy_n(record.begin(),6,entry.stats.begin());
      const size_t growthOffset=unova?0x15:0x13;
      if(record.size()>growthOffset && record[growthOffset]<6)entry.growth=record[growthOffset];
      const size_t machineOffset=unova?0x28:0x1c;
      if(record.size()>=machineOffset+entry.machineBits.size()){
        std::copy_n(record.begin()+machineOffset,entry.machineBits.size(),entry.machineBits.begin());
        entry.hasMachines=true;
      }
      if(unova && record.size()>=0x28){
        entry.heightDm=u16(record,0x24);entry.weightHg=u16(record,0x26);
      }else if(!unova && size_t(species*4+4)<=std::min(heights.size(),weights.size())){
        entry.heightDm=u32(heights,species*4);entry.weightHg=u32(weights,species*4);
      }
    }
    art.details=std::move(details);
    const auto numbers=unova?member(personal,ds_unova_sequel(game)?709:668):
      member(file(rom,johto?"/a/1/3/8":dp?"/poketool/pokezukan.narc":"/poketool/pl_pokezukan.narc"),0);
    read_regional(art,numbers,unova,count);
  }catch(const std::exception&){}
  if(!art.details.empty()){
    try{
      const auto messages=file(rom,unova?"/a/0/0/2":johto?"/a/0/2/7":dp?"/msgdata/msg.narc":"/msgdata/pl_msg.narc");
      const bool soulSilver=johto && rom.size()>0x0e && rom[0x0d]=='P' && rom[0x0e]=='G';
      const bool sequel=ds_unova_sequel(game);
      const int description=sequel?442:unova?(game==DsGame::White?236:235):johto?(soulSilver?804:803):
                            dp?(ds_diamond()==2?616:615):706;
      const int category=sequel?464:unova?260:johto?816:dp?621:711;
      auto descriptions=dex_text(member(messages,description),unova,count);
      auto categories=dex_text(member(messages,category),unova,count);
      for(size_t i=1;i<art.details.size();++i){
        if(i<descriptions.size())art.details[i].description=std::move(descriptions[i]);
        if(i<categories.size())art.details[i].category=std::move(categories[i]);
      }
    }catch(const std::exception&){}
  }
  try{art.pictures=file(rom,unova||johto?"/a/0/0/4":dp?"/poketool/pokegra/pokegra.narc":"/poketool/pokegra/pl_pokegra.narc");}
  catch(const std::exception&){}
  try{art.learnsets=file(rom,unova?"/a/0/1/8":johto?"/a/0/3/3":"/poketool/personal/wotbl.narc");}
  catch(const std::exception&){}
  try{
    const auto evo=file(rom,unova?"/a/0/1/9":johto?"/a/0/3/4":"/poketool/personal/evo.narc");
    std::vector<DsDexEvolution> entries;
    for(int species=1;species<=count;++species){
      const auto record=member(evo,species);
      for(size_t i=0;i+6<=record.size() && i<42;i+=6){
        const int method=u16(record,i),param=u16(record,i+2),to=u16(record,i+4);
        if(method && to>0 && to<=count && to!=species)entries.push_back({species,to,method,param});
      }
    }
    if(unova){
      // The two Gen 5 trade-pair species are stored without their partner ID.
      std::vector<int> pair;
      for(const auto& link:entries)
        if(link.method==7 && std::find(pair.begin(),pair.end(),link.from)==pair.end())pair.push_back(link.from);
      if(pair.size()==2)for(auto& link:entries)
        if(link.method==7 && !link.param)link.param=link.from==pair[0]?pair[1]:pair[0];
    }
    art.evolutions=std::move(entries);
  }catch(const std::exception&){}
  return art;
}

std::vector<DsDexEvolution> ds_dex_evolutions(const DsDexArt& art,int species){
  std::vector<DsDexEvolution> links;
  for(const auto& evo:art.evolutions)
    if(evo.from==species || evo.to==species)links.push_back(evo);
  return links;
}

int ds_heartfelt_learnset_stride(const std::vector<uint8_t>& table){
  // 164 bytes (41 moves) in the 1.0.15 build, its table a whole number of them with species 1's list starting there on a
  // level 1 move; else 136 (34 moves), an earlier build's. NdsArt.heartfeltLearnsetStride on Android.
  for(const size_t stride:{size_t(164),size_t(136)})
    if(table.size()>=2*stride && table.size()%stride==0 && u16(table,stride)!=0xffff && u16(table,stride+2)==1)return int(stride);
  return 136;
}

std::vector<DsDexMove> ds_level_moves(const DsDexArt& art,DsGame game,int species){
  std::vector<DsDexMove> moves;
  const bool unova=ds_unova(game);
  if(game==DsGame::Johto && ds_origin()){
    // { u16 level, u16 move } to a level of 0xFFFF.
    if(species<=0 || species>dsOriginLastNational)return moves;
    try{
      const auto record=member(art.learnsets,species);
      for(size_t i=0;i+4<=record.size();i+=4){
        const int level=u16(record,i),move=u16(record,i+2);
        if(level==0xffff)break;
        if(move && level<=100)moves.push_back({level,move});
      }
    }catch(const std::exception&){}
    return moves;
  }
  if(game==DsGame::Johto && ds_heartfelt()){
    // HeartFelt Gold: /a/0/3/3's one member, { u16 move, u16 level } to a move of 0xFFFF, a fixed number a species id
    // (ds_heartfelt_learnset_stride).
    const size_t stride=size_t(ds_heartfelt_learnset_stride(art.learnsets));
    if(species<=0 || species>dsHeartfeltLastSpecies || size_t(species+1)*stride>art.learnsets.size())return moves;
    for(size_t i=size_t(species)*stride,end=i+stride;i<end;i+=4){
      const int move=u16(art.learnsets,i),level=u16(art.learnsets,i+2);
      if(move==0xffff)break;
      if(move && level<=100)moves.push_back({level,move});
    }
    return moves;
  }
  const bool boundless=ds_unova_sequel(game) && ds_boundless() && !ds_redux();  // species ids to 1085, then its forms'
  if(species<=0 || species>(boundless?dsBoundlessLastForm:unova?649:493))return moves;
  try{
    const auto record=member(art.learnsets,species);
    const size_t stride=unova?4:2;
    for(size_t i=0;i+stride<=record.size();i+=stride){
      const int word=u16(record,i);
      if(word==0xffff)break;
      const int move=unova?word:word&0x1ff,level=unova?u16(record,i+2):word>>9;
      if(move && level<=100)moves.push_back({level,move});
    }
  }catch(const std::exception&){}
  return moves;
}

std::vector<DsDexMachine> ds_dex_machines(const DsDexArt& art,DsGame game,int species){
  std::vector<DsDexMachine> machines;
  const bool unova=ds_unova(game);
  if(const DsOrigin* origin=game==DsGame::Johto?ds_origin():nullptr){
    if(species<=0 || species>dsOriginLastNational)return machines;
    const auto levelMoves=ds_level_moves(art,game,species);
    // A machine fits as its party menu checks: its move in the species' tutor list or level-up moves, RETURN anyone,
    // MEW every one. TM01 .. TM130, then HM01 .. HM08.
    std::vector<int> teachable;
    try{
      const auto list=member(art.tutors,species);
      for(size_t i=0;i+2<=list.size();i+=2)if(u16(list,i)!=0xffff)teachable.push_back(u16(list,i));
    }catch(const std::exception&){}
    for(const auto& m:levelMoves)teachable.push_back(m.move);
    auto add=[&](bool hm,int number,int move){
      if(move && (species==151 || move==216 || std::find(teachable.begin(),teachable.end(),move)!=teachable.end()))
        machines.push_back({hm,number,move});
    };
    for(int i=0;i<92;++i)add(false,i+1,origin->machines[i]);
    for(int i=0;i<38;++i)add(false,93+i,origin->machines[100+i]);
    for(int i=0;i<8;++i)add(true,i+1,origin->machines[92+i]);
    return machines;
  }
  const bool heartfelt=game==DsGame::Johto && ds_heartfelt();
  const DsOrigin* boundless=ds_unova_sequel(game) && !ds_redux()?ds_boundless():nullptr;
  if(species<=0 || species>(boundless?dsBoundlessLastForm:unova?649:heartfelt?dsHeartfeltLastSpecies:493))return machines;
  // HeartFelt Gold: hg-engine's machine order is TM01..TM92, HM01..HM08, then HM07's Dive, TM00, TM93..TM100 and the
  // newer TMs and TRs past them; the DEX lists the TM01..TM100 and HM01..HM08 a species fits.
  if(heartfelt && art.machineMoves.size()>=110){
    const size_t stride=(art.machineMoves.size()+31)/32*4,at=size_t(species)*stride;
    const auto fits=[&](size_t i){return at+i/8<art.machineBits.size() && (art.machineBits[at+i/8]>>(i%8))&1;};
    const auto add=[&](size_t i,bool hm,int number){if(fits(i))machines.push_back({hm,number,art.machineMoves[i]});};
    for(size_t i=0;i<92;++i)add(i,false,int(i)+1);
    for(size_t i=102;i<110;++i)add(i,false,int(i)-9);
    for(size_t i=92;i<100;++i)add(i,true,int(i)-91);
  }
  if(size_t(species)<art.details.size() && art.details[species].hasMachines){
    const auto& bits=art.details[species].machineBits;
    const auto* renegade=game==DsGame::Platinum?ds_renegade():nullptr;
    const int* moves=boundless && boundless->machines[0]>0?boundless->machines.data():unova?pd_ds_data::tmMovesBlack:
      game==DsGame::Johto?pd_ds_data::tmMovesHeartGold:renegade?renegade->machines.data():pd_ds_data::tmMovesPlatinum;
    const int total=unova?101:100,tmCount=unova?95:92;
    for(int i=0;i<total;++i){
      if(!(bits[i/8]&(1u<<(i%8))))continue;
      const bool hm=i>=tmCount;
      machines.push_back({hm,hm?i-tmCount+1:i+1,moves[i]});
    }
  }
  return machines;
}
DsDexMachine ds_item_machine(const DsDexArt* art,DsGame game,int item){
  const bool unova=ds_unova(game);
  const DsOrigin* origin=game==DsGame::Johto?ds_origin():nullptr;
  // TM01..TM92 are items 328..419 and HM01.. 420 on; Gen 5's TM93..TM95 618..620, Origin HeartGold's TM93..TM130 537..574.
  bool hm=false;int number=0;
  if(item>=328 && item<=419)number=item-327;
  else if(item>=420 && item<=(unova?425:427)){hm=true;number=item-419;}
  else if(unova && item>=618 && item<=620)number=93+item-618;
  else if(origin && item>=537 && item<537+38)number=93+item-537;
  else return {false,0,0};
  int move=0;
  if(origin)move=hm?origin->machines[91+number]:number<=92?origin->machines[number-1]:origin->machines[7+number];
  else if(game==DsGame::Johto && ds_heartfelt() && art && art->machineMoves.size()>=110)
    move=art->machineMoves[hm?91+number:number-1];
  else{
    // The DEX's machine lists (ds_dex_machines): TM01..TM92 (Gen 5 TM95), then the HMs.
    const DsOrigin* boundless=ds_unova_sequel(game) && !ds_redux()?ds_boundless():nullptr;
    const auto* renegade=game==DsGame::Platinum?ds_renegade():nullptr;
    const int* moves=boundless && boundless->machines[0]>0?boundless->machines.data():unova?pd_ds_data::tmMovesBlack:
      game==DsGame::Johto?pd_ds_data::tmMovesHeartGold:renegade?renegade->machines.data():pd_ds_data::tmMovesPlatinum;
    move=moves[hm?(unova?95:92)+number-1:number-1];
  }
  return {hm,number,move};
}
int ds_machine_fits(const DsDexArt& art,DsGame game,int species,const DsDexMachine& machine){
  if(game==DsGame::Johto && ds_origin()){if(art.tutors.empty())return -1;}
  else if(game==DsGame::Johto && ds_heartfelt() && art.machineMoves.size()>=110){if(art.machineBits.empty())return -1;}
  else if(size_t(species)>=art.details.size() || !art.details[species].hasMachines)return -1;
  for(const auto& m:ds_dex_machines(art,game,species))if(m.hm==machine.hm && m.number==machine.number)return 1;
  return 0;
}
DsDexPage ds_dex_page(const DsDexArt& art,DsGame game,int species){
  DsDexPage page;
  const bool unova=ds_unova(game);
  if(game==DsGame::Johto && ds_origin()){
    if(species<=0 || species>dsOriginLastNational)return page;
    page.moves=ds_level_moves(art,game,species);
    page.machines=ds_dex_machines(art,game,species);
    // Its fronts: eight members a species, the front first (160 x 80, linear, both frames), its palette next.
    try{
      const auto pal=palette(member(art.pictures,species*8+1));
      const auto chars=tiles(member(art.pictures,species*8));
      if(pal.size()<16 || chars.size()<6400)return page;
      page.side=80;page.sprite.assign(80*80,0);
      for(int y=0;y<80;++y)for(int x=0;x<80;++x){
        const int color=(chars[y*80+x/2]>>(x%2*4))&15;
        if(color)page.sprite[y*80+x]=pal[color];
      }
    }catch(const std::exception&){page.sprite.clear();page.side=0;}
    return page;
  }
  const bool heartfelt=game==DsGame::Johto && ds_heartfelt();  // retail's fronts, to its 1534 species ids
  const DsOrigin* boundless=ds_unova_sequel(game) && !ds_redux()?ds_boundless():nullptr;  // its fronts past retail's
  if(species<=0 || species>(boundless?dsBoundlessLastSpecies:unova?649:heartfelt?dsHeartfeltLastSpecies:493))return page;
  page.machines=ds_dex_machines(art,game,species);
  page.moves=ds_level_moves(art,game,species);
  try{
    // Boundless Black 2's added species: 20 members each from member 15065 (BoundlessBlack2.frontMember).
    const int base=boundless && species>=dsBoundlessFirstNew?15065+(species-dsBoundlessFirstNew)*20:species*(unova?20:6);
    const auto pal=palette(member(art.pictures,base+(unova?18:4)));
    if(pal.size()<16)return page;
    Bytes chars;
    // Try the primary picture, then the alternate gender slot if it is empty.
    for(int id : {unova?0:3,unova?1:2}){
      try{
        auto image=member(art.pictures,base+id);
        if(unova)image=unpack_picture(image);
        chars=tiles(image);
        if(chars.size()>=(unova?4608:6400))break;
      }catch(const std::exception&){chars.clear();}
    }
    const int side=unova?96:80;
    if(chars.size()<(unova?4608:6400))return page;
    page.sprite.resize(side*side);
    page.side=side;
    if(unova){
      constexpr int blocks[][4]={{0,0,64,64},{64,0,32,64},{0,64,64,32},{64,64,32,32}};
      int tile=0;
      for(const auto& b:blocks)for(int ty=0;ty<b[3];ty+=8)for(int tx=0;tx<b[2];tx+=8,++tile)
        for(int y=0;y<8;++y)for(int x=0;x<8;++x){
          const int color=pixel(chars,tile,x,y);
          if(color)page.sprite[(b[1]+ty+y)*side+b[0]+tx+x]=pal[color];
        }
    }else{
      // Diamond / Pearl scramble from the other end (pokediamond's sub_02008A74): seeded by the last u16, back to the
      // first; Platinum and HeartGold from the first on.
      const bool backwards=game==DsGame::Platinum && ds_diamond();
      uint32_t seed=u16(chars,backwards?6398:0);
      for(int n=0;n<3200;++n){
        const int i=backwards?6398-2*n:2*n;
        const auto v=u16(chars,i)^uint16_t(seed);
        chars[i]=v;chars[i+1]=v>>8;
        seed=seed*1103515245u+24691u;
      }
      for(int y=0;y<side;++y)for(int x=0;x<side;++x){
        const int color=(chars[y*side+x/2]>>(x%2*4))&15;
        if(color)page.sprite[y*side+x]=pal[color];
      }
    }
  }catch(const std::exception&){page.sprite.clear();page.side=0;}
  return page;
}

std::vector<std::vector<uint32_t>> ds_party_icons(const std::vector<uint8_t>& rom,DsGame game){
  using namespace pd_ds_data;
  if(game==DsGame::Johto && ds_origin()){
    // NdsArt.extractOrigin: /data/pokeicon.narc, member 0 the palettes, 7 + 2 x species / form id each icon, 0xB49 the
    // egg's, the palette from the ARM9's table (OriginHeartGold.ICON_PALETTES_OFFSET).
    try{
      const auto narc=file(rom,"/data/pokeicon.narc");
      const auto pal=palette(member(narc,0));
      std::vector<std::vector<uint32_t>> icons(dsOriginEgg+1);
      for(int id=1;id<=dsOriginEgg;++id){
        try{
          const auto graphic=member(narc,id==dsOriginEgg?0xB49:7+2*id);
          const auto tile=slice(graphic,block(graphic,"RAHC")+32,512);
          const unsigned bank=id==dsOriginEgg?0:rom.at(0x4000+0xFF7FC+id);
          if((bank+1)*16>pal.size())continue;
          auto& icon=icons[id];icon.resize(32*32,0);
          for(int y=0;y<32;y++)for(int x=0;x<32;x++){
            const int v=pixel(tile,(y/8)*4+x/8,x%8,y%8);
            if(v)icon[y*32+x]=pal.at(bank*16+v);
          }
        }catch(const std::exception&){}
      }
      return icons;
    }catch(const std::exception& e){std::fprintf(stderr,"DS party art: %s\n",e.what());return {};}
  }
  try{
    const bool unova=ds_unova(game),sequel=ds_unova_sequel(game);
    const bool johto=game==DsGame::Johto;
    auto narc=file(rom,unova?"/a/0/0/7":johto?"/a/0/2/0":iconPath);
    auto pal=palette(member(narc,0));
    const int egg=ds_egg_icon(game);
    const auto* banks=sequel?sequelIconPalettes:unova?unovaIconPalettes:johto?johtoIconPalettes:iconPalettes;
    // HeartFelt Gold: 7 + id each icon to 1534 (494 the egg's, as in retail), with the build's own palette table.
    const auto* heartfelt=johto?ds_heartfelt():nullptr;
    // Boundless Black 2: its added species' icons too, member 8 + 2 x (species + 41) (BoundlessBlack2.iconNumber), each
    // in the palette its code's table names (ds_read_boundless).
    const auto* boundless=sequel && !ds_redux()?ds_boundless():nullptr;
    const int last=heartfelt?dsHeartfeltLastSpecies:boundless?dsBoundlessLastSpecies:egg;
    const bool forms=boundless && !boundless->formIcons.empty();
    std::vector<std::vector<uint32_t>> icons((forms?dsBoundlessLastForm:last)+1);
    for(int species=1;species<int(icons.size());species++){
      const std::array<uint16_t,3>* form=nullptr;
      if(boundless && ((species>egg && species<dsBoundlessFirstNew) || species>dsBoundlessLastSpecies)){
        for(const auto& f:boundless->formIcons)if(f[0]==species)form=&f;
        if(!form)continue;
      }
      const int icon=form?(*form)[1]:boundless && species>=dsBoundlessFirstNew?species+41:species;
      const int id=(sequel?8:unova||johto?7:iconBase)+(unova?2:1)*icon;
      Bytes tile;
      try {
        const auto graphic=member(narc,id);
        tile=johto||unova?slice(graphic,block(graphic,"RAHC")+32,512):tiles(graphic);
      }catch(const std::exception&){
        if(!johto&&!unova)throw;
        continue;
      }
      const auto* renegade=game==DsGame::Platinum?ds_renegade():nullptr;
      const auto* own=renegade?renegade:heartfelt?heartfelt:boundless;
      if(!form && own && size_t(species)>=own->iconPalettes.size() && species>egg)continue;
      const unsigned bank=form?(*form)[2]:own && size_t(species)<own->iconPalettes.size()?own->iconPalettes[species]:banks[species];
      if((bank+1)*16>pal.size())continue;
      auto& picture=icons[species];picture.resize(32*32,0);
      for(int y=0;y<32;y++)for(int x=0;x<32;x++){
        int v=pixel(tile,(y/8)*4+x/8,x%8,y%8);
        if(v)picture[y*32+x]=pal.at(bank*16+v);
      }
    }
    return icons;
  }catch(const std::exception& e){std::fprintf(stderr,"DS party art: %s\n",e.what());return {};}
}

std::vector<std::vector<uint32_t>> ds_hud_item_icons(const std::vector<uint8_t>& rom,DsGame game){
  using namespace pd_ds_data;
  const auto range=[](const auto& a){return std::pair{std::begin(a),std::end(a)};};
  const auto [first,last]=ds_unova_sequel(game)?range(sequelHudItemArt):ds_unova(game)?range(unovaHudItemArt):
    game==DsGame::Johto?range(johtoHudItemArt):range(platinumHudItemArt);
  const bool origin=game==DsGame::Johto && ds_origin();
  try {
    const auto narc=file(rom,ds_unova(game)?"/a/0/2/5":game==DsGame::Johto?"/a/0/1/8":"/itemtool/itemdata/item_icon.narc");
    const auto maxId=std::max_element(first,last,[](const auto& a,const auto& b){return a[0]<b[0];});
    std::vector<std::vector<uint32_t>> icons((*maxId)[0]+1);
    for(auto i=first;i!=last;++i){
      try {
        // Origin HeartGold's item archive has no index table: 2 x item + 2 the icon, + 3 its palette.
        const int id=(*i)[0];
        const auto pal=palette(member(narc,origin?2*id+3:(*i)[1]&0xffff));
        const auto graphic=member(narc,origin?2*id+2:(*i)[1]>>16);
        const auto tile=slice(graphic,block(graphic,"RAHC")+32,512);
        if(pal.size()<16)continue;
        auto& icon=icons[(*i)[0]];
        icon.resize(1024);
        for(int y=0;y<32;++y)for(int x=0;x<32;++x){
          const int v=pixel(tile,(y/8)*4+x/8,x%8,y%8);
          if(v)icon[y*32+x]=pal[v];
        }
      }catch(const std::exception&){}
    }
    return icons;
  }catch(const std::exception& e){std::fprintf(stderr,"DS HUD item art: %s\n",e.what());return {};}
}
