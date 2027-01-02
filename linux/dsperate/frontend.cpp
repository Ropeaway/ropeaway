// GPL-3.0. The SDL host's DS frontend, over whichever DS core the build has (ds_core.h: DSperate or melonDS); never
// used by mGBA.
#include "ds_core.h"
#include "../product.h"
#include "companion.h"
#include "data_gen.h"
#include "battle_view.h"
#include "display.h"
#include "map_art.h"
#include "pk_nds_field.h"
#include "pk_nds_shiny.h"
#include "../ds_ports.h"
#include "pk_nds_wide.h"
#include "ds_layout.h"
#include "touch_pieces.h"
#include "ds_band.h"
#include "ds_start.h"
#include "battle_strip.h"
#include "companion_ui.h"
#include "guide_view.h"
#include "map_view.h"
#include "retro_pad.h"
#include "../shader.h"
#include "../game_look.h"
#include "../slang.h"
#include "../backdrop.h"
#include "../wing_look.h"
#include "../wide_camera.h"
#include "../battle_cards.h"
#include "../battle_box.h"
#include "../qr.h"
#include "../second_screen.h"
#include "second_screen_ds.h"
#include <SDL.h>
#include <algorithm>
#include <cctype>
#include <sys/stat.h>
#include <filesystem>
#include <fstream>
#include <chrono>
#include <deque>
#include <ctime>
#include <cmath>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>
#endif
extern "C" {
#include "pd_sha1.h"
#include "pd_canvas.h"
#include "pd_style.h"
#include "pd_layout_pick.h"
#include "pd_png.h"
#include "pd_tables.h"
#include "pd_cheats.h"
#include "pd_romart.h"
#include "pd_pmd.h"
#include "ds_language.h"
#include "../quick_menu.h"
#include "../hud.h"
#include "../docked.h"
#include "../ra.h"
#include "pd_achievements.h"
#include "../ui_kit.h"
#include "../game_sheet.h"
#include "../autosave.h"
#include "../autosave_card.h"
#include "../game_name.h"
#include "pd_tr.h"
bool pocket_save_backup(const char*,time_t);
extern const char* pocket_backup_dir;
extern int pd_ds_xbox_layout;  // BUTTON LAYOUT XBOX, set by the host (outside the unnamed namespace, so it links)
}
extern "C" { extern int pd_ds_ui_size; extern int pd_ds_ui_size_docked; extern int pd_ds_theme; extern bool pd_ds_dark; }
extern "C" { extern int pd_ds_battle; extern int pd_ds_bt_details; extern int pd_ds_bt_sides; }  // BATTLE, below
// The handheld DS core's battle reader (linux/libretro-ds/battle_strip.cpp): the BATTLE tab's foe and matchup.
void ds_read_battle_companion(const PkNdsFieldGame*,uint32_t (*read32)(uint32_t),const uint8_t* ram,size_t ramSize,
                              const DsCompanion&,pd_snapshot&);  // UI SIZE, set by the host (main.c), defined below
namespace {
DsCore* active=nullptr;
uint32_t read32(uint32_t a){return active->read32(a);}
// RetroAchievements (ra.c): the console it reads, and its lines, shown one after another as this frontend's toast.
const uint8_t* ra_ram(void*,size_t* size){*size=active?active->mainRamSize():0;return active?active->mainRam():nullptr;}
const uint8_t* ra_dtcm(void*){return active?active->dtcm():nullptr;}
std::deque<std::string> raLines;
void ra_line(const char* s){std::fprintf(stderr,"%s\n",s);if(raLines.size()<6)raLines.push_back(s);}
void write32(uint32_t a,uint32_t v){active->write32(a,v);}
// The controller stylus's pointer (docked.h): a white ring in a black one, r pixels from the middle, filled red while
// R3 presses; drawn on the window over the touch screen, so it stays sharp at any scale.
void draw_stylus(SDL_Renderer* r,int cx,int cy,int radius,bool down){
  auto ring=[&](int rad,int width,uint32_t rgb){
    SDL_SetRenderDrawColor(r,uint8_t(rgb>>16),uint8_t(rgb>>8),uint8_t(rgb),255);
    for(int dy=-rad;dy<=rad;dy++)for(int dx=-rad;dx<=rad;dx++){
      const int d=dx*dx+dy*dy,in=std::max(0,rad-width);if(d<=rad*rad && (in==0 || d>in*in))SDL_RenderDrawPoint(r,cx+dx,cy+dy);
    }
  };
  const int w=std::max(2,radius/4);
  ring(radius+w,w,0);ring(radius,w,0xffffff);
  if(down){ring(radius-w,w,0);ring(radius-2*w,radius,0xe8403c);}  // pressing: filled red, seen on white and dark alike
  else{SDL_SetRenderDrawColor(r,0,0,0,255);SDL_Rect dot{cx-w/2-1,cy-w/2-1,w+2,w+2};SDL_RenderFillRect(r,&dot);
    SDL_SetRenderDrawColor(r,255,255,255,255);SDL_Rect in{cx-w/2,cy-w/2,w,w};SDL_RenderFillRect(r,&in);}
}
std::vector<uint8_t> read_file(const std::string& path){std::ifstream f(path,std::ios::binary);return {std::istreambuf_iterator<char>(f),{}};}
bool atomic_file(const std::string& path,const uint8_t* data,size_t size){
  std::string temp=path+".tmp";FILE* f=std::fopen(temp.c_str(),"wb");if(!f)return false;
  bool ok=std::fwrite(data,1,size,f)==size;
#ifdef _WIN32
  if(std::fflush(f) || _commit(_fileno(f)))ok=false;
#else
  if(std::fflush(f) || fsync(fileno(f)))ok=false;
#endif
  if(std::fclose(f))ok=false;
  // std::filesystem::rename replaces the file in one step on Windows too, where std::rename refuses an existing one.
  std::error_code ec;
  if(ok){std::filesystem::rename(temp,path,ec);if(!ec)return true;}
  std::remove(temp.c_str());return false;
}
// A DS state carries the cart's save memory, so loading one would write the state's (maybe older) save over the file.
// States never carry the save here, as the GBA host's don't: DsCore::loadState(keepBattery) puts back the battery save
// the console held before the load, still waiting for its flush if it was.
// DS LAYOUT's AUTO: no pick by hand, so the host's AUTO table (auto_layout.h) picks for the game and the window.
constexpr int DSL_AUTO=-1;
struct DsPrefs {
  bool bottom=false, resume=false, hud=true;
  int battle=0, layout=DSL_AUTO;
  int dockedLayout=DSL_AUTO;  // DS LAYOUT while DOCKED (docked.h): AUTO's TV pick, or the player's own
  int shader=POCKET_SHADER_OFF, colors=POCKET_COLORS_ORIGINAL;bool dim=false;  // SHADER / COLORS / DIM COMPANION (shader.h)
  bool wingLeft=false;  // WING SIDE: TOUCH IN WING's touch screen (and WINGS' party) in the left wing
  int touchGrow=0;  // TOUCH GROWS: TOUCH IN WING's tapped touch screen 0 OVER THE GAME, 1 BESIDE THE GAME (ds_wing_beside)
  bool edgeMenu=true;  // MENU AT THE EDGE: ONE SCREEN's column of the game's menu buttons (ds_start.h)
  int background=POCKET_BACKGROUND_AUTO;  // BACKGROUND (backdrop.h): -1 = BLACK (a DS window is mostly room round the screens)
  // TOUCH WINDOW: the touch screen in a window of its own, where it was last left (popW 0 = not placed yet).
  bool popout=false;int popX=0,popY=0,popW=0,popH=0;
  int resolution=1;  // DS RESOLUTION: the 3D at 1 (ORIGINAL) to 8 times the DS's pixels (melonDS's OpenGL renderer)
  bool operator!=(const DsPrefs& other)const{return resolution!=other.resolution || bottom!=other.bottom || resume!=other.resume || battle!=other.battle || hud!=other.hud || layout!=other.layout || dockedLayout!=other.dockedLayout || shader!=other.shader || colors!=other.colors || dim!=other.dim || wingLeft!=other.wingLeft || touchGrow!=other.touchGrow || edgeMenu!=other.edgeMenu || background!=other.background || popout!=other.popout || popX!=other.popX || popY!=other.popY || popW!=other.popW || popH!=other.popH;}
  int look()const{return background==POCKET_BACKGROUND_AUTO?POCKET_BACKGROUND_BLACK:pocket_background_resolve(background,true,false);}
};
DsPrefs load_prefs(const std::string& path){
  DsPrefs p;std::ifstream f(path);std::string line;bool moved=false;
  while(std::getline(f,line)){
    if(!line.empty() && line.back()=='\r')line.pop_back();
    if(line=="battle=0")p.battle=0;else if(line=="battle=1")p.battle=1;else if(line=="battle=2")p.battle=1;
    else if(line=="hud=1")p.hud=true;else if(line=="hud=0")p.hud=false;
    else if(line=="bottom=1")p.bottom=true;else if(line=="bottom=0")p.bottom=false;
    else if(line=="resume=1")p.resume=true;else if(line=="resume=0")p.resume=false;
    else if(line.rfind("layout=",0)==0){int v=std::atoi(line.c_str()+7);if(v>=DSL_AUTO && v<DSL_COUNT)p.layout=v;}
    else if(line.rfind("dockedlayout=",0)==0){int v=std::atoi(line.c_str()+13);if(v>=DSL_AUTO && v<DSL_COUNT)p.dockedLayout=v;}
    else if(line=="automoved=1")moved=true;
    else if(line.rfind("shader=",0)==0){int v=std::atoi(line.c_str()+7);if(v>=0 && v<POCKET_SHADERS)p.shader=v;}
    else if(line.rfind("colors=",0)==0){int v=std::atoi(line.c_str()+7);if(v>=0 && v<POCKET_COLORS_COUNT)p.colors=v;}
    else if(line=="dim=1")p.dim=true;else if(line=="dim=0")p.dim=false;
    else if(line=="wingside=1")p.wingLeft=true;else if(line=="wingside=0")p.wingLeft=false;
    else if(line=="touchgrow=1")p.touchGrow=1;else if(line=="touchgrow=0")p.touchGrow=0;
    else if(line=="edgemenu=1")p.edgeMenu=true;else if(line=="edgemenu=0")p.edgeMenu=false;
    else if(line.rfind("background=",0)==0){int v=std::atoi(line.c_str()+11);if(v>=-1 && v<POCKET_BACKGROUNDS)p.background=v;}
    else if(line.rfind("resolution=",0)==0){int v=std::atoi(line.c_str()+11);if(v>=1 && v<=8)p.resolution=v;}
    else if(line=="popout=1")p.popout=true;else if(line=="popout=0")p.popout=false;
    else if(line.rfind("popwindow=",0)==0){int x,y,w,h;if(std::sscanf(line.c_str()+10,"%d,%d,%d,%d",&x,&y,&w,&h)==4 && w>=128 && h>=96 && w<=8192 && h<=8192){p.popX=x;p.popY=y;p.popW=w;p.popH=h;}}
  }
  // Once, when AUTO came: the old defaults (ONE SCREEN, and WINGS while DOCKED) follow AUTO; any other pick stays.
  if(!moved){if(p.layout==DSL_ONE)p.layout=DSL_AUTO;if(p.dockedLayout==DSL_WINGS)p.dockedLayout=DSL_AUTO;}
  return p;
}
bool save_prefs(const std::string& path,const DsPrefs& p){
  std::string text="# " PRODUCT_NAME " DS preferences\nbottom="+std::to_string(p.bottom)+"\nresume="+std::to_string(p.resume)+"\nbattle="+std::to_string(p.battle)+"\nhud="+std::to_string(p.hud)+"\nlayout="+std::to_string(p.layout)+"\ndockedlayout="+std::to_string(p.dockedLayout)+"\nshader="+std::to_string(p.shader)+"\ncolors="+std::to_string(p.colors)+"\ndim="+std::to_string(p.dim)+"\nwingside="+std::to_string(p.wingLeft)+"\ntouchgrow="+std::to_string(p.touchGrow)+"\nedgemenu="+std::to_string(p.edgeMenu)+"\nbackground="+std::to_string(p.background)+"\npopout="+std::to_string(p.popout)+"\nresolution="+std::to_string(p.resolution)+"\nautomoved=1\n";
  if(p.popW>0)text+="popwindow="+std::to_string(p.popX)+","+std::to_string(p.popY)+","+std::to_string(p.popW)+","+std::to_string(p.popH)+"\n";
  return atomic_file(path,reinterpret_cast<const uint8_t*>(text.data()),text.size());
}
int keyboard(SDL_Keycode k){switch(k){
  case SDLK_z:return 0;case SDLK_x:return 1;case SDLK_BACKSPACE:return 2;case SDLK_RETURN:return 3;
  case SDLK_RIGHT:return 4;case SDLK_LEFT:return 5;case SDLK_UP:return 6;case SDLK_DOWN:return 7;
  case SDLK_e:return 8;case SDLK_q:return 9;case SDLK_s:return 10;case SDLK_a:return 11;
  // TAB / L2: the touch screen in or out (SWAP SCREENS, R2's own), as a 3DS game's; ESCAPE: the quick menu, as GUIDE.
  case SDLK_TAB:return 13;case SDLK_SPACE:return 13;case SDLK_ESCAPE:return 12;case SDLK_v:return 14;default:return -1;}}
int pad(int b){
  if(pd_ds_xbox_layout)switch(b){case SDL_CONTROLLER_BUTTON_A:return 0;case SDL_CONTROLLER_BUTTON_B:return 1;
    case SDL_CONTROLLER_BUTTON_X:return 11;case SDL_CONTROLLER_BUTTON_Y:return 10;default:break;}
  switch(b){
  case SDL_CONTROLLER_BUTTON_B:return 0;case SDL_CONTROLLER_BUTTON_A:return 1;
  case SDL_CONTROLLER_BUTTON_BACK:return 2;case SDL_CONTROLLER_BUTTON_START:return 3;
  case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:return 4;case SDL_CONTROLLER_BUTTON_DPAD_LEFT:return 5;
  case SDL_CONTROLLER_BUTTON_DPAD_UP:return 6;case SDL_CONTROLLER_BUTTON_DPAD_DOWN:return 7;
  case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER:return 8;case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:return 9;
  case SDL_CONTROLLER_BUTTON_Y:return 10;case SDL_CONTROLLER_BUTTON_X:return 11;
  // GUIDE / HOME: the quick menu (L2's own), as it opens the game menu in a GBA game; Escape still pauses.
  case SDL_CONTROLLER_BUTTON_GUIDE:return 12;case SDL_CONTROLLER_BUTTON_RIGHTSTICK:return 14;default:return -1;}}
// DS LAYOUT's drawings for the picker: each layout placed by ds_place() on a 16:9 screen. ONE SCREEN is drawn with a
// battle's buttons in its strip, WINGS with the touch screen floated in over the dimmed game, as they show when the
// game wants it. All but ONE SCREEN, TOUCH IN WING, WINGS and TOUCH PIECES are the app's.
const pd_layout_option* ds_layout_options(){
  static pd_layout_option options[DSL_COUNT];static bool made=false;
  if(made)return options;
  made=true;
  const int ow=1280,oh=720;
  auto box=[&](const DsBox& b,int part){pd_layout_box r;r.x=short(b.x*1000/ow);r.y=short(b.y*1000/oh);r.w=short(b.w*1000/ow);r.h=short(b.h*1000/oh);r.part=(unsigned char)part;return r;};
  for(int l=0;l<DSL_COUNT;l++){
    DsPlacement pl=ds_place(l,ow,oh,false,l==DSL_ONE || l==DSL_WINGS);
    pd_layout_option& o=options[l];
    o.name=ds_layout_name(l);o.original=l!=DSL_ONE && l!=DSL_WING && l!=DSL_WINGS && l!=DSL_SPLIT;o.boxCount=0;
    for(auto& panel:pl.panel)if(panel.shown())o.box[o.boxCount++]=box(panel,PD_PART_PANEL);
    if(pl.top.shown())o.box[o.boxCount++]=box(pl.top,pl.touchFloats?PD_PART_DIM:PD_PART_GAME);
    if(pl.touch.shown())o.box[o.boxCount++]=box(pl.touch,PD_PART_TOUCH);
    if(l==DSL_ONE){
      // ONE SCREEN: the battle with its buttons in the strip along its foot (HeartGold's command screen).
      DsPlacement one=ds_place(l,ow,oh,false,false);DsBox band;
      DsPieceLayout strip=ds_pieces_strip(ds_pieces_hgss::GAME,0,one.top,ow,band);
      if(strip.shown()){
        o.boxCount=0;o.box[o.boxCount++]=box(one.top,PD_PART_GAME);
        for(auto& pc:strip.placed)if(pc.card.shown() && o.boxCount<PD_LAYOUT_BOXES)o.box[o.boxCount++]=box(pc.card,PD_PART_TOUCH);
        continue;
      }
    }
    if(l==DSL_SPLIT){
      DsPlacement pp=ds_place_with_pieces(&ds_pieces_hgss::GAME,l,ow,oh,false,false,false);
      DsPieceLayout pieces=ds_pieces_arrange(ds_pieces_hgss::GAME,0,pp.wing);
      if(pp.pieces && pieces.shown()){
        o.boxCount=0;o.box[o.boxCount++]=box(pp.top,PD_PART_GAME);
        for(auto& pc:pieces.placed)if(o.boxCount<PD_LAYOUT_BOXES)o.box[o.boxCount++]=box(pc.card,PD_PART_TOUCH);
        continue;
      }
    }
    for(auto& half:pl.half)if(half.shown())o.box[o.boxCount++]=box(half,PD_PART_TOUCH);
  }
  return options;
}
// For the host's Settings (main.c): DS LAYOUT's drawings, and the pick in DATA/ds-settings.ini.
extern "C" const pd_layout_option* pd_ds_layouts(int* count){*count=DSL_COUNT;return ds_layout_options();}
// docked: DOCKED's own pick (docked.h), else the handheld one. DSL_AUTO (-1): it follows AUTO.
extern "C" int pd_ds_layout_load(const char* root,bool docked){
  DsPrefs p=load_prefs((std::filesystem::u8path(root)/"ds-settings.ini").string());return docked?p.dockedLayout:p.layout;
}
extern "C" bool pd_ds_layout_save(const char* root,int layout,bool docked){
  std::string path=(std::filesystem::u8path(root)/"ds-settings.ini").string();
  DsPrefs p=load_prefs(path);(docked?p.dockedLayout:p.layout)=std::clamp(layout,DSL_AUTO,DSL_COUNT-1);return save_prefs(path,p);
}
extern "C" bool pd_ds_wing_left_load(const char* root){return load_prefs((std::filesystem::u8path(root)/"ds-settings.ini").string()).wingLeft;}
extern "C" bool pd_ds_wing_left_save(const char* root,bool left){
  std::string path=(std::filesystem::u8path(root)/"ds-settings.ini").string();
  DsPrefs p=load_prefs(path);p.wingLeft=left;return save_prefs(path,p);
}
extern "C" int pd_ds_touch_grow_load(const char* root){return load_prefs((std::filesystem::u8path(root)/"ds-settings.ini").string()).touchGrow;}
extern "C" bool pd_ds_touch_grow_save(const char* root,int grow){
  std::string path=(std::filesystem::u8path(root)/"ds-settings.ini").string();
  DsPrefs p=load_prefs(path);p.touchGrow=std::clamp(grow,0,1);return save_prefs(path,p);
}
// MENU AT THE EDGE (Settings > DS, and the DS menu's own row).
extern "C" bool pd_ds_edge_menu_load(const char* root){return load_prefs((std::filesystem::u8path(root)/"ds-settings.ini").string()).edgeMenu;}
extern "C" bool pd_ds_edge_menu_save(const char* root,bool on){
  std::string path=(std::filesystem::u8path(root)/"ds-settings.ini").string();
  DsPrefs p=load_prefs(path);p.edgeMenu=on;return save_prefs(path,p);
}
// DS RESOLUTION (Settings > DS): the 3D at 1 (ORIGINAL) to 8 times the DS's pixels, as the DS menu's row sets it.
extern "C" int pd_ds_resolution_load(const char* root){return load_prefs((std::filesystem::u8path(root)/"ds-settings.ini").string()).resolution;}
extern "C" bool pd_ds_resolution_save(const char* root,int scale){
  std::string path=(std::filesystem::u8path(root)/"ds-settings.ini").string();
  DsPrefs p=load_prefs(path);p.resolution=std::clamp(scale,1,8);return save_prefs(path,p);
}
extern "C" bool pd_ds_popout_load(const char* root){return load_prefs((std::filesystem::u8path(root)/"ds-settings.ini").string()).popout;}
extern "C" bool pd_ds_popout_save(const char* root,bool on){
  std::string path=(std::filesystem::u8path(root)/"ds-settings.ini").string();
  DsPrefs p=load_prefs(path);p.popout=on;return save_prefs(path,p);
}
// The SET tab's rows: SCREEN, DS LAYOUT, AUTO-RESUME, BATTLES, HUD, SHADER, COLORS, LOOK, DIM COMPANION,
// WING SIDE, BACKGROUND, TOUCH WINDOW, CHEATS, DS RESOLUTION, SECOND SCREEN, AUTOSAVE, SHINY ODDS, MENU AT THE EDGE.
constexpr int DS_SETTINGS=18;
constexpr int DS_SECOND_SCREEN_ROW=14;
constexpr int DS_AUTOSAVE_ROW=15;  // AUTOSAVE (the host's setting, as in a GBA game)
constexpr int DS_EDGE_ROW=17;      // MENU AT THE EDGE (DsPrefs::edgeMenu)
constexpr int DS_SHINY_ROW=16;     // SHINY ODDS (the host's setting, as in a GBA game: pk_nds_shiny.h)
// TOUCH WINDOW: the touch screen in a second window (for a second monitor, or a dual-screen handheld's other panel).
// The main window keeps the top screen (WINGS keeps its wings); a click, a finger or SELECT + the D-pad press the touch
// screen there. Closing that window turns TOUCH WINDOW off.
struct DsPopout {
  SDL_Window* win=nullptr;SDL_Renderer* ren=nullptr;SDL_Texture* tex=nullptr;uint32_t id=0;DsBox at{};
  void close(){if(tex)SDL_DestroyTexture(tex);if(ren)SDL_DestroyRenderer(ren);if(win)SDL_DestroyWindow(win);win=nullptr;ren=nullptr;tex=nullptr;id=0;at={};}
  ~DsPopout(){close();}
};
// Where TOUCH WINDOW opens: where it was left while that spot is still on a display, else the middle of another display
// than the game's, else beside the game's window when there's room, else the middle of the screen.
static void ds_popout_spot(SDL_Window* game,const DsPrefs& p,int& x,int& y,int& w,int& h){
  w=p.popW>0?p.popW:512;h=p.popH>0?p.popH:384;x=y=SDL_WINDOWPOS_CENTERED;
  const int displays=SDL_GetNumVideoDisplays();
  if(p.popW>0)for(int i=0;i<displays;i++){
    SDL_Rect b;if(!SDL_GetDisplayBounds(i,&b) && p.popX+40>=b.x && p.popX+40<b.x+b.w && p.popY+20>=b.y && p.popY+20<b.y+b.h){x=p.popX;y=p.popY;return;}
  }
  const int at=game?SDL_GetWindowDisplayIndex(game):0;
  if(displays>1){const int other=at==0?1:0;x=int(SDL_WINDOWPOS_CENTERED_DISPLAY(other));y=x;return;}
  SDL_Rect b;int gx,gy,gw,gh;
  if(game && !SDL_GetDisplayUsableBounds(std::max(0,at),&b)){
    SDL_GetWindowPosition(game,&gx,&gy);SDL_GetWindowSize(game,&gw,&gh);
    if(gx+gw+16+w<=b.x+b.w){x=gx+gw+16;y=std::max(b.y,gy);}
    else if(gx-16-w>=b.x){x=gx-16-w;y=std::max(b.y,gy);}
  }
}
struct Texture {SDL_Texture* p=nullptr;~Texture(){if(p)SDL_DestroyTexture(p);}};
struct Audio {SDL_AudioDeviceID id=0;SDL_AudioStream* stream=nullptr;~Audio(){SDL_FreeAudioStream(stream);if(id)SDL_CloseAudioDevice(id);}};
// UI SIZE: the companion's canvas (341 x 256) at no more than the scale the host's companion has for this size of
// screen (its least canvas: LARGE 320 x 240, MEDIUM 427 x 320, SMALL 560 x 420), so both are about as large.
bool dsDocked=false;  // DOCKED this frame (the run loop's): UI SIZE is then the TV's own pick
int ds_ui_scale(int w,int h,int ow,int oh){
  static const int leastW[3]={560,427,320},leastH[3]={420,320,240};
  const int pick=dsDocked?pd_ds_ui_size_docked:pd_ds_ui_size;
  int u=pick>=0 && pick<3?pick:1;
  int fit=std::min(ow/w,oh/h),host=std::min(ow/leastW[u],oh/leastH[u]);
  return std::max(1,std::min(fit,host));
}
void blit(SDL_Renderer* r,SDL_Texture* t,const uint32_t* px,int w,int h,int ow,int oh){
  SDL_UpdateTexture(t,nullptr,px,w*4);int scale=ds_ui_scale(w,h,ow,oh);
  SDL_Rect dst{(ow-w*scale)/2,(oh-h*scale)/2,w*scale,h*scale};SDL_RenderCopy(r,t,nullptr,&dst);
}
// A DS screen drawn into its DS LAYOUT box.
void draw_screen(SDL_Renderer* r,SDL_Texture* t,const uint32_t* px,const DsBox& box){
  if(!box.shown())return;
  SDL_Rect dst{box.x,box.y,box.w,box.h};
  if(pocket_shader_active() && pocket_shader_draw(r,px,256,256,192,true,&dst))return;  // SHADER / COLORS
  SDL_UpdateTexture(t,nullptr,px,256*4);SDL_RenderCopy(r,t,nullptr,&dst);
}
// TOUCH PIECES' fallback: the touch screen's two halves, each into its wing.
void draw_halves(SDL_Renderer* r,SDL_Texture* t,const uint32_t* px,const DsPlacement& p){
  bool uploaded=false;
  for(int i=0;i<2;i++){
    const DsBox& box=p.half[i];if(!box.shown())continue;
    SDL_Rect dst{box.x,box.y,box.w,box.h},src{i*128,0,128,192};
    if(pocket_shader_active() && pocket_shader_draw(r,px+i*128,256,128,192,true,&dst))continue;
    if(!uploaded){SDL_UpdateTexture(t,nullptr,px,256*4);uploaded=true;}
    SDL_RenderCopy(r,t,&src,&dst);
  }
}
// A thin dark frame round an inset or floating screen, so it reads as its own screen over the other.
void frame_screen(SDL_Renderer* r,const DsBox& box){
  int t=std::max(2,box.w/128);SDL_SetRenderDrawColor(r,24,24,32,255);
  SDL_Rect sides[4]={{box.x-t,box.y-t,box.w+2*t,t},{box.x-t,box.y+box.h,box.w+2*t,t},{box.x-t,box.y,t,box.h},{box.x+box.w,box.y,t,box.h}};
  SDL_RenderFillRects(r,sides,4);
}
std::string ds_unsupported_label; // the cart, when the companion can't read it (ds_cart_label)
}
// The party as the GBA panels and HUD read it: nicknames, HP, level, status (the DS species drawn by the caller).
pd_snapshot ds_party_snapshot(const DsCompanion& snap){
  pd_snapshot hs{};hs.valid=snap.valid;hs.partyCount=std::min(6,int(snap.party.size()));
  for(int i=0;i<hs.partyCount;i++){
    auto& m=snap.party[i];auto& h=hs.party[i];
    // A draw-only adapter. Do not put national DS IDs in its internal GBA species field (Burmy 412 collides with
    // its egg).
    h.species=m.egg?PD_SPECIES_EGG:0;h.hp=m.hp;h.maxHp=m.maxHp;h.level=m.level;h.status=m.status;
    // Its types from the cart's own tables (the panel can't look a DS species up).
    if(!m.egg){h.type1=ds_species_type(m.species,0,snap.game);h.type2=ds_species_type(m.species,1,snap.game);
      h.hasTypes=h.type1>=0;if(h.type2<0)h.type2=h.type1;}
    std::snprintf(h.nickname,sizeof h.nickname,"%s",m.egg?"EGG":ds_species(m.species,snap.game));
  }
  return hs;
}
// AUTOSAVE (../autosave.h): what a save or an autosave of this game holds, from the companion's read (play time,
// badges, POKEDEX, place, party), for the question at the start.
static autosave_info ds_autosave_info(const DsCompanion& s,DsGame game){
  autosave_info a;autosave_info_init(&a);
  a.sum.when=(long long)std::time(nullptr);
  if(!s.valid)return a;
  if(s.playHours>=0){a.sum.hours=s.playHours;a.sum.minutes=s.playMinutes;}
  a.sum.badges=__builtin_popcount(unsigned(s.badges));
  a.sum.dex=s.dexValid?s.caughtCount:-1;
  a.sum.champion=s.gameCleared?1:-1;
  std::snprintf(a.sum.trainer,sizeof a.sum.trainer,"%s",s.trainer.c_str());
  std::string place=ds_place(s.map,game);if(place=="?")place.clear();
  for(auto& ch:place)ch=char(std::toupper((unsigned char)ch));
  std::snprintf(a.sum.place,sizeof a.sum.place,"%s",place.c_str());
  const int n=std::min<int>(AUTOSAVE_PARTY,int(s.party.size()));
  a.partyCount=n;a.sum.party=int(s.party.size());
  for(int i=0;i<n;i++){
    const DsMon& m=s.party[i];if(!m.egg)a.sum.topLevel=std::max(a.sum.topLevel,m.level);
    std::snprintf(a.party[i],sizeof a.party[i],"%s\tLV %d",m.egg?"EGG":ds_species(m.species,game),m.level);
  }
  return a;
}
// A file's date (its last change), 0 when it isn't there; UTF-8 paths work on Windows too (the app's UTF-8 manifest).
static long long ds_file_time(const std::string& path){struct stat st;return stat(path.c_str(),&st)?0:(long long)st.st_mtime;}
// A party icon (32x32, the cart's own) at x, y on a canvas, greyed when fainted; false when there's none.
bool ds_party_icon(pd_canvas* c,const DsMon& mon,const std::vector<std::vector<uint32_t>>& art,int x,int y,bool faded){
  int species=mon.egg?pd_ds_data::iconEgg:mon.species;
  if(species<=0 || size_t(species)>=art.size() || art[species].size()!=1024)return false;
  auto& icon=art[species];
  for(int yy=0;yy<32;yy++)for(int xx=0;xx<32;xx++){
    uint32_t p=icon[yy*32+xx];if(!(p>>24))continue;
    if(faded)p=((p&0xfefefe)>>1)&0xffffff;
    pd_fill(c,x+xx,y+yy,1,1,p&0xffffff);
  }
  return true;
}
// TOUCH IN WING's and WINGS' companion panels, each filling its wing: 0 the party (the cart's icons), 1 the
// trainer's facts. Drawn at a whole scale, at least 120 canvas pixels across.
constexpr int WING_W=512,WING_H=1024;
void set_color(SDL_Renderer* r,uint32_t c,uint8_t a=255){SDL_SetRenderDrawColor(r,c>>16,c>>8&0xFF,c&0xFF,a);}
// BLACK / DARK: a thin dark grey line round a screen beside the wings, so a bright edge doesn't meet pure black.
// TOUCH PIECES: a card in whole-pixel rounded steps (the app's pixel corners), its shadow first.
void fill_card(SDL_Renderer* r,const DsBox& b,int step,uint32_t color,uint8_t alpha=255){
  if(!b.shown())return;
  SDL_SetRenderDrawBlendMode(r,alpha<255?SDL_BLENDMODE_BLEND:SDL_BLENDMODE_NONE);set_color(r,color,alpha);
  SDL_Rect parts[3]={{b.x+2*step,b.y,b.w-4*step,b.h},{b.x+step,b.y+step,b.w-2*step,b.h-2*step},{b.x,b.y+2*step,b.w,b.h-4*step}};
  SDL_RenderFillRects(r,parts,3);SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_NONE);
}
// Each piece of the touch screen showing, on its card in its wing: the game's own button (corners see-through) or,
// for a piece of ours, its label in the app's font. art: a 256 x 192 ARGB texture with blending; label: 128 x 32.
void draw_pieces(SDL_Renderer* r,SDL_Texture* art,SDL_Texture* label,const DsPieceGame& game,const DsPieceLayout& lay,
                 const uint32_t* px,int background){
  const DsPieceScreen& sc=game.screens[lay.screen];
  pocket_backdrop look=pocket_backdrop_for(background);
  uint32_t card=look.cards?look.card:0xf8f8f8,edge=look.cards?look.border:0x283040,shadow=0x000000;
  int step=std::max(1,int(std::lround(lay.scale*2)));
  static std::vector<uint32_t> buf(256*192),piece;
  std::fill(buf.begin(),buf.end(),0u);
  for(int i=0;i<sc.count;i++){
    const DsPiece& p=sc.pieces[i];if(p.own)continue;
    piece.resize(size_t(p.w)*p.h);ds_piece_art(game,p,px,piece.data());
    for(int y=0;y<p.h;y++)std::memcpy(&buf[(p.y+y)*256+p.x],&piece[y*p.w],p.w*4);
  }
  SDL_UpdateTexture(art,nullptr,buf.data(),256*4);
  for(int i=0;i<sc.count;i++){
    const DsPiece& p=sc.pieces[i];const DsPiecePlaced& pl=lay.placed[i];if(!pl.card.shown())continue;
    int sh=std::max(1,step);
    fill_card(r,{pl.card.x+sh,pl.card.y+sh,pl.card.w,pl.card.h},step,shadow,look.cards?160:70);
    fill_card(r,pl.card,step,edge,look.cards?(look.borderAlpha?look.borderAlpha:255):255);
    int t=std::max(1,step/2);
    fill_card(r,{pl.card.x+t,pl.card.y+t,pl.card.w-2*t,pl.card.h-2*t},step,card);
    if(!p.own){
      SDL_Rect src{p.x,p.y,p.w,p.h},dst{pl.art.x,pl.art.y,pl.art.w,pl.art.h};SDL_RenderCopy(r,art,&src,&dst);
      continue;
    }
    // Our own piece: its label, centred on a face the game's button colour would sit on.
    std::vector<uint32_t> lp(128*32);pd_canvas c;pd_canvas_init(&c,128,32,lp.data());
    int lw=std::min<int>(128,p.lw),lh=std::min<int>(32,p.lh);
    uint32_t face=look.cards?0x3a4258:0x5878c0;
    pd_fill(&c,0,0,128,32,face);
    int tw=std::min(lw-4,pd_text_width(p.label));
    pd_text_fit(&c,(lw-tw)/2,(lh-16)/2,lw-4,p.label,0xf8f8f8,0x202838);
    SDL_UpdateTexture(label,nullptr,lp.data(),128*4);
    fill_card(r,pl.art,step,face);
    SDL_Rect src{0,0,lw,lh},dst{pl.art.x,pl.art.y,pl.art.w,pl.art.h};SDL_RenderCopy(r,label,&src,&dst);
  }
}
// ONE SCREEN's battle band and X menu panel (ds_band.h): its backing, then each face at its place. A face drawn larger
// is first enlarged by whole pixels, so the game's art stays sharp; tex is BAND_TEX_W x BAND_TEX_H, smoothed.
constexpr int BAND_TEX_W=1024,BAND_TEX_H=512;
void draw_band(SDL_Renderer* r,SDL_Texture* tex,const DsBand& band,double u){
  SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_BLEND);
  auto outline=[&](const DsBox& b,int t,uint32_t color,int corner){
    set_color(r,color,255);
    if(corner<=0){
      const SDL_Rect sides[4]={{b.x-t,b.y-t,b.w+2*t,t},{b.x-t,b.y+b.h,b.w+2*t,t},{b.x-t,b.y,t,b.h},{b.x+b.w,b.y,t,b.h}};
      SDL_RenderFillRects(r,sides,4);return;
    }
    const int c=std::min({corner,b.w/3,b.h/2});
    for(int k=0;k<4;k++){
      const int x=k&1?b.x+b.w+t-c:b.x-t,y=k&2?b.y+b.h:b.y-t,x2=k&1?b.x+b.w:b.x-t,y2=k&2?b.y+b.h+t-c:b.y-t;
      const SDL_Rect arms[2]={{x,y,c,t},{x2,y2,t,c}};SDL_RenderFillRects(r,arms,2);
    }
  };
  if(band.panel.shown()){
    set_color(r,band.panelColor,255);
    const SDL_Rect p{band.panel.x,band.panel.y,band.panel.w,band.panel.h};SDL_RenderFillRect(r,&p);
    if(band.panelBorder)outline(band.panel,std::max(1,int(std::lround(u*0.75))),0x101218,0);
  }
  static std::vector<uint32_t> big;
  for(const DsBandFace& f:band.faces){
    if(!f.box.shown() || f.w<=0 || f.h<=0 || f.w>BAND_TEX_W || f.h>BAND_TEX_H)continue;
    if(f.ring && !f.brackets)outline(f.box,std::max(1,int(std::lround(u*(f.shaded || f.ring!=0xffffffffu?0.75:2)))),f.ring&0xffffff,0);
    int k=std::max(1,int(std::ceil(double(f.box.w)/f.w)));
    k=std::max(1,std::min({k,BAND_TEX_W/f.w,BAND_TEX_H/f.h}));
    const int w=f.w*k,h=f.h*k;const uint32_t* px=f.art.data();
    if(k>1){
      big.resize(size_t(w)*h);
      for(int y=0;y<h;y++)for(int x=0;x<w;x++)big[size_t(y)*w+x]=f.art[size_t(y/k)*f.w+x/k];
      px=big.data();
    }
    const SDL_Rect src{0,0,w,h},dst{f.box.x,f.box.y,f.box.w,f.box.h};
    SDL_UpdateTexture(tex,&src,px,w*4);SDL_RenderCopy(r,tex,&src,&dst);
    if(f.shaded){SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_BLEND);SDL_SetRenderDrawColor(r,0,0,0,120);SDL_RenderFillRect(r,&dst);}
    if(f.ring && f.brackets)outline(f.box,std::max(2,int(std::lround(u*1.2))),f.ring&0xffffff,int(std::lround(u*6)));
  }
  SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_NONE);
}
// A DS touch point to the window: the middle of where it lands on a laid out piece, false when it's on none.
bool ds_pieces_to_window(const DsPieceGame& game,const DsPieceLayout& lay,int x,int y,int& wx,int& wy){
  if(!lay.shown())return false;
  const DsPieceScreen& sc=game.screens[lay.screen];
  for(int i=0;i<sc.count;i++){const DsPiece& p=sc.pieces[i];const DsPiecePlaced& pl=lay.placed[i];
    if(x<p.x || y<p.y || x>=p.x+p.w || y>=p.y+p.h)continue;
    if(p.own){wx=pl.art.x+pl.art.w/2;wy=pl.art.y+pl.art.h/2;return true;}
    wx=pl.art.x+(x-p.x)*pl.art.w/p.w;wy=pl.art.y+(y-p.y)*pl.art.h/p.h;return true;}
  return false;
}
void gutter_screen(SDL_Renderer* r,const DsBox& box,int background){
  pocket_backdrop look=pocket_backdrop_for(background);if(!look.cards || !box.shown())return;
  int t=box.w>=768?2:1;set_color(r,look.gutter);
  SDL_Rect sides[4]={{box.x-t,box.y-t,box.w+2*t,t},{box.x-t,box.y+box.h,box.w+2*t,t},{box.x-t,box.y,t,box.h},{box.x+box.w,box.y,t,box.h}};
  SDL_RenderFillRects(r,sides,4);
}
// The right wing, as the GBA LAYOUT's default (pd_wing_default): the map round the player and the place, the next
// boss's team, this area's wild kinds, a tip for here, then the trainer's facts, as far as each fits; COMPANION,
// SAVE STATE and CLOSE GAME at the foot. The guide's rows are worked out twice a second at most.
enum { WING_COMPANION, WING_SAVE, WING_CLOSE, WING_BUTTONS };
constexpr const char* wingButtonNames[WING_BUTTONS]={"COMPANION","SAVE STATE","CLOSE GAME"};
SDL_Rect wingButtons[WING_BUTTONS];  // where each was last drawn, in output pixels (w 0: not shown)
pd_ui_rect wingCanvasButtons[WING_BUTTONS];
constexpr int WING_LINE=16,WING_BUTTON_H=20;
struct WingGuide {int map=-1;uint32_t at=0;std::vector<GuideRow> boss,here;};
int wing_heading(pd_canvas* c,int x,int y,int w,const char* label){
  pd_heading_fit(c,x,y,w,label,PD_VALUE,PD_VALUE_SHADOW);return WING_LINE+2;
}
void wing_icon(pd_canvas* c,const std::vector<std::vector<uint32_t>>& art,int species,int x,int y,bool seen){
  if(species<=0 || size_t(species)>=art.size() || art[species].size()!=1024)return;
  for(int yy=0;yy<32;yy++)for(int xx=0;xx<32;xx++){
    uint32_t p=art[species][yy*32+xx];if(!(p>>24))continue;
    pd_fill(c,x+xx,y+yy,1,1,seen?p&0xffffff:0x404858);  // one not seen yet: its shape only
  }
}
void ds_right_wing(pd_canvas* c,const DsCompanion& s,const DsMapArt* map,const std::vector<std::vector<uint32_t>>& art,
                   bool soulSilver,pd_ui_rect* buttons){
  const int f=pd_title_box(c,0,0,c->w,c->h,PD_TITLE_FILL);
  const int x=f+4,w=c->w-2*(f+4),bottom=c->h-f-3;
  // The buttons first: they're always there.
  const int buttonTop=bottom-WING_BUTTONS*WING_BUTTON_H-(WING_BUTTONS-1)*3;
  for(int i=0;i<WING_BUTTONS;i++){
    pd_ui_rect r{x,buttonTop+i*(WING_BUTTON_H+3),w,WING_BUTTON_H};
    pd_title_box(c,r.x,r.y,r.w,r.h,i==WING_COMPANION?0x3a5a9a:PD_TITLE_FILL);
    const int tw=pd_text_width(wingButtonNames[i]);
    if(tw<=r.w-6)pd_text(c,r.x+(r.w-tw)/2,pd_text_y(r.y,r.h),wingButtonNames[i],PD_TITLE_TEXT,PD_TITLE_SHADOW);
    else pd_text_fit(c,r.x+3,pd_text_y(r.y,r.h),r.w-6,wingButtonNames[i],PD_TITLE_TEXT,PD_TITLE_SHADOW);
    buttons[i]=r;
  }
  const int limit=buttonTop-6;
  int y=f+3;
  if(!s.valid){wing_heading(c,x,y,w,"WAITING");pd_text_wrap(c,x,y+WING_LINE+2,w,WING_LINE,3,"For the game's save",PD_LABEL,PD_LABEL_SHADOW);return;}
  static WingGuide guide;
  if(guide.map!=s.map || SDL_GetTicks()-guide.at>500){
    guide.map=s.map;guide.at=SDL_GetTicks();
    guide.boss=ds_guide_rows(s,GuidePage::NextBoss,soulSilver);guide.here=ds_guide_rows(s,GuidePage::Here,soulSilver);
  }
  // MAP: the region round the player, the place under it.
  const char* place=ds_place(s.map,s.game);
  const auto player=ds_map_position(s);
  const int mapH=std::min(w*3/4,96);
  if(map && !map->background.empty() && player.x>=0 && y+mapH+WING_LINE<=limit){
    pd_fill(c,x-1,y-1,w+2,mapH+2,0x101418);
    ds_draw_minimap(c,s,*map,x,y,w,mapH);
    y+=mapH+3;
  }
  if(place && *place && y+WING_LINE<=limit){pd_text_fit(c,x,y,w,place,PD_LABEL,PD_LABEL_SHADOW);y+=WING_LINE+4;}
  // NEXT BOSS: who and where, then the team's levels and kinds.
  {
    size_t first=0;while(first<guide.boss.size() && !guide.boss[first].heading)first++;
    if(first<guide.boss.size() && y+3*WING_LINE<=limit){
      y+=wing_heading(c,x,y,w,"NEXT BOSS");
      std::string who=guide.boss[first].title;if(who.rfind("NEXT: ",0)==0)who.erase(0,6);
      pd_text_fit(c,x,y,w,who.c_str(),PD_LABEL,PD_LABEL_SHADOW);y+=WING_LINE;
      for(size_t i=first+1;i<guide.boss.size() && !guide.boss[i].heading && y+WING_LINE<=limit;i++){
        const auto& mon=guide.boss[i];
        std::string name=mon.answer.substr(0,mon.answer.find(':'));
        std::string line=mon.detail+" "+name;
        pd_text_fit(c,x+4,y,w-4,line.c_str(),PD_MUTED,PD_MUTED_SHADOW);y+=WING_LINE;
      }
      y+=4;
    }
  }
  // HERE: this area's wild kinds (a shape until seen, a green dot once caught).
  {
    const auto here=ds_guide_here(s,soulSilver);
    std::vector<int> kinds;
    for(int i=0;i<here.count;i++){int sp=here.entries[i].species;if(std::find(kinds.begin(),kinds.end(),sp)==kinds.end())kinds.push_back(sp);}
    if(!kinds.empty() && !art.empty() && y+WING_LINE+2+32<=limit){
      y+=wing_heading(c,x,y,w,"HERE");
      const int perRow=std::max(1,(w+4)/30);
      int rows=std::min<int>((int(kinds.size())+perRow-1)/perRow,std::max(1,(limit-y)/32));
      for(int i=0;i<int(kinds.size()) && i/perRow<rows;i++){
        const int sp=kinds[i];const int ix=x+(i%perRow)*30-1,iy=y+(i/perRow)*32;
        const size_t entry=size_t(ds_base_species(sp,s.game));  // a form counts as its species
        const bool seen=s.dexValid && entry<s.dexSeen.size() && s.dexSeen[entry];
        const bool caught=entry<s.dexCaught.size() && s.dexCaught[entry];
        wing_icon(c,art,sp,ix,iy,seen);
        if(caught)pd_fill(c,ix+26,iy+26,4,4,0x58c858);
      }
      y+=rows*32+4;
    }
  }
  // TIP: the first thing the guide says to do here.
  for(size_t i=0;i+1<guide.here.size();i++)if(guide.here[i].heading && guide.here[i].title=="TO DO"){
    const auto& tip=guide.here[i+1];
    if(tip.heading || y+3*WING_LINE>limit)break;
    y+=wing_heading(c,x,y,w,"TIP");
    std::string text=tip.title;if(!tip.detail.empty() && tip.detail!="TO DO")text+=": "+tip.detail;
    int lines=std::min(4,(limit-y)/WING_LINE);
    y+=pd_text_wrap(c,x,y,w,WING_LINE,lines,text.c_str(),PD_LABEL,PD_LABEL_SHADOW)*WING_LINE+4;
    break;
  }
  // The trainer's facts, a line each, as far as they fit.
  std::vector<std::pair<std::string,std::string>> facts;
  facts.push_back({"MONEY","$"+std::to_string(s.money)});
  {int n=0;for(int b=s.badges;b;b&=b-1)n++;facts.push_back({"BADGES",std::to_string(n)});}
  if(s.dexValid)facts.push_back({"DEX",std::to_string(s.caughtCount)+"/"+std::to_string(s.seenCount)});
  std::time_t now=std::time(nullptr);
  if(const std::tm* local=std::localtime(&now))
    if(const char* period=ds_day_period(s.game,local->tm_hour))facts.push_back({"TIME",period});
  if(s.repelSteps>0)facts.push_back({"REPEL",std::to_string(s.repelSteps)+" STEPS"});
  if(s.hasPots)
    for(int i=0;i<4;++i){
      const DsBerryPot& pot=s.pots[i];
      std::string name=pot.item?ds_item(pot.item,s.game):"";
      if(name.size()>6&&name.compare(name.size()-6,6," Berry")==0)name.resize(name.size()-6);
      facts.push_back({"POT "+std::to_string(i+1),pot.item?name+": "+ds_berry_pot_text(pot):std::string("EMPTY")});
    }
  for(auto& fact:facts){
    if(y+WING_LINE>limit)break;
    pd_text(c,x,y,fact.first.c_str(),PD_MUTED,PD_MUTED_SHADOW);
    const int lw=pd_text_width(fact.first.c_str())+6;
    const int vw=std::min(w-lw,pd_text_width(fact.second.c_str()));
    pd_text_fit(c,x+w-vw,y,w-lw,fact.second.c_str(),PD_LABEL,PD_LABEL_SHADOW);
    y+=WING_LINE;
  }
}
void draw_wing_panel(SDL_Renderer* r,SDL_Texture* t,std::vector<uint32_t>& px,DsBox box,int which,const DsCompanion& s,bool supported,bool facts,const std::vector<std::vector<uint32_t>>& art,bool dim,int oh,int background,uint32_t idleMs,
                     const DsMapArt* map=nullptr,bool soulSilver=false,const pd_snapshot* battle=nullptr,const pd_battle_source* source=nullptr,int side=0){
  if(!box.shown() || box.w<64 || box.h<64)return;
  // BLACK / DARK: the wing is a card inset in its room, on the background, its content moved a step now and then.
  pocket_backdrop look=pocket_backdrop_for(background);int dx=0,dy=0;
  if(look.cards){int pad=std::max(3,box.w/40);pocket_wing_shift(background,SDL_GetTicks(),pad/3,&dx,&dy);box={box.x+pad,box.y+pad,box.w-2*pad-2,box.h-2*pad-2};}
  // One scale for both wings (from the wing's width and the window's height), whatever room each panel has: 150
  // pixels across at least, so the party's names fit (120 let 2560 x 1600's wings cut them).
  int scale=std::max(1,std::min(box.w/150,oh/300));
  int w=std::min(WING_W,box.w/scale),h=std::min(WING_H,box.h/scale);
  pd_canvas c;pd_canvas_init(&c,w,h,px.data());pd_fill(&c,0,0,w,h,look.card);
  pocket_wing_look wl;pocket_wing_look_begin(background,&wl);
  if(battle){
    // BATTLE WINGS (pd_battle.h): the battle's details shared out between the wings, SIDE 0 the left one.
    struct pd_ow_split sp;pd_bt_split(pd_ds_bt_details,pd_ds_bt_sides,&sp);
    if(side==0)pd_ui_bt_wing(&c,nullptr,battle,source,sp.left,sp.nLeft);
    else pd_ui_bt_wing(&c,nullptr,battle,source,sp.right,sp.nRight);
  }else if(which==0){
    pd_snapshot hs=ds_party_snapshot(s);if(!facts)hs.valid=false;
    struct Ctx {const DsCompanion* s;const std::vector<std::vector<uint32_t>>* art;} ctx{&s,&art};
    pd_ui_party_panel_icons(&c,nullptr,&hs,[](pd_canvas* c,void* data,int slot,int x,int y,bool fainted){
      auto& ctx=*static_cast<Ctx*>(data);return ds_party_icon(c,ctx.s->party[slot],*ctx.art,x,y,fainted);
    },&ctx);
  }else if(facts){
    ds_right_wing(&c,s,map,art,soulSilver,wingCanvasButtons);
  }else{
    std::vector<std::string> rows;
    if(!facts)rows.push_back("COMPANION\tPLATINUM ONLY");
    else if(!s.valid)rows.push_back("WAITING\tFor the game's save");
    else{
      rows.push_back("TRAINER\t"+s.trainer);
      const char* place=ds_place(s.map,s.game);rows.push_back(std::string("PLACE\t")+(place&&*place?place:"?"));
      rows.push_back("MONEY\t$"+std::to_string(s.money));
      {int n=0;for(int b=s.badges;b;b&=b-1)n++;rows.push_back("BADGES\t"+std::to_string(n));} // a bit per badge
      if(s.dexValid)rows.push_back("POKEDEX\t"+std::to_string(s.seenCount)+" SEEN, "+std::to_string(s.caughtCount)+" OWN");
      if(s.repelSteps>0)rows.push_back("REPEL\t"+std::to_string(s.repelSteps)+" STEPS");
      // The time of day the game goes by (its clock is the computer's: core_melonds sets it from local time).
      std::time_t now=std::time(nullptr);
      if(const std::tm* local=std::localtime(&now))
        if(const char* period=ds_day_period(s.game,local->tm_hour))rows.push_back(std::string("TIME\t")+period);
      if(s.hasPots)
        for(int i=0;i<4;++i){
          const DsBerryPot& pot=s.pots[i];
          std::string name=pot.item?ds_item(pot.item,s.game):"";
          if(name.size()>6&&name.compare(name.size()-6,6," Berry")==0)name.resize(name.size()-6);
          rows.push_back("POT "+std::to_string(i+1)+"\t"+(pot.item?name+": "+ds_berry_pot_text(pot):std::string("EMPTY")));
        }
    }
    std::vector<const char*> list;for(auto& row:rows)list.push_back(row.c_str());
    pd_ui_facts_panel(&c,"TRAINER",list.data(),int(list.size()));
  }
  pocket_wing_look_end(&wl);
  SDL_Rect back{box.x+dx,box.y+dy,box.w,box.h};set_color(r,look.card);SDL_RenderFillRect(r,&back);
  if(look.cards){SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_BLEND);set_color(r,look.border,look.borderAlpha);SDL_RenderDrawRect(r,&back);SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_NONE);}
  SDL_Rect src{0,0,w,h};SDL_UpdateTexture(t,&src,px.data(),w*4);
  uint8_t v=pocket_wing_shade(background,dim,idleMs);SDL_SetTextureColorMod(t,v,v,v);
  SDL_Rect dst{box.x+dx+(box.w-w*scale)/2,box.y+dy+(box.h-h*scale)/2,w*scale,h*scale};SDL_RenderCopy(r,t,&src,&dst);
  SDL_SetTextureColorMod(t,255,255,255);
  if(which==1 && facts && !battle)
    for(int i=0;i<WING_BUTTONS;i++){const pd_ui_rect& b=wingCanvasButtons[i];
      wingButtons[i]={dst.x+b.x*scale,dst.y+b.y*scale,b.w*scale,b.h*scale};}
}
// The host's controller bookkeeping (main.c): a pad switched on or off mid-game is opened / closed there,
// so its buttons reach this loop and the GBA host still has it afterwards.
extern "C" { void (*pd_ds_device_event)(const SDL_Event*)=nullptr; }
// The host's own keys (main.c's FULLSCREEN: F11, Alt+Enter, L3 + R3): true = taken, the game doesn't get it.
extern "C" { bool (*pd_ds_host_event)(const SDL_Event*)=nullptr; }
// BUTTON LAYOUT XBOX: the bottom face button is A (SDL reports pads by position); else the right one, as before.
extern "C" { int pd_ds_xbox_layout=0; }
// UI SIZE and WING ROOM, the host's SCREEN settings, for the DS companion and the layouts with wings.
extern "C" { int pd_ds_ff_speed=0; bool pd_ds_ff_audio=true; }  // FF SPEED (percent, 0 = MAX) and FF MUSIC on
// A note from the host to show once (FF FASTER / SLOWER's new speed).
extern "C" { const char* pd_ds_host_note=nullptr; }
// GAME VOLUME (percent) and MUTE GAME, and where a flip of MUTE here is kept (the host's settings.ini).
extern "C" { bool pd_ds_muted=false; int pd_ds_volume=100; void (*pd_ds_muted_saved)(bool)=nullptr; }
static constexpr int DS_ACT_MUTE=22,DS_ACT_HEAL=34;  // the host's HA_MUTE and HA_HEAL_PARTY bits (linux/main.c)
// The quick menu's tiles: COMPANION, SAVE STATE, LOAD STATE, MUTE, LEAVE GAME, and HEAL where the game has it.
static constexpr int QUICK_MUTE_TILE=3,QUICK_LEAVE=4,QUICK_HEAL_TILE=5,QUICK_TILES=6;
// GAME VOLUME / MUTE GAME on the sound about to be queued (16-bit samples): silence still queues, so pacing holds.
static void ds_game_gain(std::vector<uint8_t>& out){
  int gain=pd_ds_muted?0:pd_ds_volume*256/100;
  if(gain>=256)return;
  int16_t* s=reinterpret_cast<int16_t*>(out.data());
  for(size_t i=0;i<out.size()/2;i++)s[i]=int16_t(s[i]*gain/256);
}
extern "C" { int pd_ds_ui_size=1; int pd_ds_ui_size_docked=2; int pd_ds_wing_room=1; int pd_ds_theme=0; bool pd_ds_dark=false;
  // ASPECT on EXPAND and AUTO ZOOM IN, from the host's settings.
  bool pd_ds_expand=false; bool pd_ds_auto_zoom=true; }
// The host's HOTKEYS (main.c's HA_* bits: 1 GAME MENU, 2 COMPANION, 4 SAVE STATE, 5 LOAD STATE, 8 / 9 DS LAYOUT
// NEXT / BACK, 10 SWAP SCREENS), read and cleared once a frame; and its screenshot, taken before a present.
extern "C" { unsigned long long (*pd_ds_host_actions)(void)=nullptr; }
// COMPANION VIEW on FULL SCREEN (linux/view_layout.h), set by the host: the game plays in ONE SCREEN whatever DS LAYOUT
// says, a battle gets the look's cards (linux/battle_cards.h) and R3 peeks at the touch screen with a pointer the
// D-pad moves. APP THEME: the look the cards are drawn in.
extern "C" { bool pd_ds_full_screen=false; int pd_ds_app_theme=0; }
// BATTLE (pd_battle.h) for this game, from the host's layout levels: BATTLE WINGS puts the battle's details in WINGS'
// wings while a battle is on (its DETAILS and their sides too). FULL SCREEN CARDS is pd_ds_full_screen.
extern "C" { int pd_ds_battle=PD_BT_WINGS; int pd_ds_bt_details=PD_BT_DETAILS_DEFAULT; int pd_ds_bt_sides=0; }
// DOCKED (the host's SCREEN setting, docked.h): asked once a frame; NULL = a handheld.
extern "C" { bool (*pd_ds_docked)(void)=nullptr; }
// DS LAYOUT that follows AUTO: the host's AUTO pick (a DSL_*) for this game on this window or TV, asked once a frame,
// so it follows a rotation, a resize, another display or a controller. NULL: ONE SCREEN, WINGS on a TV.
extern "C" { int (*pd_ds_auto_layout)(void)=nullptr; }
// The host's present (its screenshot, then the picture turned for DISPLAY ORIENTATION), and a window point (0..1)
// in drawing pixels, turned back the same way; GAME TOUCH OFF leaves the DS touch screen to the D-pad.
extern "C" { void (*pd_ds_present)(void)=nullptr; void (*pd_ds_point)(float,float,float*,float*)=nullptr;
             int pd_ds_game_touch_off=0; }
// REWIND (the host's setting, or a REWIND HOLD hotkey): a state a second, the last 20 kept (DS states are a few MB,
// so the ring is coarser than the GBA's); held, it steps back a second every 6 frames, muted. States keep the battery
// save in memory, so rewinding never takes back a save the game wrote.
extern "C" { bool (*pd_ds_rewind_held)(void)=nullptr; int pd_ds_rewind_on=0; }
// CHEATS' master switch (settings.ini's, shared with GBA games), set by the host; flipping it here calls back to keep it.
extern "C" { bool pd_ds_cheats=false; void (*pd_ds_cheats_saved)(bool)=nullptr; bool pd_ds_cheats_clear_new=false; }
// SHADER > PRESET's .slangp (under DATA/shaders), picked in the host's SETTINGS > DISPLAY OPTIONS.
extern "C" { char pd_ds_preset[200]=""; }
// SECOND SCREEN (../second_screen.h; settings.ini's, shared with GBA games), set by the host; flipping it here calls
// back to keep it. Its row's NEW tag (pd_new.h).
extern "C" { bool pd_ds_autosave=true,pd_ds_autosave_new=false; void (*pd_ds_autosave_saved)(bool)=nullptr; }
// SHINY ODDS (settings.ini's, shared with GBA games: an index into PD_SHINY_LABELS), set by the host; a pick here calls
// back to keep it. Its row's NEW tag.
extern "C" { int pd_ds_shiny_odds=0; void (*pd_ds_shiny_odds_saved)(int)=nullptr; bool pd_ds_shiny_odds_new=false; bool pd_ds_edge_menu_new=false; }
namespace {
// SHINY ODDS' choices as odds (PD_SHINY_LABELS' order: NORMAL, then 1 in 4096 .. 1 in 1).
constexpr int dsShinyOdds[PD_SHINY_CHOICES]={PK_NDS_SHINY_NORMAL,4096,1024,512,128,64,32,16,8,4,1};
// A game SHINY ODDS works in: Platinum's, HeartGold / SoulSilver's and Black / White's engines (their hacks too), once
// the companion has read the player's ID and party. 0 = none.
int ds_shiny_gen(DsGame game,const DsCompanion& snap){
  if(!snap.valid || !snap.trainerId || !snap.partyAddr)return 0;
  return ds_unova(game)?5:game==DsGame::Platinum || game==DsGame::Johto?4:0;
}
}
extern "C" { bool pd_ds_second_screen=false; void (*pd_ds_second_screen_saved)(bool)=nullptr; bool pd_ds_second_screen_new=false; }
namespace {
// SECOND SCREEN while a DS game runs: the server on while the setting is, the address SET shows with its QR code and how
// many phones watch, and the companion's state handed over twice a second. The server goes with the game.
struct DsSecondScreen {
  char url[SECOND_SCREEN_URL]="";
  std::string note;
  qr_code qr{};
  int qrSize=0,viewers=-1,seq=0;
  void follow(bool on){
    if(on && !second_screen_running()){
      const char* why="";
      if(second_screen_start(url,sizeof url,&why)){
        qrSize=qr_encode(url,&qr)?qr.size:0;viewers=-1;note="NO PHONE WATCHING YET";
        std::fprintf(stderr,"DS SECOND SCREEN at %s\n",url);
      }else{url[0]=0;qrSize=0;note=why;}
    }else if(!on){second_screen_stop();url[0]=0;qrSize=0;note.clear();}
  }
  void publish(const DsSecondScreenIn& in){
    if(!second_screen_running())return;
    static char json[SECOND_SCREEN_JSON_MAX];
    if(ds_second_screen_json(json,sizeof json,in,++seq))second_screen_publish(json);
    const int v=second_screen_viewers();
    if(v!=viewers){
      viewers=v;
      note=v<=0?"NO PHONE WATCHING YET":v==1?"1 SCREEN WATCHING":std::to_string(v)+" SCREENS WATCHING";
    }
  }
  // While SET's SECOND SCREEN row is picked: a card at the list's right with the address as a QR code and as text
  // (broken after the port), and how many phones watch. Kept clear of the title and the tab bar.
  void draw_card(pd_canvas* c) const {
    if(!url[0] && note.empty())return;
    const char* cut=url;
    for(int slashes=0;*cut && slashes<3;cut++)slashes+=*cut=='/';
    const std::string head(url,size_t(cut-url)),tail(cut);
    const int quiet=4,full=qrSize?qrSize+2*quiet:0,lineH=12,pad=6;
    const int textW=std::max({pd_text_width(head.c_str()),pd_text_width(tail.c_str()),pd_text_width(note.c_str())});
    const int room=c->h-30-30-2*pad-3*lineH-4;  // the title above, the tab bar below
    const int px=full?std::max(1,std::min(3,room/full)):0,side=full*px;
    const int w=std::min(c->w-16,std::max(side,textW)+2*pad),h=2*pad+side+(side?4:0)+(url[0]?2*lineH:0)+(note.empty()?0:lineH);
    const int x=c->w-w-10,y=std::max(28,(c->h-h)/2-4);
    pd_fill(c,x-2,y-2,w+4,h+4,pd_cur?pd_cur->frameDark:0x000000);
    pd_fill(c,x,y,w,h,pd_cur?pd_cur->listFill:0xFFFFFF);
    int ty=y+pad;
    if(side){
      const int qx=x+(w-side)/2;
      pd_fill(c,qx,ty,side,side,0xFFFFFF);
      for(int my=0;my<qrSize;my++)for(int mx=0;mx<qrSize;mx++)
        if(qr.dark[my][mx])pd_fill(c,qx+(quiet+mx)*px,ty+(quiet+my)*px,px,px,0x000000);
      ty+=side+4;
    }
    if(url[0]){
      pd_text_fit(c,x+pad,ty,w-2*pad,head.c_str(),PD_VALUE,PD_VALUE_SHADOW);ty+=lineH;
      pd_text_fit(c,x+pad,ty,w-2*pad,tail.c_str(),PD_VALUE,PD_VALUE_SHADOW);ty+=lineH;
    }
    if(!note.empty())pd_text_fit(c,x+pad,ty,w-2*pad,note.c_str(),PD_MUTED,PD_MUTED_SHADOW);
  }
  ~DsSecondScreen(){second_screen_stop();}
};
}
extern "C" { bool pd_ds_resolution_new=false; bool pd_ds_cheevos_new=false; }  // DS RESOLUTION's row carries the NEW tag (pd_new.h)
// POWER PROFILE (linux/power_profile.h): the host's profile in use, asked each frame: its FF LIMIT (percent, 0 none),
// DS RESOLUTION LIMIT (0 none) and SIMPLE shaders; it hands back AUTO's switch to show ("POWER: ON BATTERY"), else null.
extern "C" { const char* (*pd_ds_power)(int* ffLimit,int* dsLimit,bool* simple)=nullptr; }
// Where ROM's battery save is: melonDS keeps it beside the ROM as <name>.sav (as standalone melonDS and the Android app
// do, so a synced ROMs folder carries it), DSperate in DATA/saves. The host's SYNC FOLDER asks before the game opens.
static std::string ds_save_path(const char* rom,const char* root,bool besideRom) {
  std::filesystem::path dir=std::filesystem::u8path(root);auto romPath=std::filesystem::u8path(rom);
  return besideRom?(romPath.parent_path()/(romPath.stem().u8string()+".sav")).u8string():(dir/"saves"/(romPath.filename().u8string()+".sav")).u8string();
}
extern "C" void pd_ds_save_file(const char* rom,const char* root,char* out,size_t size,bool* beside) {
  bool besideRom=ds_core_create()->saveBesideRom(); // a core not yet booted: no game, nothing started
  std::snprintf(out,size,"%s",ds_save_path(rom,root,besideRom).c_str());
  if(beside)*beside=besideRom;
}
extern "C" int pd_ds_run(const char* rom,const char* root,int limit,const char* shot,SDL_Renderer* renderer,bool (*keepRunning)()) {
  auto bytes=read_file(rom);if(bytes.size()<512 || bytes.size()>512u*1024*1024){std::fprintf(stderr,"DS: invalid ROM size\n");return 1;}
  char hex[41];{pd_sha1 h;pd_sha1_init(&h);pd_sha1_update(&h,bytes.data(),bytes.size());pd_sha1_hex(&h,hex);}
  // Platinum (USA) rev 1: the retail dump, or any cart with its header (a trimmed or decrypted dump, Renegade
  // Platinum), as the Android app reads it; map art and icons come through the cart's file system, so they follow.
  bool supported=!std::strcmp(hex,pd_ds_data::sha1)||ds_platinum_cart(bytes.data(),bytes.size());
  // A language cart (ds_ports.h: Spain, Germany, France, Italy, Japan, Korea; Europe's Platinum, HeartGold and
  // SoulSilver rev 10): the US cart's reader on the cart's own save and field pointers.
  const ds_port port=supported?ds_port{}:ds_language_port((const char*)bytes.data()+12,bytes[30]);
  if(port.game==DS_PORT_PLATINUM)supported=true;
  // Diamond / Pearl (USA rev 5): Platinum's shell on their own save (ds_set_diamond); of their cart's art, the Town Map.
  const bool diamond=!supported && ds_diamond_cart(bytes.data(),bytes.size());
  if(diamond)supported=true;
  ds_set_diamond(diamond?bytes[0x0D]=='P'?2:1:0);
  ds_unsupported_label=ds_cart_label(bytes.data(),bytes.size());
  // Origin HeartGold: HeartGold's companion on its own save offsets and the tables its cart holds (OriginHeartGold.kt).
  static DsOrigin originTables;
  bool origin=!supported && ds_origin_cart(bytes.data(),bytes.size());
  if(origin){originTables=ds_read_origin(bytes);origin=!originTables.species.empty();}
  ds_set_origin(origin?&originTables:nullptr);
  static struct pd_ds_types originTypes;originTypes={"Fairy",originTables.chart.data()};
  pd_ds_types=origin?&originTypes:nullptr;
  const auto* originField=origin?pk_nds_field_game_rom(bytes.data(),uint32_t(bytes.size())):nullptr;
  // Renegade Platinum: Platinum's reader, with the names, types, moves, Fairy's chart, TMs and icon palettes its cart
  // holds (RenegadePlatinum.kt).
  static DsOrigin renegadeTables;
  bool renegade=supported && ds_renegade_platinum(bytes.data(),bytes.size());
  if(renegade){renegadeTables=ds_read_renegade(bytes);renegade=!renegadeTables.species.empty();}
  ds_set_renegade(renegade?&renegadeTables:nullptr);
  static struct pd_ds_types renegadeTypes;renegadeTypes={"Fairy",renegadeTables.chart.data()};
  if(renegade)pd_ds_types=&renegadeTypes;
  // HeartFelt Gold: HeartGold's companion on its own save offsets and the tables its cart holds.
  constexpr bool heartfeltOn=true;  // Switched off in #139 while the hack was unfinished; back on (Ayon, 2026-12-05).
  static DsOrigin heartfeltTables;
  const bool heartfeltCart=!supported && !origin && ds_heartfelt_cart(bytes.data(),bytes.size());
  bool heartfelt=heartfeltOn && heartfeltCart;
  if(heartfelt){heartfeltTables=ds_read_heartfelt(bytes);heartfelt=!heartfeltTables.species.empty();}
  ds_set_heartfelt(heartfelt?&heartfeltTables:nullptr);
  static struct pd_ds_types heartfeltTypes;heartfeltTypes={"Fairy",heartfeltTables.chart.data()};
  if(heartfelt)pd_ds_types=&heartfeltTypes;
  // Origin HeartGold's header is Japanese HeartGold's: its own reader wins over the language port's.
  const bool portJohto=!origin && (port.game==DS_PORT_HEARTGOLD || port.game==DS_PORT_SOULSILVER);
  const bool portOn=port.game==DS_PORT_PLATINUM || portJohto || port.game>=DS_PORT_BLACK;
  ds_set_port(portOn?port.saveData:0,portOn?port.system:0);
  // Sacred Gold / Storm Silver: HeartGold's reader with their own names, types and moves.
  static DsOrigin sacredTables;
  bool sacred=!supported && !origin && !heartfeltCart && ds_sacred_cart(bytes.data(),bytes.size());
  if(sacred){sacredTables=ds_read_sacred(bytes);sacred=!sacredTables.species.empty();}
  ds_set_sacred(sacred?&sacredTables:nullptr);
  // Blaze Black 2 / Volt White 2 Redux: Black 2's reader with their own names, types, moves and Fairy's chart.
  static DsOrigin reduxTables;
  bool redux=!supported && ds_redux_cart(bytes.data(),bytes.size())!=0;
  if(redux){reduxTables=ds_read_redux(bytes);redux=!reduxTables.species.empty();}
  ds_set_redux(redux?&reduxTables:nullptr);
  static struct pd_ds_types reduxTypes;reduxTypes={"Fairy",reduxTables.chart.data()};
  if(redux)pd_ds_types=&reduxTypes;
  // Moon Black 2: the Redux builds' cart reads (names, types, moves, evolutions, GUIDE) on Black 2, Gen 5's own chart.
  bool moonBlack2=!supported && !redux && ds_moon_black2_cart(bytes.data(),bytes.size());
  if(moonBlack2){reduxTables=ds_read_redux(bytes,false);moonBlack2=!reduxTables.species.empty();}
  if(moonBlack2)ds_set_redux(&reduxTables);
  ds_set_moon_black2(moonBlack2);
  struct OriginReset{~OriginReset(){ds_set_origin(nullptr);ds_set_renegade(nullptr);ds_set_heartfelt(nullptr);ds_set_sacred(nullptr);ds_set_redux(nullptr);ds_set_moon_black2(false);ds_set_unova_hack(nullptr);ds_set_boundless(nullptr);ds_set_port(0,0);ds_set_diamond(0);pd_ds_types=nullptr;pd_pmd_set_game(PD_PMD_RED,false);}} originReset;
  // HeartGold / SoulSilver: the TRAINER wing's facts only (time of day, Berry Pots, money, place) for now.
  // It only reads RAM, so a US cart's other dumps (by its header) count too.
  const bool johto=!supported&&!(heartfeltCart&&!heartfelt)&&(origin||portJohto||ds_companion_game(ds_canonical_sha1(hex))==DsGame::Johto||
                                ((!std::memcmp(bytes.data()+12,"IPKE",4)||!std::memcmp(bytes.data()+12,"IPGE",4))&&bytes[30]==0));char code[5]={};std::memcpy(code,bytes.data()+12,4);int revision=bytes[30];
  // Black, White, Black 2 and White 2 (USA / Europe rev 0): the Gen 5 reader (Gen5Reader.kt's layout). It reads RAM
  // and the cart's file system only, so any dump with the cart's header counts, as on Android.
  DsGame unova=DsGame::Unsupported;
  if(!supported && !johto){
    const DsGame known=ds_companion_game(ds_canonical_sha1(hex));
    if(ds_unova(known))unova=known;
    else if(port.game>=DS_PORT_BLACK)
      unova=port.game==DS_PORT_BLACK?DsGame::Black:port.game==DS_PORT_WHITE?DsGame::White:
            port.game==DS_PORT_BLACK2?DsGame::Black2:DsGame::White2;
    else if(revision==0){
      static const struct {const char* code;DsGame game;} carts[]={{"IRBO",DsGame::Black},{"IRAO",DsGame::White},
                                                                 {"IREO",DsGame::Black2},{"IRDO",DsGame::White2}};
      for(const auto& cart:carts)if(!std::memcmp(code,cart.code,4))unova=cart.game;
    }
  }
  // Blaze Black / Volt White: Black's reader with their own types and moves (the chart stays Gen 5's).
  static DsOrigin unovaHackTables;
  bool unovaHack=(unova==DsGame::Black||unova==DsGame::White) && ds_unova_hack_cart(bytes.data(),bytes.size());
  if(unovaHack){unovaHackTables=ds_read_unova_hack(bytes);unovaHack=!unovaHackTables.species.empty();}
  ds_set_unova_hack(unovaHack?&unovaHackTables:nullptr);
  // Boundless Black 2: Black 2's reader and RAM, with its own names, types, moves, chart, places, DEX, Town Map and GUIDE
  // from the cart; its field and battles read as Black 2's (see `field` below).
  static DsOrigin boundlessTables;
  const int boundlessBuild=!supported && !johto && unova==DsGame::Unsupported?ds_boundless_build(bytes.data(),bytes.size()):0;
  bool boundless=boundlessBuild!=0;
  if(boundless){boundlessTables=ds_read_boundless(bytes,boundlessBuild);boundless=!boundlessTables.species.empty();}
  ds_set_boundless(boundless?&boundlessTables:nullptr);
  static struct pd_ds_types boundlessTypes;boundlessTypes={"Fairy",boundlessTables.chart.data()};
  if(boundless){pd_ds_types=&boundlessTypes;unova=DsGame::Black2;}
  const bool other=johto || unova!=DsGame::Unsupported;  // a game with its own art (not Platinum's)
  // Diamond / Pearl's cart keeps Platinum's Town Map archive (/graphic/tmap_gra.narc, the same members).
  DsMapArt mapArt=supported?ds_map_art(bytes):DsMapArt{};
  auto partyArt=supported&&!diamond?ds_party_icons(bytes):std::vector<std::vector<uint32_t>>{};
  // The companion: the handheld DS core's shell (PARTY, BAG, DEX, MAP, GUIDE, BATTLE), with HeartGold, SoulSilver,
  // Black, White and their sequels' own art read from their cart.
  const DsGame shellGame=supported?DsGame::Platinum:johto?DsGame::Johto:unova;
  DsMapArt otherMap=other?ds_map_art(bytes,shellGame):DsMapArt{};
  auto otherIcons=other?ds_party_icons(bytes,shellGame):std::vector<std::vector<uint32_t>>{};
  DsMapArt& shellMap=other?otherMap:mapArt;
  const auto& shellIcons=other?otherIcons:partyArt;
  auto shell=std::make_unique<DsCompanionUi>();
  shell->init(root);shell->hostSettings=true; // SET is always this frontend's rows (frontend.cpp draws them)
  const bool soulSilverCart=johto && !std::memcmp(bytes.data()+12,"IPG",3);
  shell->set_game(shellGame,soulSilverCart);
  // Mystery Dungeon: Explorers of Sky, Time and Darkness: their own reader (pd_pmd.c) and Red Rescue Team's tabs.
  bool pmdEurope=false;
  const enum pd_pmd_game pmdGame=shellGame==DsGame::Unsupported?pd_pmd_explorers_cart(code,revision,&pmdEurope):PD_PMD_RED;
  const bool pmd=pmdGame!=PD_PMD_RED;
  static pd_pmd_state pmdState;pmdState=pd_pmd_state{};
  if(pmd){
    pd_pmd_set_game(pmdGame,pmdEurope);
    shell->set_pmd(&pmdState,pmdGame==PD_PMD_SKY?"Pokémon Mystery Dungeon: Explorers of Sky":
                             pmdGame==PD_PMD_TIME?"Pokémon Mystery Dungeon: Explorers of Time":"Pokémon Mystery Dungeon: Explorers of Darkness");
  }
  if(shellGame!=DsGame::Unsupported)shell->dexArt=ds_dex_art(bytes,shellGame);
  // CHEEVOS: the set as RetroAchievements has it (ra_sync, every quarter second while the tab is open), as GBA's.
  static pd_achievements raTab;raTab=pd_achievements{};Uint32 raSyncedAt=0;
  shell->set_achievements(&raTab);shell->achievementsNew=pd_ds_cheevos_new;
  DsCompanion shellSnap,lastGood;bool shellOpen=false;
  // The console's language (ds_language.h): a one-language cart's own, a European cart the menus'.
  const int firmwareLanguage=ds_firmware_language(code,pd_tr_language());
  auto nds=ds_core_create();active=nds.get();nds->setLanguage(firmwareLanguage);
  // BAG USE (companion_ui.h): a healing item on the party, written between frames and only with the field free (up,
  // no task, menu or battle: the Repel's gate). The move PP the PP items need is the cart's own.
  static struct { DsGame game; std::vector<uint8_t> movePp; int fieldBits; } useHost;
  useHost={shellGame,ds_heal_supported(shellGame)?ds_gen4_move_pp(bytes.data(),bytes.size(),shellGame):std::vector<uint8_t>{},0};
  if(!useHost.movePp.empty()){
    shell->itemUse.ctx=&useHost;
    shell->itemUse.targets=[](void* ctx,int item){
      auto* h=static_cast<decltype(useHost)*>(ctx);
      const bool free=(h->fieldBits&PK_NDS_FIELD_SCREEN) && !(h->fieldBits&(PK_NDS_FIELD_LOCKED|PK_NDS_FIELD_MENU|PK_NDS_FIELD_BATTLE));
      return free?ds_heal_targets(active->mainRam(),active->mainRamSize(),h->game,item,h->movePp):DsHealTargets{};
    };
    shell->itemUse.use=[](void* ctx,int item,int slot,uint32_t pid,int move){
      auto* h=static_cast<decltype(useHost)*>(ctx);
      const bool free=(h->fieldBits&PK_NDS_FIELD_SCREEN) && !(h->fieldBits&(PK_NDS_FIELD_LOCKED|PK_NDS_FIELD_MENU|PK_NDS_FIELD_BATTLE));
      if(!free)return DsHealResult::NotAvailable;
      const DsHealResult r=ds_heal_use(active->mainRam(),active->mainRamSize(),h->game,item,slot,pid,move,h->movePp,
        [](uint32_t addr,uint8_t value){
          const uint32_t word=addr&~3u,shift=(addr&3)*8;
          active->write32(word,(active->read32(word)&~(0xFFu<<shift))|uint32_t(value)<<shift);
        });
      std::fprintf(stderr,"bag use: item %d slot %d move %d -> %d\n",item,slot,move,int(r));
      return r;
    };
  }
  std::fprintf(stderr,"%s %s rev %d SHA1 %s, companion %s\n",nds->name(),code,revision,hex,renegade?"Renegade Platinum":diamond?"Diamond / Pearl":supported?"Platinum":origin?"Origin HeartGold":heartfelt?"HeartFelt Gold":sacred?"Sacred Gold / Storm Silver":moonBlack2?"Moon Black 2":redux?"Black 2 / White 2 Redux":unovaHack?"Blaze Black / Volt White":boundless?"Boundless Black 2":johto?"HeartGold / SoulSilver":other?"Black / White":pmd?"Mystery Dungeon: Explorers":"unsupported");
  std::deque<std::vector<uint8_t>> rewindRing;int rewindTick=0,rewindStep=0;
  std::string err;if(!nds->boot(rom,bytes,err)){std::fprintf(stderr,"DS boot failed: %s\n",err.c_str());return 1;}
  std::filesystem::path dir=std::filesystem::u8path(root);auto romPath=std::filesystem::u8path(rom);auto filename=romPath.filename().u8string();
  std::filesystem::create_directories(dir/"saves");std::filesystem::create_directories(dir/"states");
  // melonDS's save beside the ROM (ds_save_path): its startup backups then go to DATA/backups, not into that folder.
  std::string save=ds_save_path(rom,root,nds->saveBesideRom());
  std::string tag=nds->stateTag(),state=(dir/"states"/(filename+tag+".ss")).u8string();
  std::string backups=(dir/"backups").u8string();const char* backupDir=pocket_backup_dir;
  if(nds->saveBesideRom() && !pocket_backup_dir)pocket_backup_dir=backups.c_str();
  bool backedUp=pocket_save_backup(save.c_str(),std::time(nullptr));
  pocket_backup_dir=backupDir;
  if(!backedUp)return 1;
  std::fprintf(stderr,"DS save: %s\n",save.c_str());
  if(std::filesystem::exists(std::filesystem::u8path(save))) {auto data=read_file(save);if(data.empty() || !nds->loadBattery(data)){std::fprintf(stderr,"DS: save size mismatch; refusing to overwrite it\n");return 1;}}
  std::string config=(dir/"ds-settings.ini").string(),resume=(dir/"states"/(filename+tag+".resume.ss")).u8string();
  DsPrefs prefs=load_prefs(config);
  // LOOK: THIS GAME (game_look.h): this game's own SHADER and COLORS over ds-settings.ini's, in DATA/game-looks (the
  // file GBA games use too; FILTER, GRID and BRIGHTNESS in it stay as they are for the GBA side's sake).
  char lookPath[1100];game_look_path(lookPath,sizeof lookPath,root,filename.c_str());
  game_look ownLook{prefs.shader,prefs.colors,PD_FILTER_OFF,1,100,{0}};
  std::snprintf(ownLook.preset,sizeof ownLook.preset,"%s",pd_ds_preset);
  bool gameLook=game_look_load(lookPath,&ownLook);
  if(gameLook){prefs.shader=ownLook.shader;prefs.colors=ownLook.colors;}
  // PRESET: the game's own pick under LOOK: THIS GAME, else the host's.
  auto presetRel=[&]()->std::string{return gameLook?ownLook.preset:pd_ds_preset;};
  auto presetFull=[&]()->std::string{const std::string rel=presetRel();return rel.empty()?std::string():(dir/"shaders"/std::filesystem::u8path(rel)).u8string();};
  if(auto value=std::getenv("POCKET_DS_RESUME"))prefs.resume=std::strcmp(value,"0")!=0;
  if(auto value=std::getenv("POCKET_DS_BATTLE"))prefs.battle=std::clamp(std::atoi(value),0,1);
  if(auto value=std::getenv("POCKET_DS_RESOLUTION"))prefs.resolution=std::clamp(std::atoi(value),1,8);
  bool autoResumed=false;
  // AUTOSAVE (../autosave.h): a state kept after each big moment (states/<rom><tag>.autosave.ss, its picture and
  // summary beside it), and the save's own summary as the game last wrote it (.saved.ini). When the autosave is
  // further on than the save (closed without saving in the game, and not left properly since), the card asks first:
  // RESTORE AUTOSAVE or PLAY FROM SAVE. A state never carries the save here, so the save file is never written by it.
  const bool autosaveGame=shellGame!=DsGame::Unsupported && !pmd;
  const std::string autosaveState=(dir/"states"/(filename+tag+".autosave.ss")).u8string(),
                    autosaveInfo=(dir/"states"/(filename+tag+".autosave.ini")).u8string(),
                    autosaveSaved=(dir/"states"/(filename+tag+".saved.ini")).u8string();
  autosave_info autosaveMine,autosaveSave;autosave_info_init(&autosaveMine);autosave_info_init(&autosaveSave);
  autosave_watch autosaveWatch{};
  bool autosaveAsk=false;int autosaveSel=0;
  std::vector<uint32_t> autosaveThumb;
  if(autosaveGame && autosave_on(pd_ds_autosave,ra_hardcore(),false) && autosave_info_read(autosaveInfo.c_str(),&autosaveMine)){
    const long long saveTime=ds_file_time(save);
    if(!autosave_info_read(autosaveSaved.c_str(),&autosaveSave) || std::llabs(autosaveSave.saveTime-saveTime)>2)
      autosave_info_init(&autosaveSave);  // the save changed since (or was never seen): only its date is known
    autosaveSave.sum.when=saveTime;
    const long long resumeTime=prefs.resume?ds_file_time(resume):0;
    autosaveAsk=autosave_ask(&autosaveMine,std::filesystem::exists(std::filesystem::u8path(autosaveState)),saveTime,resumeTime,&autosaveSave);
    if(autosaveAsk){
      auto pic=read_file(autosaveState+".thumb");
      if(pic.size()==sizeof(uint32_t)*PD_STATE_THUMB_W*PD_STATE_THUMB_H){
        autosaveThumb.resize(PD_STATE_THUMB_W*PD_STATE_THUMB_H);std::memcpy(autosaveThumb.data(),pic.data(),pic.size());}
      std::fprintf(stderr,"autosave: further on than the save, asking\n");
    }
  }
  if(prefs.resume && !autosaveAsk && std::filesystem::exists(resume)){
    if(std::filesystem::exists(std::filesystem::u8path(save)) && std::filesystem::last_write_time(std::filesystem::u8path(save))>std::filesystem::last_write_time(resume)){
      std::fprintf(stderr,"DS resume skipped: battery save is newer\n");
    }else{
      // Deserialize into a separate console: a failed load can mutate its target.
      // Keep the fresh console and the supplied battery save intact on failure.
      auto candidate=ds_core_create();candidate->setLanguage(firmwareLanguage);std::string problem;
      auto data=read_file(resume);
      if(data.size()<8)std::fprintf(stderr,"DS resume ignored: truncated state; booting normally\n");
      else {
      bool ready=candidate->boot(rom,bytes,problem);
      if(ready && candidate->loadState(data,false,problem)){
        // The file's save wins over the state's copy (they match unless the file changed since the capture).
        if(std::filesystem::exists(std::filesystem::u8path(save)))candidate->restoreBattery(nds->battery(),false);
        nds=std::move(candidate);active=nds.get();autoResumed=true;std::fprintf(stderr,"DS auto-resumed at core frame %llu\n",(unsigned long long)nds->frameCount());
      }else std::fprintf(stderr,"DS resume ignored: %s; booting normally\n",problem.c_str());
      }
    }
  }
  // CHEATS (melonDS): this cart's Action Replay DS codes in DATA/cheats/<CRC32>.cheats, the GBA host's place for them.
  struct CheatList{pd_cheats c;CheatList(){pd_cheats_init(&c,true);}~CheatList(){pd_cheats_free(&c);}} cheatList;
  pd_cheats& cheats=cheatList.c;
  const std::filesystem::path cheatDir=dir/"cheats";
  {char p[1100];pd_cheats_path(p,sizeof p,cheatDir.u8string().c_str(),pd_crc32(bytes.data(),bytes.size()));pd_cheats_load(&cheats,p);
   if(bytes.size()>=16){std::memcpy(cheats.dsCode,bytes.data()+12,4);cheats.dsCode[4]=0;}}
  // RetroAchievements: this cart's set (its DS hash) when you're signed in; its lines show here until the game ends.
  struct RaGame{ra_say_fn host;RaGame():host(ra_set_say(ra_line)){raLines.clear();}
    ~RaGame(){ra_unload_game();ra_set_paused(false,nullptr);ra_set_say(host);raLines.clear();}} raGame;
  {const ra_ds_memory mem{nullptr,ra_ram,ra_dtcm};ra_load_ds(bytes.data(),bytes.size(),&mem);}
  // HEAL: each move's PP, read while the cart is still here.
  const std::vector<uint8_t> healPp=ds_move_pp(bytes.data(),bytes.size(),shellGame);
  bytes.clear();bytes.shrink_to_fit();
  if(!nds->start(err)){std::fprintf(stderr,"DS start failed: %s\n",err.c_str());return 1;}
  // The enabled codes to the core while the master switch is on; none otherwise (melonDS's list replaced whole).
  // RetroAchievements pause while cheats are on or SHINY ODDS is raised.
  bool cheatsActive=false,shinyRaised=false;
  auto raPause=[&]{
    ra_set_paused(cheatsActive || shinyRaised,cheatsActive?"Achievements are paused while cheats are on":
                  "Achievements are paused while SHINY ODDS is raised");
  };
  auto applyCheats=[&]{
    if(!nds->cheatsSupported())return;
    std::vector<std::vector<uint32_t>> codes;
    if(pd_ds_cheats){
      uint32_t* words=nullptr;int* lengths=nullptr;const int n=pd_cheats_ds_words(&cheats,&words,&lengths);
      for(int i=0,at=0;i<n;at+=lengths[i],i++)codes.emplace_back(words+at,words+at+lengths[i]);
      std::free(words);std::free(lengths);
    }
    nds->setCheats(codes);
    cheatsActive=!codes.empty();
    raPause();
    if(!codes.empty())std::fprintf(stderr,"DS cheats: %zu on\n",codes.size());
  };
  applyCheats();
  // SET > CHEATS' page: the master switch, a row a code, ADD FROM CLIPBOARD, IMPORT <file> for DATA/cheats' files,
  // REMOVE / DONE. B goes back to SET.
  // cheatAsking: REMOVE ALL's question in the page's place, CANCEL first.
  bool cheatPage=false,cheatRemoving=false,cheatAsking=false;int cheatSel=0;std::string cheatNote;std::vector<std::string> cheatFiles;
  auto cheatFilesList=[&]{
    cheatFiles.clear();std::error_code ec;
    for(const auto& e:std::filesystem::directory_iterator(cheatDir,ec)){
      if(!e.is_regular_file(ec))continue;
      std::string name=e.path().filename().u8string(),ext=e.path().extension().u8string();
      for(char& ch:ext)ch=char(std::tolower((unsigned char)ch));
      bool ours=name.size()==15 && ext==".cheats" && std::all_of(name.begin(),name.begin()+8,[](char ch){return std::isxdigit((unsigned char)ch)!=0;});
      if(!ours && (ext==".cht" || ext==".cheats" || ext==".dat"))cheatFiles.push_back(name);
    }
    std::sort(cheatFiles.begin(),cheatFiles.end());
    if(cheatFiles.size()>16)cheatFiles.resize(16);
  };
  auto cheatsKept=[&]{
    std::error_code ec;std::filesystem::create_directories(cheatDir,ec);
    if(!pd_cheats_save(&cheats))cheatNote="COULDN'T KEEP THEM";
    applyCheats();
  };
  auto cheatRows=[&]{return 1+cheats.count+1+int(cheatFiles.size())+(!cheats.count?0:cheatRemoving?2:1);};
  auto cheatAct=[&](int row){
    if(cheatAsking){
      cheatAsking=false;
      if(row==1){
        const int gone=pd_cheats_remove_all(&cheats);
        cheatNote=gone<0?"COULDN'T SAVE IT: YOUR CODES ARE STILL HERE":std::to_string(gone)+" REMOVED";
        if(gone>=0)applyCheats();
        cheatRemoving=false;cheatSel=0;
      }else cheatSel=cheatRows()-2; // back on REMOVE ALL
      return;
    }
    const int n=cheats.count,files=int(cheatFiles.size());
    if(row==0){pd_ds_cheats=!pd_ds_cheats;if(pd_ds_cheats_saved)pd_ds_cheats_saved(pd_ds_cheats);applyCheats();return;}
    if(row<=n){
      if(cheatRemoving){pd_cheats_remove(&cheats,row-1);if(!cheats.count)cheatRemoving=false;}
      else cheats.list[row-1].enabled=!cheats.list[row-1].enabled;
      cheatsKept();return;
    }
    if(row==n+1){
      char* clip=SDL_HasClipboardText()?SDL_GetClipboardText():nullptr;
      if(!clip || !*clip){cheatNote="NOTHING COPIED";SDL_free(clip);return;}
      char name[PD_CHEAT_NAME];std::snprintf(name,sizeof name,"CODE %d",n+1);const char* code=clip;
      if(const char* nl=std::strchr(clip,'\n')){
        // A first line with words in it (not a code) names the code under it.
        size_t len=size_t(nl-clip);bool words=false;
        for(size_t i=0;i<len;i++)words|=std::isalpha((unsigned char)clip[i]) && !std::isxdigit((unsigned char)clip[i]);
        while(len>0 && (clip[len-1]=='\r' || clip[len-1]==' ' || clip[len-1]=='\t'))len--;
        if(words){std::snprintf(name,sizeof name,"%.*s",int(std::min(len,sizeof name-1)),clip);code=nl+1;}
      }
      char bad[64]="";
      if(pd_cheats_add(&cheats,name,code,PD_CHEAT_AUTO,nullptr,bad,sizeof bad)){cheatNote="ADDED, ON";cheatsKept();}
      else cheatNote=std::string("NOT A CODE: ")+bad;
      SDL_free(clip);return;
    }
    if(row<=n+1+files){
      const std::string& file=cheatFiles[size_t(row-n-2)];
      const auto path=cheatDir/std::filesystem::u8path(file);std::error_code ec;
      if(std::filesystem::file_size(path,ec)>PD_CHEAT_DB_MAX){cheatNote="TOO BIG";return;}
      auto data=read_file(path.u8string());
      if(data.empty() || data.size()>PD_CHEAT_DB_MAX){cheatNote=data.empty()?"EMPTY OR UNREADABLE":"TOO BIG";return;}
      std::string fallback=std::filesystem::u8path(file).stem().u8string();
      pd_cheat_import r=pd_cheats_import(&cheats,data.data(),data.size(),fallback.c_str(),nullptr);
      char note[96];int len=std::snprintf(note,sizeof note,"%d IN, OFF",r.added);
      if(r.badCheats && len>0 && len<int(sizeof note))len+=std::snprintf(note+len,sizeof note-size_t(len),", %d LEFT OUT",r.badCheats);
      if(r.duplicates && len>0 && len<int(sizeof note))std::snprintf(note+len,sizeof note-size_t(len),", %d ALREADY IN",r.duplicates);
      if(!r.added && !r.badCheats && !r.duplicates)std::snprintf(note,sizeof note,"NO CHEATS FOR THIS GAME IN IT");
      cheatNote=note;if(r.added)cheatsKept();return;
    }
    if(cheatRemoving && row==n+2+files){cheatAsking=true;cheatNote.clear();cheatSel=0;return;}
    cheatRemoving=!cheatRemoving;
    cheatSel=cheatRows()-1; // REMOVE turns into DONE under the cursor, REMOVE ALL above it
  };
  Audio audio;SDL_AudioSpec want{},got{};want.freq=32768;want.format=AUDIO_S16SYS;want.channels=2;want.samples=512;
  audio.id=SDL_OpenAudioDevice(nullptr,0,&want,&got,SDL_AUDIO_ALLOW_FREQUENCY_CHANGE);
  if(audio.id){audio.stream=SDL_NewAudioStream(AUDIO_S16SYS,2,int(std::lround(nds->audioRate())),got.format,got.channels,got.freq);SDL_PauseAudioDevice(audio.id,0);}
  Texture top{SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,256,192)};
  Texture touchTex{SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,256,192)};
  Texture overlay{SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,341,256)};
  Texture ui{SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGB888,SDL_TEXTUREACCESS_STREAMING,341,256)};
  if(!top.p || !touchTex.p || !ui.p || !overlay.p)return 1;
  SDL_SetTextureBlendMode(overlay.p,SDL_BLENDMODE_BLEND);
  std::vector<uint32_t> uiPixels(341*256);pd_canvas canvas;pd_canvas_init(&canvas,341,256,uiPixels.data());
  Texture wingTex[2]{{SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGB888,SDL_TEXTUREACCESS_STREAMING,WING_W,WING_H)},{SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGB888,SDL_TEXTUREACCESS_STREAMING,WING_W,WING_H)}};
  std::vector<uint32_t> wingPixels(size_t(WING_W)*WING_H);
  Texture pieceTex{SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,256,192)};
  Texture pieceLabel{SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,128,32)};
  Texture cardLabel{SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGB888,SDL_TEXTUREACCESS_STREAMING,192,24)};
  if(pieceTex.p)SDL_SetTextureBlendMode(pieceTex.p,SDL_BLENDMODE_BLEND);
  Texture bandTex{SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,BAND_TEX_W,BAND_TEX_H)};
  if(bandTex.p){SDL_SetTextureBlendMode(bandTex.p,SDL_BLENDMODE_BLEND);SDL_SetTextureScaleMode(bandTex.p,SDL_ScaleModeLinear);}
  const DsPieceGame* pieceGame=diamond?&ds_pieces_diamond::GAME:ds_pieces_game(code);
  // ONE SCREEN's overlays (HGSS: the X menu and the save prompt's YES / NO, lifted off the touch screen onto the top).
  const DsPieceGame* overlayGame=ds_pieces_overlays(code);
  const DsPieceGame* stripGame=nullptr;    // the game whose screen stripScreen is: TOUCH PIECES' or the overlays'
  const DsPieceGame* pieceLayGame=nullptr; // the game pieceLay was laid out from
  // ONE SCREEN's menu pages (touch_pieces.h): the page shown, and its debounce.
  const DsPages* menuPages=ds_pages_for(code);
  int menuPage=-1,pageSeenAt=-1,pageHit=0,pageMiss=0;bool pageSolid=false;
  DsPieceLayout pieceLay;int pointerPiece=-1;  // TOUCH PIECES as last drawn; the piece a press began on
  // Platinum rev 0 runs on rev 1's field addresses (its party, field and battle structs sit at the same places).
  // HeartGold and SoulSilver (USA) run on the app's HeartGold field read too: BATTLE, auto battles, touch moments;
  // Black, White and their sequels on the app's Gen 5 field reads. HeartFelt Gold runs on HeartGold's too: its ARM9 is
  // retail's decompressed (the same size, its functions and literal pools where HeartGold's are: every pk_nds_call and
  // touch-app function's bytes match US SoulSilver's) and overlay 1 the same where the field map's template and the
  // menus sit; it keeps retail's FieldSystem pointer, battle template, BattleSystem and battle mons (a headless
  // trainer fight). So BATTLE, auto battles, touch moments and EXPAND work as HeartGold's.
  // Boundless Black 2 is Black 2 edited in place (its statics and overlays where Black 2 has them, as PokeDaisy found), so
  // it runs on Black 2's.
  const auto* field=diamond?nullptr:supported?pk_nds_field_game(code,!std::strcmp(code,"CPUE")?1:revision):
    origin?originField:heartfelt?pk_nds_field_game("IPKE",0):other?pk_nds_field_game(boundless?"IREO":code,portOn?revision:0):nullptr;
  // Diamond / Pearl: no field rules, but their battles are read (pk_nds_battle_game's table: the BATTLE tab, the cards,
  // the battle's touch bits).
  const auto* battleField=diamond?pk_nds_battle_game(code,revision):field;
  // EXPAND (ASPECT on EXPAND, melonDS, a game with field rules): the world drawn past the top screen's edges, with the
  // GBA's camera (wide_camera.h): ZOOM IN / OUT step it on the overworld; battles, menus and (AUTO ZOOM IN) text boxes
  // pull in to the closest view.
  // ONE SCREEN's Gen 5 battle buttons and X menu (ds_band.h), told by the game's memory.
  const bool unovaBand=field && field->gen==5,sequelBand=unovaBand && field->battleOverlay==167;
  const DsPieceGame* unovaBattle=!unovaBand?nullptr:sequelBand?&ds_band_black2::GAME:&ds_band_black::GAME;
  const DsPieceGame* unovaMenu=!unovaBand?nullptr:sequelBand?&ds_band_xmenu::BLACK2_GAME:&ds_band_xmenu::BLACK_GAME;
  // ONE SCREEN before the overworld (ds_start.h): the intro's choices and the name keyboard, told by their pixels while the
  // field isn't there yet; and MENU AT THE EDGE, the column of the game's menu buttons (none in Platinum, whose X menu is
  // on the top screen).
  const DsPieceGame* startGame=field?ds_start_game(heartfelt || origin?"IPKE":code):nullptr;
  const DsPages* namePages=field?ds_start_name_pages(unovaBand):nullptr;const DsPages* pageSet=menuPages;
  const DsPieceGame* edgeGame=!field?nullptr:unovaBand?&ds_edge_unova::GAME:overlayGame?&ds_edge_hgss::GAME:nullptr;
  DsStartKeys startKeys;DsEdgeMenu edgeMenu;DsPieceLayout edgeLay;
  int edgeOn=0,edgeOff=0,edgeTap=0,edgeX=0,edgeY=0,edgeLearn=0,startMark=0;bool edgeUp=false;
  int xmenuBare=0;  // frames the X menu has run without a button drawn (sliding in or out)
  // Gen 4's battle band has a cursor of its own while it shows (bandKeys): the D-pad moves it, A and B tap the game's
  // buttons. bandHeld / bandBlock: the game's keys last frame, and those kept from it until they're let go.
  DsBattleView bandView{};DsBattleStrip bandStrip;int bandCommand=0,bandSettle=0,bandLinger=0;std::pair<int,int> bandLast{-1,0};bool bandKeys=false;uint32_t bandHeld=0,bandBlock=0;
  const bool expand=pd_ds_expand && field && nds->wideAvailable();
  if(expand)nds->wideEnable(true);
  std::fprintf(stderr,"DS EXPAND %s\n",expand?"on":"off");
  struct wide_camera wideCam{};float wideLevels[WIDE_CAMERA_LEVELS];int wideLevelCount=1;
  Texture wideTex,wideHiTex;int wideTexW=0,wideTexH=0,wideHiTexW=0,wideHiTexH=0;std::vector<uint32_t> widePixels;bool wideMargins=false;
  // DS RESOLUTION: the scale asked for last and the one in effect, and each screen's texture at it.
  int resolutionAsked=0,resolutionNow=1;Texture hiTex[2];int hiW[2]={0,0},hiH[2]={0,0};
  // A screen into its box: at DS RESOLUTION's scale where it's on (drawn as is: SHADER and COLORS work on the DS's
  // own pixels), else the 1x picture through draw_screen.
  auto drawDs=[&](int screen,SDL_Texture* t,const DsBox& box){
    if(!box.shown())return;
    int w=0,h=0;const uint32_t* hi=nds->framebufferHi(screen,&w,&h);
    if(hi && (w!=hiW[screen] || h!=hiH[screen])){
      if(hiTex[screen].p)SDL_DestroyTexture(hiTex[screen].p);
      hiTex[screen].p=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,w,h);
      if(hiTex[screen].p)SDL_SetTextureScaleMode(hiTex[screen].p,SDL_ScaleModeLinear);
      hiW[screen]=w;hiH[screen]=h;
    }
    if(hi && hiTex[screen].p){
      SDL_Rect dst{box.x,box.y,box.w,box.h};SDL_UpdateTexture(hiTex[screen].p,nullptr,hi,w*4);SDL_RenderCopy(renderer,hiTex[screen].p,nullptr,&dst);
      return;
    }
    draw_screen(renderer,t,nds->framebuffer(screen),box);
  };
  bool& bottom=prefs.bottom;
  bool done=false,showCompanion=false,showQuick=false,paused=false,failed=false;
  int quickSelected=0;uint32_t blocked=0;
  bool layoutPick=false;int layoutSel=0,layoutScroll=0,layoutTiles[DSL_COUNT][4]={};
  // R3: a tap steps DS LAYOUT (skipping layouts drawn the same on this window), a hold opens the picker; the
  // layout's name shows a moment either way (toast). r3Chord: L3 + R3 went to FULLSCREEN, no step.
  uint32_t r3Since=0;bool r3Held=false,r3Chord=false;std::string toast;uint32_t toastUntil=0;
  // FULL SCREEN CARDS (pd_ds_full_screen): a battle plays in ONE SCREEN (fsLayout stands in for DS LAYOUT's pick,
  // which comes back as the battle ends; fsBattle: that's now, as of the last battle read); R3 peeks at the touch
  // screen then: a tap pins it (peekPin), a hold shows it while held (peekHold). While it shows, the D-pad moves a
  // pointer, A taps (held, a drag) and B or R3 puts it away. HIDE CARDS: cardsOff.
  const bool fullScreen=pd_ds_full_screen;int fsLayout=DSL_ONE;bool fsBattle=false,peekPin=false,peekHold=false,cardsOff=false;
  ukit* cardKit=nullptr;pd_snapshot cardBattle{};battle_card_info cardInfo{};int cardReadAt=-100;
  battle_box_info dsBox{};struct battle_box_place dsBoxAt{};  // FULL SCREEN CARDS: the battle boxes in ONE SCREEN's band
  pd_snapshot wingBattle{};int wingReadAt=-100;  // BATTLE WINGS' read of the battle, as the cards'
  // SECOND SCREEN: on with the setting, off with the game (its destructor).
  DsSecondScreen second;second.follow(pd_ds_second_screen);
  pd_snapshot secondBattle{};battle_card_info secondCard{};
  // FF TOGGLE (L3 by default): three frames a turn, muted. ZOOM: WING ROOM for this run (-1 the setting's).
  bool fastForward=false;int zoomStep=0,zoomRoom=-1;
  double ffOwed=0,ffFrameMs=0;std::vector<int16_t> ffSound,ffOut;  // FF SPEED's fraction carried; a frame's cost
  auto showToast=[&](const char* text){toast=text;toastUntil=SDL_GetTicks()+1500;std::fprintf(stderr,"DS LAYOUT %s\n",text);};
  // MUTE GAME flipped (the MUTE hotkey, the quick menu's MUTE tile): heard at once, kept in the host's settings.
  // HEAL (the quick menu's tile, the HEAL PARTY hotkey): asked first, then written between two frames of the free field.
  // healWhy: why not now (nullptr = it can be).
  const bool healOk=field && !healPp.empty();
  bool healAsk=false;int healSel=1;game_sheet healSheet{};
  int healTap=-1;  // an answer clicked or touched
  auto healWhy=[&]()->const char*{
    if(useHost.fieldBits&PK_NDS_FIELD_BATTLE)return "Not in a battle";
    return (useHost.fieldBits&PK_NDS_FIELD_SCREEN) && !(useHost.fieldBits&(PK_NDS_FIELD_LOCKED|PK_NDS_FIELD_MENU))?nullptr:"Not now";
  };
  auto toggleMute=[&](){pd_ds_muted=!pd_ds_muted;if(pd_ds_muted_saved)pd_ds_muted_saved(pd_ds_muted);showToast(pd_ds_muted?"GAME MUTED":"GAME SOUND ON");};
  int setting=0,touchX=128,touchY=96;uint32_t keys=0,lastActivityKeys=0,wingActivity=SDL_GetTicks(),wingSign=0;unsigned repeat[8]={};int frame=0,lastPhase=-1,overrideScreen=-1;
  const int raw[]={1,0,11,10,9,8,2,3,15,-1,12,13};const bool rawTrimui=std::getenv("POCKET_RAW_TRIMUI")!=nullptr;
  struct Press{int at,n;uint32_t mask;};std::vector<Press> script,hostScript;
  // POCKET_DS_REWIND=AT:FRAMES holds REWIND from loop frame AT for FRAMES (headless checks).
  int rewindAt=-1,rewindFor=0;if(auto s=std::getenv("POCKET_DS_REWIND"))std::sscanf(s,"%d:%d",&rewindAt,&rewindFor);
  if(auto s=std::getenv("POCKET_DS_KEYS")){std::string text=s;size_t pos=0;while(pos<text.size()){Press p{};int used=0;if(std::sscanf(text.c_str()+pos,"%d:%u:%d%n",&p.at,&p.mask,&p.n,&used)!=3)break;script.push_back(p);pos+=used+1;}}
  if(auto s=std::getenv("POCKET_DS_HOST_KEYS")){std::string text=s;size_t pos=0;while(pos<text.size()){Press p{};int used=0;if(std::sscanf(text.c_str()+pos,"%d:%u:%d%n",&p.at,&p.mask,&p.n,&used)!=3)break;hostScript.push_back(p);pos+=used+1;}}
  int companionAt=std::getenv("POCKET_DS_COMPANION_AT")?std::atoi(std::getenv("POCKET_DS_COMPANION_AT")):-1;
  // Tests: HOTKEYS actions (main.c's HA_* numbers) as if their buttons were pressed, frame:action pairs.
  std::vector<std::pair<int,int>> actionScript;
  if(auto s=std::getenv("POCKET_DS_ACTIONS")){int at,a,used;const char* p=s;while(std::sscanf(p,"%d:%d%n",&at,&a,&used)==2){actionScript.push_back({at,a});p+=used;if(*p!=',')break;p++;}}
  // Tests: left-button presses pushed through SDL's own queue (frame:x:y:frames, window pixels).
  struct Tap{int at,x,y,n;};std::vector<Tap> hostTaps;
  if(auto s=std::getenv("POCKET_DS_HOST_TAPS")){std::string text=s;size_t pos=0;while(pos<text.size()){Tap t{};int used=0;if(std::sscanf(text.c_str()+pos,"%d:%d:%d:%d%n",&t.at,&t.x,&t.y,&t.n,&used)!=4)break;hostTaps.push_back(t);pos+=used+1;}}
  // The mouse's left button and a finger on a touch display press the DS touch screen where it's drawn.
  bool pointerDown=false;const char* driver=SDL_GetCurrentVideoDriver();const bool headless=driver && (!std::strcmp(driver,"dummy") || !std::strcmp(driver,"offscreen"));int pointerX=0,pointerY=0;SDL_FingerID pointerFinger=-1;
  DsPlacement touchPlace;  // where the touch screen was last drawn, in output pixels (none = not shown)
  DsPopout pop;int focusCheck=-1;  // TOUCH WINDOW; the frame a window lost focus (paused if neither has it after)
  // The wings as last drawn: a tap on one opens the companion, as in a GBA game; the right wing's buttons do their own.
  DsBox wingBoxes[2]{};int wingAction=-1;
  // DS LAYOUT: ONE SCREEN floats the touch screen in when the game wants it (PK_NDS_FIELD_TOUCH, held a few frames
  // so a flicker doesn't flash it). A game without touch rules can't say so, so its ONE SCREEN is PICTURE IN PICTURE.
  int touchOn=0,touchOff=0;bool touchWanted=false;
  // ONE SCREEN's battle strip (touch_pieces.h): the command or move screen showing on the touch screen, once seen two
  // frames running, and gone after three without it.
  bool inBattleNow=false;
  int stripScreen=-1,stripSeen=-1,stripOn=0,stripOff=0;bool pageSeen=false;int pageOn=0,choiceOn=0;
  // TOUCH IN WING's pop out: a tap on the wing's TOUCH SCREEN card grows the touch screen over the dimmed game (the
  // game keeps running), where taps press it; a tap outside it, or B, puts it back. Neither of those taps reaches the
  // game or the wing. popAnim runs 0 (in the wing) to 1 (popped out).
  DsBox wingCard{};bool popTarget=false;float popAnim=0;
  auto inBox=[](const DsBox& b,float px,float py){return b.shown() && px>=b.x && py>=b.y && px<b.x+b.w && py<b.y+b.h;};
  // A press: true when the touch screen (or the pop out) took it, so the wing doesn't.
  auto pointerAt=[&](float px,float py,bool start)->bool{
    if(start && !pd_ds_game_touch_off && !showCompanion && !showQuick && !paused){
      if(popTarget){
        if(popAnim<1 || !inBox(touchPlace.touch,px,py)){if(!inBox(touchPlace.touch,px,py))popTarget=false;pointerDown=false;return true;}
      }else if(inBox(wingCard,px,py)){popTarget=true;pointerDown=false;return true;}
    }
    // MENU AT THE EDGE: a press on a button picks it, whatever the finger does next.
    if(edgeUp && !pd_ds_game_touch_off && !showCompanion && !showQuick && !paused){
      int ex=0,ey=0;const int piece=ds_pieces_hit(*edgeGame,edgeLay,int(px),int(py),ex,ey);
      if(piece>=0){
        if(start && edgeGame==&ds_edge_unova::GAME)edgeMenu.press(piece);
        else if(start){edgeTap=8;edgeX=ex;edgeY=ey;}
        return true;
      }
    }
    if(pd_ds_game_touch_off || !ds_touch_shown(touchPlace) || showCompanion || showQuick || paused){pointerDown=false;return false;}
    int x,y;
    if(touchPlace.pieces && pieceLay.shown()){
      if(start)pointerPiece=ds_pieces_hit(*pieceLayGame,pieceLay,int(px),int(py),x,y);
      else if(pointerPiece>=0 && pointerPiece<int(pieceLay.placed.size()))ds_pieces_drag(*pieceLayGame,pieceLay,pointerPiece,int(px),int(py),x,y);
      else {pointerDown=false;return false;}
      if(pointerPiece<0){if(start)pointerDown=false;return pointerDown;}
    }else if(!ds_touch_at(touchPlace,int(px),int(py),!start,x,y)){if(start)pointerDown=false;return pointerDown;}
    pointerX=x;pointerY=y;if(start)pointerDown=true;
    return true;
  };
  // A press on a wing that the touch screen didn't take: the right wing's buttons, else the companion.
  auto wingTap=[&](float px,float py){
    if(showCompanion || showQuick || paused)return;
    const SDL_Point at{int(px),int(py)};
    for(int i=0;i<WING_BUTTONS;i++)if(wingButtons[i].w>0 && SDL_PointInRect(&at,&wingButtons[i])){wingAction=i;return;}
    for(const DsBox& b:wingBoxes)if(b.shown() && at.x>=b.x && at.y>=b.y && at.x<b.x+b.w && at.y<b.y+b.h){wingAction=WING_COMPANION;return;}
  };
  // Mouse events are in window coordinates; the picture is laid out in the renderer's output pixels.
  auto toOutput=[&](int wx,int wy,float& px,float& py){
    int ww=1,wh=1,ow=1,oh=1;SDL_GetWindowSize(SDL_RenderGetWindow(renderer),&ww,&wh);
    if(pd_ds_point){pd_ds_point(float(wx)/std::max(1,ww),float(wy)/std::max(1,wh),&px,&py);return;}
    SDL_GetRendererOutputSize(renderer,&ow,&oh);
    px=float(wx)*ow/std::max(1,ww);py=float(wy)*oh/std::max(1,wh);
  };
  // DOCKED (the host's SCREEN setting, docked.h): a DS LAYOUT of its own (lay points at the one in use), switched as
  // the game's window goes to the TV and back. The controller stylus: the right stick moves a pointer over the touch
  // screen (floating it in where the layout hides it), R3 presses while it shows. It and SELECT + the D-pad share one
  // point (touchX / touchY), so either picks up where the other left it.
  // A DS LAYOUT that follows AUTO: lay points at autoLay, AUTO's pick, asked again each frame; a layout stepped to by
  // hand (a hotkey, R3, the picker) becomes the player's pick.
  bool docked=pd_ds_docked && pd_ds_docked();int* lay=nullptr;int autoLay=DSL_ONE,autoLayWas=DSL_ONE;dsDocked=docked;
  auto layPick=[&]()->int&{return docked?prefs.dockedLayout:prefs.layout;};
  auto pointLay=[&]{
    if(layPick()==DSL_AUTO){
      int a=pd_ds_auto_layout?pd_ds_auto_layout():-1;
      autoLay=a>=0 && a<DSL_COUNT?a:docked?DSL_WINGS:DSL_ONE;autoLayWas=autoLay;
    }
    lay=fsBattle?&fsLayout:layPick()==DSL_AUTO?&autoLay:&layPick();
  };
  pointLay();
  std::fprintf(stderr,"DS DOCKED %s, layout %s\n",docked?"on":"off",ds_layout_name(*lay));
  pocket_stylus stylus{};bool stylusR3=false;float rightX=0,rightY=0;uint32_t stylusTick=SDL_GetTicks();
  // Tests: the right stick held, frame:x:y:frames (x and y -1..1), comma separated.
  struct Stick{int at,n;float x,y;};std::vector<Stick> stickScript;
  if(auto v=std::getenv("POCKET_DS_STICK")){const char* q=v;Stick st{};int used=0;
    while(std::sscanf(q,"%d:%f:%f:%d%n",&st.at,&st.x,&st.y,&st.n,&used)==4){stickScript.push_back(st);q+=used;if(*q!=',')break;q++;}}
  uint64_t started=SDL_GetPerformanceCounter();uint32_t lastWrites=nds->batteryWrites();int quiet=autoResumed?60:0;
  // AUTOSAVE: the game's saves flushed to the file so far, when the save's summary is due (a second after a save, or
  // the first time on the field after a boot from the save), and whether the game in memory came from a state.
  DsCompanion autosaveGood;int autosaveGoodAt=-1000;
  unsigned autosaveFlushes=0;int savedInfoDue=-1;bool savedInfoSeen=false,stateLoaded=autoResumed;
  const char* autosaveNow=std::getenv("POCKET_AUTOSAVE_NOW");  // tests: <frame>[,KIND] keeps one then
  while(!done && keepRunning() && (!limit || frame<limit)) {
    DsPrefs previous=prefs;
    if(bool now=pd_ds_docked && pd_ds_docked();now!=docked){
      docked=now;dsDocked=docked;pointLay();
      showToast((std::string(docked?"DOCKED: ":"HANDHELD: ")+(lay==&autoLay?"AUTO: ":"")+ds_layout_name(*lay)).c_str());
    }else if(lay==&autoLay || (fsBattle && layPick()==DSL_AUTO))pointLay();
    int powerFf=0,powerDs=0;bool powerSimple=false;
    if(pd_ds_power)if(const char* t=pd_ds_power(&powerFf,&powerDs,&powerSimple))showToast(t);
    // FF SPEED under the profile's FF LIMIT (MAX becomes the limit), DS RESOLUTION under its DS RESOLUTION LIMIT.
    const int ffSpeed=powerFf>0 && (pd_ds_ff_speed<=0 || pd_ds_ff_speed>powerFf)?powerFf:pd_ds_ff_speed;
    const int resolutionWanted=powerDs>0 && prefs.resolution>powerDs?powerDs:prefs.resolution;
    ra_pump();  // RetroAchievements: the server's answers, on this thread
    if(!raLines.empty() && !showCompanion && !paused && int(toastUntil-SDL_GetTicks())<=0){toast=raLines.front();raLines.pop_front();toastUntil=SDL_GetTicks()+3000;}
    uint64_t tick=SDL_GetPerformanceCounter();uint32_t pressed=0;SDL_Event e;
    auto key=[&](int k,bool down){if(k<0)return;uint32_t bit=1u<<k;if(down){if(!(keys&bit))pressed|=bit;keys|=bit;}else keys&=~bit;};
    for(auto t:hostTaps)if(frame==t.at || frame==t.at+t.n){
      SDL_Event m{};m.type=frame==t.at?SDL_MOUSEBUTTONDOWN:SDL_MOUSEBUTTONUP;m.button.button=SDL_BUTTON_LEFT;m.button.which=0;
      m.button.state=frame==t.at?SDL_PRESSED:SDL_RELEASED;m.button.x=t.x;m.button.y=t.y;
      if(pop.win && std::getenv("POCKET_DS_TAPS_TOUCH_WINDOW"))m.button.windowID=pop.id;  // tests: taps in TOUCH WINDOW
      if(std::getenv("POCKET_DS_TAPS_FINGER")){  // tests: the same taps as a finger on a touch display
        int ww=1,wh=1;SDL_GetWindowSize(SDL_RenderGetWindow(renderer),&ww,&wh);
        m=SDL_Event{};m.type=frame==t.at?SDL_FINGERDOWN:SDL_FINGERUP;m.tfinger.fingerId=7;
        m.tfinger.x=float(t.x)/std::max(1,ww);m.tfinger.y=float(t.y)/std::max(1,wh);
      }
      SDL_PushEvent(&m);
    }
    while(SDL_PollEvent(&e)){
      if(e.type==SDL_QUIT)done=true;
      if(e.type==SDL_JOYDEVICEADDED || e.type==SDL_CONTROLLERDEVICEADDED || e.type==SDL_CONTROLLERDEVICEREMOVED){
        if(pd_ds_device_event)pd_ds_device_event(&e);
        if(e.type==SDL_CONTROLLERDEVICEREMOVED)keys=0;  // nothing stays pressed on a pad that's gone
        continue;
      }
      if(e.type==SDL_CONTROLLERBUTTONDOWN && e.cbutton.button==SDL_CONTROLLER_BUTTON_LEFTSTICK && (keys&(1u<<14)))r3Chord=true;
      if(pop.win){
        uint32_t wid=0;
        switch(e.type){
        case SDL_MOUSEBUTTONDOWN:case SDL_MOUSEBUTTONUP:wid=e.button.windowID;break;
        case SDL_MOUSEMOTION:wid=e.motion.windowID;break;
        case SDL_MOUSEWHEEL:wid=e.wheel.windowID;break;
        case SDL_FINGERDOWN:case SDL_FINGERUP:case SDL_FINGERMOTION:wid=e.tfinger.windowID;break;
        case SDL_WINDOWEVENT:wid=e.window.windowID;break;
        default:break;
        }
        // With two windows open SDL sends no SDL_QUIT when the game's is closed: send it, as one window would.
        if(e.type==SDL_WINDOWEVENT && wid!=pop.id && e.window.event==SDL_WINDOWEVENT_CLOSE){SDL_Event q{};q.type=SDL_QUIT;SDL_PushEvent(&q);}
        if(wid && wid==pop.id){
          if(e.type==SDL_WINDOWEVENT){
            if(e.window.event==SDL_WINDOWEVENT_CLOSE){prefs.popout=false;pointerDown=false;showToast("TOUCH WINDOW OFF");}
            else if(e.window.event==SDL_WINDOWEVENT_MOVED || e.window.event==SDL_WINDOWEVENT_SIZE_CHANGED){
              int x,y,w,h;SDL_GetWindowPosition(pop.win,&x,&y);SDL_GetWindowSize(pop.win,&w,&h);
              if(w>=128 && h>=96){prefs.popX=x;prefs.popY=y;prefs.popW=w;prefs.popH=h;}
            }else if(e.window.event==SDL_WINDOWEVENT_FOCUS_LOST && !headless)focusCheck=frame;
            continue;
          }
          // A press there: the touch screen as drawn in it (window points to its drawing pixels, then to 256 x 192).
          auto popAt=[&](float nx,float ny,bool start){
            if(pd_ds_game_touch_off || showCompanion || showQuick || paused || !pop.at.shown()){pointerDown=false;return;}
            int pw=1,ph=1;SDL_GetRendererOutputSize(pop.ren,&pw,&ph);
            const float px=nx*pw,py=ny*ph;const DsBox& b=pop.at;
            if(start && (px<b.x || py<b.y || px>=b.x+b.w || py>=b.y+b.h)){pointerDown=false;return;}
            pointerX=std::clamp(int((px-b.x)*256/b.w),0,255);pointerY=std::clamp(int((py-b.y)*192/b.h),0,191);
            if(start)pointerDown=true;
          };
          int ww=1,wh=1;SDL_GetWindowSize(pop.win,&ww,&wh);ww=std::max(1,ww);wh=std::max(1,wh);
          if(e.type==SDL_MOUSEBUTTONDOWN && e.button.button==SDL_BUTTON_LEFT && e.button.which!=SDL_TOUCH_MOUSEID)popAt(float(e.button.x)/ww,float(e.button.y)/wh,true);
          if(e.type==SDL_MOUSEMOTION && pointerDown && pointerFinger<0 && (e.motion.state&SDL_BUTTON_LMASK) && e.motion.which!=SDL_TOUCH_MOUSEID)popAt(float(e.motion.x)/ww,float(e.motion.y)/wh,false);
          if(e.type==SDL_MOUSEBUTTONUP && e.button.button==SDL_BUTTON_LEFT && e.button.which!=SDL_TOUCH_MOUSEID && pointerFinger<0)pointerDown=false;
          if(e.type==SDL_FINGERDOWN && !pointerDown){popAt(e.tfinger.x,e.tfinger.y,true);if(pointerDown)pointerFinger=e.tfinger.fingerId;}
          if(e.type==SDL_FINGERMOTION && pointerDown && e.tfinger.fingerId==pointerFinger)popAt(e.tfinger.x,e.tfinger.y,false);
          if(e.type==SDL_FINGERUP && e.tfinger.fingerId==pointerFinger){pointerDown=false;pointerFinger=-1;}
          if(!pointerDown)pointerFinger=-1;
          continue;
        }
      }
      if(pd_ds_host_event && pd_ds_host_event(&e))continue;
      int k=-1;bool down=false;
      if(e.type==SDL_KEYDOWN || e.type==SDL_KEYUP){if(e.key.repeat)continue;k=keyboard(e.key.keysym.sym);down=e.type==SDL_KEYDOWN;}
      if(e.type==SDL_CONTROLLERBUTTONDOWN || e.type==SDL_CONTROLLERBUTTONUP){k=pad(e.cbutton.button);down=e.type==SDL_CONTROLLERBUTTONDOWN;}
      if(e.type==SDL_CONTROLLERAXISMOTION && (e.caxis.axis==SDL_CONTROLLER_AXIS_TRIGGERLEFT || e.caxis.axis==SDL_CONTROLLER_AXIS_TRIGGERRIGHT)){k=13;down=e.caxis.value>16000;}
      if(e.type==SDL_CONTROLLERAXISMOTION){
        if(e.caxis.axis==SDL_CONTROLLER_AXIS_LEFTX){key(5,e.caxis.value<-16000);key(4,e.caxis.value>16000);}
        if(e.caxis.axis==SDL_CONTROLLER_AXIS_LEFTY){key(6,e.caxis.value<-16000);key(7,e.caxis.value>16000);}
        if(e.caxis.axis==SDL_CONTROLLER_AXIS_RIGHTX)rightX=e.caxis.value/32767.0f;  // the stylus
        if(e.caxis.axis==SDL_CONTROLLER_AXIS_RIGHTY)rightY=e.caxis.value/32767.0f;
      }
      if((e.type==SDL_JOYBUTTONDOWN || e.type==SDL_JOYBUTTONUP) && rawTrimui && !SDL_IsGameController(0)){k=e.jbutton.button<12?raw[e.jbutton.button]:-1;down=e.type==SDL_JOYBUTTONDOWN;}
      if(rawTrimui && !SDL_IsGameController(0)){
        if(e.type==SDL_JOYHATMOTION){key(4,e.jhat.value&SDL_HAT_RIGHT);key(5,e.jhat.value&SDL_HAT_LEFT);key(6,e.jhat.value&SDL_HAT_UP);key(7,e.jhat.value&SDL_HAT_DOWN);}
        if(e.type==SDL_JOYAXISMOTION && (e.jaxis.axis==2 || e.jaxis.axis==5)){k=e.jaxis.axis==2?12:13;down=e.jaxis.value>16000;}
      }
      key(k,down);
      if(healAsk && (e.type==SDL_MOUSEBUTTONDOWN || e.type==SDL_FINGERDOWN)){  // the question's own two answers
        float px=0,py=0;int kind=0,ww=1,wh=1;SDL_GetWindowSize(SDL_RenderGetWindow(renderer),&ww,&wh);
        if(e.type==SDL_FINGERDOWN)toOutput(int(e.tfinger.x*ww),int(e.tfinger.y*wh),px,py);
        else if(e.button.which!=SDL_TOUCH_MOUSEID)toOutput(e.button.x,e.button.y,px,py);
        const int hit=game_sheet_hit(&healSheet,px,py,&kind);
        if(hit>=0 && kind==1)healTap=hit;
        continue;
      }
      if(e.type==SDL_MOUSEBUTTONDOWN && e.button.button==SDL_BUTTON_LEFT && e.button.which!=SDL_TOUCH_MOUSEID){float px,py;toOutput(e.button.x,e.button.y,px,py);if(!pointerAt(px,py,true))wingTap(px,py);}
      if(e.type==SDL_MOUSEMOTION && pointerDown && pointerFinger<0 && (e.motion.state&SDL_BUTTON_LMASK) && e.motion.which!=SDL_TOUCH_MOUSEID){float px,py;toOutput(e.motion.x,e.motion.y,px,py);pointerAt(px,py,false);}
      if(e.type==SDL_MOUSEBUTTONUP && e.button.button==SDL_BUTTON_LEFT && e.button.which!=SDL_TOUCH_MOUSEID && pointerFinger<0)pointerDown=false;
      auto fingerAt=[&](float nx,float ny,float& px,float& py){
        if(pd_ds_point){pd_ds_point(nx,ny,&px,&py);return;}
        int ow=1,oh=1;SDL_GetRendererOutputSize(renderer,&ow,&oh);px=nx*ow;py=ny*oh;
      };
      if(e.type==SDL_FINGERDOWN && !pointerDown){float px,py;fingerAt(e.tfinger.x,e.tfinger.y,px,py);bool took=pointerAt(px,py,true);if(pointerDown)pointerFinger=e.tfinger.fingerId;else if(!took)wingTap(px,py);}
      if(e.type==SDL_FINGERMOTION && pointerDown && e.tfinger.fingerId==pointerFinger){float px,py;fingerAt(e.tfinger.x,e.tfinger.y,px,py);pointerAt(px,py,false);}
      if(e.type==SDL_FINGERUP && e.tfinger.fingerId==pointerFinger){pointerDown=false;pointerFinger=-1;}
      if(!pointerDown)pointerFinger=-1;
      // A headless (dummy or offscreen driver) window has no focus to lose: it pausing there kept test runs from playing.
      if(e.type==SDL_WINDOWEVENT && e.window.event==SDL_WINDOWEVENT_FOCUS_LOST && !headless){
        if(pop.win)focusCheck=frame;  // the focus may only have gone to TOUCH WINDOW: looked at next frame
        else{keys=0;pointerDown=false;nds->setButtons(0);nds->setTouch(0,0,false);paused=true;}
      }
    }
    if(focusCheck>=0 && frame>focusCheck){
      focusCheck=-1;SDL_Window* focus=SDL_GetKeyboardFocus();
      if(focus!=SDL_RenderGetWindow(renderer) && (!pop.win || focus!=pop.win)){keys=0;pointerDown=false;nds->setButtons(0);nds->setTouch(0,0,false);paused=true;}
    }
    // Test the same host input path as real controls, rather than only guest buttons.
    for(auto p:hostScript)for(int k=0;k<16;k++)if(p.mask&(1u<<k)){
      if(frame==p.at)key(k,true);else if(frame==p.at+p.n)key(k,false);
    }
    {  // The controller stylus: the right stick (a headless run counts its frames as 16 ms).
      const uint32_t nowMs=SDL_GetTicks(),dt=headless?16:nowMs-stylusTick;stylusTick=nowMs;
      float sx=rightX,sy=rightY;for(const Stick& st:stickScript)if(frame>=st.at && frame<st.at+st.n){sx=st.x;sy=st.y;}
      const bool free=!showCompanion && !showQuick && !paused && !pd_ds_game_touch_off;
      if(free && pocket_stylus_move(&stylus,sx,sy,dt,256,192,nowMs)){touchX=int(stylus.x+0.5f);touchY=int(stylus.y+0.5f);}
      if(!free && stylus.down){pocket_stylus_press(&stylus,false,nowMs);stylusR3=false;}
    }
    unsigned now=SDL_GetTicks();for(int k=4;k<8;k++){if(pressed&(1u<<k))repeat[k]=now+400;else if((keys&(1u<<k)) && int(now-repeat[k])>=0){pressed|=1u<<k;repeat[k]=now+90;}}
    // AUTOSAVE's question takes every button until it's answered (the game goes on under it with nothing pressed).
    if(autosaveAsk){
      if(pressed&(0xFu<<4))autosaveSel^=1;
      const int pick=(pressed&1)?autosaveSel:(pressed&2)?1:-1;
      if(pick==0){
        autosaveAsk=false;std::string problem;auto data=read_file(autosaveState);
        // The state keeps the battery the console holds (the file's save), as every state load here does.
        if(data.size()>=8 && nds->loadState(data,true,problem)){
          rewindRing.clear();stateLoaded=true;autosaveWatch=autosave_watch{};
          ra_progress_load(autosaveState.c_str());
          showToast(pd_tr("AUTOSAVE RESTORED. SAVE IN THE GAME TO KEEP IT"));
          std::fprintf(stderr,"autosave: restored at core frame %llu\n",(unsigned long long)nds->frameCount());
        }else if(data.size()<8){
          showToast(pd_tr("COULDN'T RESTORE THE AUTOSAVE. PLAYING FROM YOUR SAVE"));std::fprintf(stderr,"autosave: restore failed: no state\n");
        }else{failed=true;done=true;std::fprintf(stderr,"autosave: restore failed: %s\n",problem.c_str());}
      }else if(pick==1){
        autosaveAsk=false;autosaveMine.declined=true;  // not asked again for this one (the next one kept asks afresh)
        if(!autosave_info_write(autosaveInfo.c_str(),&autosaveMine))std::fprintf(stderr,"autosave: couldn't note the answer\n");
        std::fprintf(stderr,"autosave: playing from the save\n");
      }
      blocked|=keys&4095u;pressed=0;pointerDown=false;
    }
    if(companionAt>=0 && frame==companionAt)showCompanion=true;
    unsigned long long scripted=0;for(auto& sa:actionScript)if(sa.first==frame)scripted|=1ull<<sa.second;
    unsigned long long hostActs=pd_ds_host_actions?pd_ds_host_actions():0ull;
    // HEAL's question takes every button until it's answered, as AUTOSAVE's does; a menu or a battle takes it away.
    if(healAsk && (autosaveAsk || showCompanion || showQuick || paused || healWhy()))healAsk=false;
    if(healAsk){
      if(pressed&(0xFu<<4))healSel^=1;
      const int pick=(pressed&1)?healSel:(pressed&2)?0:healTap;
      if(pick>=0){
        healAsk=false;
        if(pick==1){
          const DsPartyHeal r=ds_heal_party(nds->mainRam(),nds->mainRamSize(),shellGame,healPp,[](uint32_t addr,uint8_t value){
            const uint32_t word=addr&~3u,shift=(addr&3)*8;
            active->write32(word,(active->read32(word)&~(0xFFu<<shift))|uint32_t(value)<<shift);
          });
          showToast(pd_tr(r==DsPartyHeal::Done?"YOUR TEAM IS HEALED":"IT COULDN'T BE DONE. NOTHING WAS CHANGED"));
          std::fprintf(stderr,"heal: %d\n",int(r));
        }
      }
      blocked|=keys&4095u;pressed=0;pointerDown=false;hostActs=scripted=0;
    }
    healTap=-1;
    if(autosaveAsk)hostActs=scripted=0;  // the host's hotkeys wait for the answer too
    if(pd_ds_host_note){showToast(pd_ds_host_note);pd_ds_host_note=nullptr;}
    if(unsigned long long act=hostActs|scripted){
      if(act&((1ull<<1)|(1ull<<31))){showQuick=!showQuick;showCompanion=false;paused=false;}  // GAME MENU / QUICK MENU (L3): the quick menu, as GUIDE
      if((act&(1ull<<32)) && fullScreen){cardsOff=!cardsOff;showToast(cardsOff?"CARDS HIDDEN":"CARDS SHOWN");}  // HIDE CARDS
      if(act&(1u<<2)){showCompanion=!showCompanion;showQuick=false;}  // COMPANION
      if(act&(1u<<3)){fastForward=!fastForward;showToast(fastForward?"FAST FORWARD ON":"FAST FORWARD OFF");}  // FF TOGGLE
      if(act&(1ull<<DS_ACT_MUTE))toggleMute();  // MUTE
      if((act&(1ull<<DS_ACT_HEAL)) && !showCompanion && !paused){  // HEAL PARTY
        const char* why=healOk?healWhy():"HEAL ISN'T IN THIS GAME";
        if(why)showToast(pd_tr(why));else {healAsk=true;healSel=1;showQuick=false;}
      }
      // ZOOM IN / OUT (SELECT + UP / DOWN, as in a GBA game): the game's size against the wings (WING ROOM, for
      // this run). The layout steps are SELECT + L2 / R2's (DS LAYOUT / DS LAYOUT BACK).
      if(act&((1u<<11)|(1u<<12)))zoomStep=(act&(1u<<11))?1:-1;
      if(act&((1u<<8)|(1u<<9))){
        (*lay)=((*lay)+((act&(1u<<8))?1:DSL_COUNT-1))%DSL_COUNT;
        showToast(ds_layout_name((*lay)));
      }
      if(act&(1u<<10))pressed|=1u<<13;                                // SWAP SCREENS: R2's own
      if(act&((1u<<4)|(1u<<5))){paused=true;pressed=(act&(1u<<4))?1u:1u<<10;}  // SAVE / LOAD STATE, as the quick menu's
    }
    if(wingAction>=0){
      if(wingAction==WING_COMPANION){showCompanion=true;showQuick=false;}
      else if(wingAction==WING_SAVE){paused=true;pressed=1;}                    // as the quick menu's SAVE STATE
      else {showQuick=true;quickSelected=QUICK_LEAVE;}                             // CLOSE GAME: LEAVE GAME, A to go
      wingAction=-1;blocked|=keys&4095u;nds->setButtons(0);nds->setTouch(0,0,false);
    }
    blocked &= keys;
    // B puts a popped out touch screen back, and stays out of the game until it's let go.
    if(popTarget && (pressed&(1u<<1)) && !showCompanion && !paused){popTarget=false;pointerDown=false;blocked|=keys&4095u;pressed&=~(1u<<1);}
    // SELECT + R2 / L2 step DS LAYOUT forward / back (the app's R2 hotkey); SELECT is then kept from the game.
    if((keys&(1u<<2)) && (pressed&((1u<<12)|(1u<<13))) && !showCompanion && !paused){
      (*lay)=((*lay)+((pressed&(1u<<13))?1:DSL_COUNT-1))%DSL_COUNT;
      showToast(ds_layout_name((*lay)));
      blocked|=keys&4095u;pressed&=~((1u<<12)|(1u<<13));nds->setButtons(0);nds->setTouch(0,0,false);
    }
    // R3 on a showing stylus presses the touch screen (held, a drag); else it's DS LAYOUT's, as before.
    if((pressed&(1u<<14)) && !showCompanion && !showQuick && !paused && !pd_ds_game_touch_off &&
       pocket_stylus_press(&stylus,true,SDL_GetTicks())){stylusR3=true;pressed&=~(1u<<14);std::fprintf(stderr,"DS STYLUS %d,%d\n",touchX,touchY);}
    if(stylusR3 && !(keys&(1u<<14))){pocket_stylus_press(&stylus,false,SDL_GetTicks());stylusR3=false;}
    const bool stylusShown=pocket_stylus_shown(&stylus,SDL_GetTicks()) && !pd_ds_game_touch_off;
    if(pressed&(1u<<14)){r3Since=SDL_GetTicks();r3Held=false;r3Chord=false;}
    if(r3Since && !showCompanion && !showQuick && !paused){
      bool r3=(keys&(1u<<14))!=0;
      if(r3 && !r3Held && !r3Chord && SDL_GetTicks()-r3Since>=450 && fsBattle){
        r3Held=true;peekHold=true;  // FULL SCREEN CARDS: held, the touch screen shows while it's held
      }else if(r3 && !r3Held && !r3Chord && SDL_GetTicks()-r3Since>=450){
        // Held: the picker with every layout drawn (in the companion, where its SET row opens it too).
        r3Held=true;showCompanion=true;layoutPick=true;layoutSel=(*lay);layoutScroll=0;
        blocked|=keys&4095u;nds->setButtons(0);nds->setTouch(0,0,false);
      }else if(!r3){
        if(!r3Held && !r3Chord && (keys&(1u<<2))){  // SELECT + R3: SWAP SCREENS (R2's own when R2 is USUAL USE)
          pressed|=1u<<13;blocked|=keys&4095u;nds->setButtons(0);
        }else if(fsBattle){
          // FULL SCREEN CARDS: a tap pins the peek (or puts it away); a hold's peek ends as R3 is let go.
          if(!r3Held && !r3Chord){
            peekPin=!peekPin;
            if(peekPin){showToast("TOUCH SCREEN: D-PAD MOVES, A TAPS, B CLOSES");stylus.everShown=true;}
          }
          peekHold=false;pointerDown=false;
        }else if(!r3Held && !r3Chord){
          int ow=1024,oh=768;SDL_GetRendererOutputSize(renderer,&ow,&oh);
          (*lay)=ds_layout_cycle((*lay),ow,oh,prefs.wingLeft,field!=nullptr);
          showToast(ds_layout_name((*lay)));
        }
        r3Since=0;
      }
    }else if(!(keys&(1u<<14)))r3Since=0;
    // FULL SCREEN's peek: B puts it away and stays out of the game until it's let go.
    if((peekPin || peekHold) && (pressed&(1u<<1)) && !showCompanion && !showQuick && !paused){
      peekPin=peekHold=false;pointerDown=false;blocked|=keys&4095u;pressed&=~(1u<<1);nds->setTouch(0,0,false);
    }
    const bool peekShown=fsBattle && (peekPin || peekHold) && !showCompanion && !showQuick && !paused && !pd_ds_game_touch_off;
    if(pressed&(1u<<12)){
      if(showCompanion)showCompanion=false;else showQuick=!showQuick;
      paused=false;blocked|=keys&4095u;nds->setButtons(0);nds->setTouch(0,0,false);
    }
    if(auto value=std::getenv("POCKET_DS_QUICK_AT"))if(frame==std::atoi(value))showQuick=true;
    int fieldBits=field?pk_nds_field_state(field,read32,write32,0):battleField?pk_nds_field_state(battleField,read32,nullptr,0):0;
    bool inBattle=(fieldBits&PK_NDS_FIELD_BATTLE)!=0;
    if(fullScreen && inBattle!=fsBattle){  // FULL SCREEN CARDS: ONE SCREEN for the battle, DS LAYOUT's own after it
      fsBattle=inBattle;pointLay();
      if(!fsBattle){peekPin=peekHold=false;pointerDown=false;}
    }
    useHost.fieldBits=fieldBits;inBattleNow=inBattle;
    bandView=inBattle?ds_read_battle(battleField,read32,fieldBits,true):DsBattleView{};
    if(expand){
      // The margins: the overworld with nothing over it (a text box keeps it), or a battle's (its background; Gen 5's
      // all 3D, as the overworld).
      bool overworld=((fieldBits&PK_NDS_FIELD_SCREEN) && !(fieldBits&(PK_NDS_FIELD_MENU|PK_NDS_FIELD_BATTLE))) ||
        (inBattle && pk_nds_battle_3d(field));
      bool battleMargins=inBattle && pk_nds_battle_margins(field);
      wideMargins=overworld || battleMargins;
      nds->wideState(overworld,battleMargins);
    }
    bool choosing=inBattle && pk_nds_battle_command(battleField,read32)==pk_nds_battle_selecting(battleField);
    int phase=inBattle?(choosing?2:1):0;
    if(phase!=lastPhase){overrideScreen=-1;lastPhase=phase;std::fprintf(stderr,"DS battle phase %d at core frame %llu\n",phase,(unsigned long long)nds->frameCount());}
    auto view=ds_battle_view(prefs.battle,inBattle,choosing,bottom,overrideScreen);
    if(pressed&(1u<<13)){
      if(prefs.battle && inBattle){
        overrideScreen=overrideScreen<0?(view.bottom?0:1):-1;
      }else bottom=!bottom;
    }
    view=ds_battle_view(prefs.battle,inBattle,choosing,bottom,overrideScreen);
    if(!choosing)bandCommand=0;
    bool wants=field && !inBattle && (fieldBits&PK_NDS_FIELD_TOUCH);
    // Gen 5's X menu: its panel once its buttons are drawn; while it slides in or out the game stays as it is.
    const bool xmenuOpen=unovaMenu && !inBattle && pk_nds_xmenu_open(field,read32);
    const DsBand xmenuNow=xmenuOpen?ds_band_xmenu_gen5(sequelBand,nds->framebuffer(1),DsBox{0,0,256,192},256):DsBand{};
    const bool xmenuDrawn=xmenuNow.shown();
    edgeLearn=xmenuDrawn?edgeLearn+1:0;if(edgeLearn>=8)edgeMenu.learn(xmenuNow);
    xmenuBare=xmenuOpen && !xmenuDrawn?xmenuBare+1:0;
    if(xmenuOpen && (*lay)==DSL_ONE && (xmenuBare<45 || edgeMenu.running()))wants=false;
    // Before the overworld (the title, the main menu, the intro) the field says nothing: the touch screen is wanted when
    // it's all there is to see (HeartGold's main menu), and, where ONE SCREEN can't lift its buttons into the picture, when it has some.
    const bool before=field && !inBattle && fieldBits==PK_NDS_FIELD_KNOWN;
    const int startSeen=before && startGame?ds_pieces_detect(*startGame,nds->framebuffer(1)):-1;
    if(before){
      const bool one=(*lay)==DSL_ONE && !pop.win;
      const bool named=ds_page_detect(*namePages,nds->framebuffer(0),nds->framebuffer(1))>=0;
      // (The game's mark comes up before its buttons have faded in: a known intro's have most of a second.)
      startMark=startSeen<0 && !named && !unovaBand && ds_start_mark(nds->framebuffer(0))?startMark+1:0;
      wants=(overlayGame && ds_start_touch_only(nds->framebuffer(0),nds->framebuffer(1))) || (!one && (startSeen>=0 || named)) || startMark>=45;
    }
    // A game whose X menu ONE SCREEN lifts off the touch screen (HGSS) gets a moment longer: its buttons take a few frames
    // to draw, and to go again, and the second screen must not flash up meanwhile.
    const bool lifts=(*lay)==DSL_ONE && overlayGame && !inBattle;
    if(lifts && stripScreen>=0 && stripGame==overlayGame){touchOn=0;touchWanted=false;}
    if(wants){touchOff=0;if(++touchOn>=(lifts || before?12:2))touchWanted=true;}else{touchOn=0;if(++touchOff>=6)touchWanted=false;}
    int layout=(*lay)==DSL_ONE && !field && !fsBattle?DSL_PIP:(*lay);
    // ONE SCREEN's battle strip: the battle stays on the top screen with its buttons along the foot, in every game whose
    // buttons TOUCH PIECES knows (by their outlines, so the games without touch rules too). SWAP SCREENS still shows
    // the touch screen.
    {
      int seen=-1;const DsPieceGame* seenGame=nullptr;
      pageSeen=false;
      // Where battles are read, battle buttons only count in one (a title or walking frame can look like them).
      if((*lay)==DSL_ONE && pieceGame && !pop.win && (!battleField || inBattle)){
        const int sc=ds_pieces_detect(*pieceGame,nds->framebuffer(1));
        if(ds_pieces_strip_screen(*pieceGame,sc)){seen=sc;seenGame=pieceGame;}
        else if(sc>=0)pageSeen=true;   // the battle's bag or party: a page of its own
      }
      if(seen<0 && (*lay)==DSL_ONE && overlayGame && !pop.win && !inBattle){
        const int sc=ds_pieces_detect(*overlayGame,nds->framebuffer(1));
        if(sc>=0){seen=sc;seenGame=overlayGame;}
      }
      if(seen<0 && (*lay)==DSL_ONE && startSeen>=0 && !pop.win){seen=startSeen;seenGame=startGame;}
      if(seen<0 && (*lay)==DSL_ONE && unovaBattle && !pop.win && !edgeMenu.running()){
        if(bandView.gen5 && bandView.panel!=DsBattlePanel::Native){seen=bandView.panel==DsBattlePanel::Moves;seenGame=unovaBattle;}
        else if(xmenuDrawn){seen=0;seenGame=unovaMenu;}
      }
      if(seen>=0){
        stripOff=0;stripOn=seen==stripSeen && seenGame==stripGame?stripOn+1:1;stripSeen=seen;
        if(stripOn==1)stripGame=seenGame;
        if(stripOn>=2)stripScreen=seen;
      }else{stripOn=0;stripSeen=-1;if(++stripOff>=3)stripScreen=-1;}
      // A battle's strip ends with the battle, not three frames later.
      if(battleField && !inBattle && (stripGame==pieceGame || stripGame==unovaBattle))stripScreen=-1;
      pageOn=pageSeen?pageOn+1:0;
      if(stripScreen>=0 && !bottom && overrideScreen<0){layout=DSL_ONE;view.bottom=false;}
    }
    const bool stripShown=stripScreen>=0 && layout==DSL_ONE && !view.bottom;
    // ONE SCREEN's menu pages: a field menu as one picture of what matters on each screen (two frames to come in,
    // three to go). SWAP SCREENS still shows either screen alone.
    {
      int seen=-1;bool full=false;
      if((*lay)==DSL_ONE && field && !inBattle && !pop.win && !stripShown && !bottom && overrideScreen<0)
        for(const DsPages* set:{menuPages,namePages}){   // the field's menus, then the name keyboard
          if(!set)continue;
          seen=ds_page_detect(*set,nds->framebuffer(0),nds->framebuffer(1),(fieldBits&PK_NDS_FIELD_MENU)!=0 && set==menuPages,&full);
          if(seen<0)continue;
          if(set!=pageSet){pageSet=set;menuPage=-1;pageSeenAt=-1;pageSolid=false;}
          break;
        }
      if(seen>=0){
        pageMiss=0;pageHit=seen==pageSeenAt?pageHit+1:1;pageSeenAt=seen;
        // From one page straight to the next (the party's pick): no frames of the plain layout between.
        if(pageHit>=2 || (menuPage>=0 && menuPage!=seen)){if(menuPage!=seen)pageSolid=false;menuPage=seen;}
        if(menuPage==seen && full)pageSolid=true;
      }
      else{
        pageHit=0;pageSeenAt=-1;
        // A side-by-side page holds while the menu stays open (Platinum's dex fades from list to entry for about a
        // second, its dots gone); a page with one screen hidden goes, so the next screen is never hidden.
        const bool hold=menuPage>=0 && pageSolid && pageSet->pages[menuPage].kind==DS_PAGE_SPREAD && (fieldBits&PK_NDS_FIELD_MENU) && !inBattle;
        if(++pageMiss>=5 && !hold){menuPage=-1;pageSolid=false;}   // five frames: a page's next page can take over first
      }
    }
    const int pageKind=menuPage>=0 && (*lay)==DSL_ONE && layout==DSL_ONE && !stripShown && !view.bottom && !pop.win &&
                       !bottom && overrideScreen<0 && !inBattle?pageSet->pages[menuPage].kind:0;
    if(pageKind==DS_PAGE_TOUCH)view.bottom=true;   // the touch screen alone, as SWAP SCREENS shows it
    // ONE SCREEN in a battle with no strip to show (the battle's bag or party, or a choice whose buttons the strip
    // doesn't know): both screens side by side, so the touch screen is never hidden while the game waits on it.
    // A choice waits about a second for its strip first: the touch screen draws its buttons a little after the battle
    // starts asking, and the switch from commands to moves takes a few frames.
    choiceOn=inBattle && choosing && !stripShown?choiceOn+1:0;
    const bool battleSpread=(*lay)==DSL_ONE && !pop.win && !stripShown && !view.bottom && !bottom && overrideScreen<0 &&
                            (choiceOn>=60 || pageOn>=2);
    if(battleSpread)layout=DSL_ONE;
    // TOUCH WINDOW: the touch screen is in its own window, so this one shows the top screen (in WINGS' wings or alone).
    if(pop.win){layout=(*lay)==DSL_WINGS?DSL_WINGS:DSL_ONE;view.bottom=false;}
    // MENU AT THE EDGE: up while the player is free to walk, and through its own trip into Gen 5's menu.
    {
      constexpr int BUSY=PK_NDS_FIELD_LOCKED|PK_NDS_FIELD_BATTLE|PK_NDS_FIELD_TEXT|PK_NDS_FIELD_MENU|PK_NDS_FIELD_TOUCH;
      const bool room=prefs.edgeMenu && edgeGame && (*lay)==DSL_ONE && !pop.win && !view.bottom && !bottom && overrideScreen<0 && !touchWanted &&
                      !stripShown && !pageKind && (fieldBits&PK_NDS_FIELD_SCREEN);
      if(room && (edgeMenu.running() || !(fieldBits&BUSY))){edgeOff=0;if(++edgeOn>=10)edgeUp=true;}
      else{edgeOn=0;if(++edgeOff>=3 || !room)edgeUp=false;}
      if(!room && !(fieldBits&PK_NDS_FIELD_SCREEN) && edgeMenu.running())edgeMenu.slot=-1;
    }
    if(choosing && std::getenv("POCKET_DS_STOP_ON_BATTLE_INPUT"))limit=frame+1;
    if(pressed&(1u<<15)){paused=!paused;showQuick=false;blocked|=keys&4095u;}
    DsCompanion snap=shellGame!=DsGame::Unsupported?ds_read_companion(nds->mainRam(),nds->mainRamSize(),shellGame):DsCompanion{};
    // Gen 5 decrypts a record in place now and then, so a read can fail for a frame: keep the last good one.
    if(ds_unova(shellGame)){if(snap.valid)lastGood=snap;else if(lastGood.valid)snap=lastGood;}
    // SHINY ODDS: the wild foe's party searched for every few frames, a new one made shiny at the odds picked.
    {
      static PkNdsShiny shinyRoll;static bool shinyInit=false;
      if(!shinyInit){pk_nds_shiny_init(&shinyRoll,(uint64_t)SDL_GetPerformanceCounter()^(uint64_t)std::time(nullptr)<<32);shinyInit=true;}
      const int gen=ds_shiny_gen(shellGame,snap);
      // POCKET_DS_SHINY_ODDS=N: 1 in N for a headless check (1 = every wild foe), whatever the setting says.
      static const int forcedOdds=std::getenv("POCKET_DS_SHINY_ODDS")?std::atoi(std::getenv("POCKET_DS_SHINY_ODDS")):0;
      const int odds=forcedOdds>0?forcedOdds:dsShinyOdds[std::clamp(pd_ds_shiny_odds,0,PD_SHINY_CHOICES-1)];
      const bool raised=gen && odds<PK_NDS_SHINY_NORMAL;
      if(raised!=shinyRaised){shinyRaised=raised;raPause();}
      if(raised){
        const PkNdsShinyGame g{gen,snap.trainerId,snap.partyAddr,0,2047};
        // The core's main RAM is the emulator's own, writable (mainRam() is const for the readers).
        if(pk_nds_shiny_tick(&shinyRoll,const_cast<uint8_t*>(nds->mainRam()),uint32_t(nds->mainRamSize()-1),&g,odds,inBattle))
          std::fprintf(stderr,"shiny odds: foe made shiny (1 in %d)\n",odds);
      }
    }
    // FULL SCREEN CARDS: the battle read a few times a second (the BATTLE tab's reader), in every look.
    const bool cardsWanted=fullScreen && inBattle && !cardsOff && battleField && snap.valid && !peekShown;
    static const DsGame* names=nullptr;names=&shellGame;
    static pd_battle_source source={
      nullptr,
      [](void*,int id){return ds_species(id,*names);},
      [](void*,int id){return ds_move(id,*names);},
      [](void*,int id){return ds_move_type(id,*names);},
      [](void*,int id){return ds_move_power(id,*names);},
      [](void*,int id,int* a,int* b){
        *a=ds_species_type(id,0,*names);if(*a<0)*a=PD_TYPE_NONE;
        *b=ds_species_type(id,1,*names);if(*b<0)*b=PD_TYPE_NONE;
      },
      nullptr,
      [](void*,int id){return ds_move_kind(id,*names);},
      0,
    };
    // The damage ranges follow the cart's generation (the source is made once; the game can change).
    source.gen=ds_unova(shellGame)?5:4;
    // BATTLE WINGS: DS LAYOUT's WINGS (one screen, the companion's panels beside it) shows the battle's details there.
    const bool btWings=pd_ds_battle==PD_BT_WINGS && inBattle && battleField && snap.valid && layout==DSL_WINGS && !fullScreen;
    if(!btWings){wingBattle=pd_snapshot{};wingReadAt=-100;}
    else if(frame-wingReadAt>=6){
      wingReadAt=frame;wingBattle=pd_snapshot{};
      ds_read_battle_companion(battleField,read32,nds->mainRam(),nds->mainRamSize(),snap,wingBattle);
    }
    if(!cardsWanted){cardInfo=battle_card_info{};cardReadAt=-100;}
    else if(frame-cardReadAt>=6){
      cardReadAt=frame;
      ds_read_battle_companion(battleField,read32,nds->mainRam(),nds->mainRamSize(),snap,cardBattle);
      battle_cards_fill_source(&cardBattle,&source,&cardInfo);
    }
    // SECOND SCREEN: the phone's state twice a second, its battle card read as FULL SCREEN's cards are.
    if(second_screen_running() && frame%30==0){
      secondBattle=pd_snapshot{};secondCard=battle_card_info{};
      if(inBattle && battleField && snap.valid){
        ds_read_battle_companion(battleField,read32,nds->mainRam(),nds->mainRamSize(),snap,secondBattle);
        battle_cards_fill_source(&secondBattle,&source,&secondCard);
      }
      DsSecondScreenIn in;
      in.title=pmd?nullptr:shell->title();in.save=shellGame!=DsGame::Unsupported?&snap:nullptr;
      in.soulSilver=soulSilverCart;in.inBattle=inBattle && snap.valid;in.battle=&secondBattle;in.card=&secondCard;
      in.note=shellGame==DsGame::Unsupported?"THE COMPANION DOESN'T READ THIS GAME":"WAITING FOR THE GAME TO START";
      if(!in.title){static std::string stem;stem=romPath.stem().u8string();in.title=stem.c_str();}
      second.publish(in);
    }
    // AUTOSAVE: a state after each big moment, once back on the field (../autosave.h); the save's summary after it saves.
    if(autosaveGame && !autosaveAsk && frame%15==0 && autosave_on(pd_ds_autosave,ra_hardcore(),false)){
      const DsCompanion& liveSnap=snap;
      const uint32_t nowMs=headless?uint32_t(frame)*16u:SDL_GetTicks();  // a headless run counts 16 ms a frame
      // The party is decrypted in place now and then, so a read fails for a moment: the last good one stands in (two
      // seconds at most), so the field's settling and the play time don't start over each time.
      if(snap.valid){autosaveGood=snap;autosaveGoodAt=frame;}
      const DsCompanion& snap=frame-autosaveGoodAt<=120?autosaveGood:liveSnap;
      const bool onField=snap.valid && !inBattle && (fieldBits&PK_NDS_FIELD_SCREEN) && !(fieldBits&PK_NDS_FIELD_MENU) &&
                         !showCompanion && !showQuick && !paused;
      if(onField && !savedInfoSeen && !stateLoaded){
        // Booted from the save and walking now: what the save holds, unless that's already noted.
        savedInfoSeen=true;autosave_info had;
        if(!autosave_info_read(autosaveSaved.c_str(),&had) || std::llabs(had.saveTime-ds_file_time(save))>2)savedInfoDue=frame+60;
      }
      if(onField && savedInfoDue>=0 && frame>=savedInfoDue){
        savedInfoDue=-1;autosave_info a=ds_autosave_info(snap,shellGame);a.saveTime=ds_file_time(save);
        if(a.saveTime && !autosave_info_write(autosaveSaved.c_str(),&a))std::fprintf(stderr,"autosave: couldn't note the save\n");
      }
      bool trainer=false,alive=false;
      if(inBattle && battleField && snap.valid){
        pd_snapshot b{};ds_read_battle_companion(battleField,read32,nds->mainRam(),nds->mainRamSize(),snap,b);trainer=b.isTrainer;}
      for(const DsMon& m:snap.party)if(!m.egg && m.hp>0)alive=true;
      std::string place=snap.valid?ds_place(snap.map,shellGame):"";if(place=="?")place.clear();
      for(auto& ch:place)ch=char(std::toupper((unsigned char)ch));
      const char* newest=snap.party.empty() || snap.party.back().egg?"":ds_species(snap.party.back().species,shellGame);
      autosave_seen seen{};
      seen.now=nowMs;seen.valid=snap.valid && !snap.party.empty();seen.field=onField;seen.battle=inBattle;seen.trainer=trainer;
      seen.partyAlive=alive;seen.badges=snap.valid?__builtin_popcount(unsigned(snap.badges)):-1;
      seen.caught=snap.dexValid?snap.caughtCount:-1;seen.mapsec=snap.valid?snap.map:-1;seen.place=place.c_str();
      seen.newest=newest;seen.champion=snap.gameCleared;seen.saves=autosaveFlushes;
      char arg[48]="";
      autosave_kind kind=autosave_check(&autosaveWatch,&seen,arg,sizeof arg);
      // Headless checks (POCKET_AUTOSAVE_NOW=<frame>[,KIND]): one kept at that frame, as after a badge.
      if(autosaveNow && frame>=std::atoi(autosaveNow) && frame<std::atoi(autosaveNow)+15 && onField){
        const char* k=std::strchr(autosaveNow,',');kind=k?autosave_kind_of(k+1):AUTOSAVE_BADGE;
        if(kind==AUTOSAVE_AREA)std::snprintf(arg,sizeof arg,"%s",place.c_str());
      }
      if(kind!=AUTOSAVE_NONE){
        std::vector<uint8_t> w;std::string problem;
        const bool kept=nds->saveState(w,problem) && atomic_file(autosaveState,w.data(),w.size());
        if(kept){
          // Its picture: the top screen, as the GBA states' (PD_STATE_THUMB_W x H, 0x00RRGGBB).
          std::vector<uint32_t> px(PD_STATE_THUMB_W*PD_STATE_THUMB_H);const uint32_t* fb=nds->framebuffer(0);
          for(int y=0;y<PD_STATE_THUMB_H;y++)for(int x=0;x<PD_STATE_THUMB_W;x++)
            px[y*PD_STATE_THUMB_W+x]=fb?fb[(y*192/PD_STATE_THUMB_H)*256+x*256/PD_STATE_THUMB_W]&0xFFFFFFu:0;
          atomic_file(autosaveState+".thumb",reinterpret_cast<const uint8_t*>(px.data()),px.size()*sizeof(uint32_t));
          autosave_info a=ds_autosave_info(snap,shellGame);a.kind=kind;std::snprintf(a.arg,sizeof a.arg,"%s",arg);
          a.saveTime=ds_file_time(save);
          if(autosave_info_write(autosaveInfo.c_str(),&a)){showToast(pd_tr("AUTOSAVED"));std::fprintf(stderr,"autosave: kept (%s)\n",autosave_kind_key(kind));}
        }else std::fprintf(stderr,"autosave: couldn't keep one: %s\n",problem.c_str());
        autosave_kept(&autosaveWatch,nowMs);
      }
    }
    quick_item quickItems[QUICK_TILES]{};
    quickItems[0].action=QUICK_COMPANION;
    quickItems[1].action=QUICK_SAVE_STATE;
    quickItems[2].action=QUICK_LOAD_STATE;
    quickItems[2].why=std::filesystem::exists(state)?nullptr:"No saved state";
    quickItems[QUICK_MUTE_TILE].action=QUICK_MUTE;quickItems[QUICK_MUTE_TILE].lit=pd_ds_muted;
    quickItems[QUICK_LEAVE].action=QUICK_COMPANION;quickItems[QUICK_LEAVE].label="LEAVE GAME";
    quickItems[QUICK_HEAL_TILE].action=QUICK_HEAL;quickItems[QUICK_HEAL_TILE].why=healWhy();
    const int quickTiles=healOk?QUICK_TILES:QUICK_TILES-1;
    if(showQuick){
      blocked|=keys&4095u;
      int dx=(pressed&(1u<<4)?1:0)-(pressed&(1u<<5)?1:0);
      int dy=(pressed&(1u<<7)?1:0)-(pressed&(1u<<6)?1:0);
      if(dx || dy)quickSelected=quick_step(quickTiles,quickSelected,dx,dy,canvas.w,canvas.h);
      if(pressed&(1u<<1))showQuick=false;
      else if((pressed&1) && !quickItems[quickSelected].why){
        showQuick=false;
        if(quickSelected==0)showCompanion=true;
        else if(quickSelected==QUICK_MUTE_TILE)toggleMute();
        else if(quickSelected==QUICK_LEAVE)done=true;
        else if(quickSelected==QUICK_HEAL_TILE){healAsk=true;healSel=1;blocked|=keys&4095u;pressed=0;}
        else {paused=true;pressed=quickSelected==1?1u:1u<<10;}
      }
      // Never forward the key which opened, navigated or closed the overlay.
      if(showQuick || showCompanion || done)pressed=0;
    }
    if(paused){if(pressed&(1u<<1))paused=false;if(pressed&(1u<<3))done=true;
      if(pressed&1){std::vector<uint8_t> w;if(!nds->saveState(w,err) || !atomic_file(state,w.data(),w.size())){std::fprintf(stderr,"DS state save failed: %s\n",err.c_str());failed=true;done=true;}else{ra_progress_save(state.c_str());showToast("STATE SAVED");}paused=false;}
      if(pressed&(1u<<10)){auto data=read_file(state);if(!data.empty()){rewindRing.clear();if(!nds->loadState(data,true,err)){failed=true;done=true;std::fprintf(stderr,"DS state load failed: %s\n",err.c_str());}else{stateLoaded=true;ra_progress_load(state.c_str());std::fprintf(stderr,"DS manual state loaded at core frame %llu\n",(unsigned long long)nds->frameCount());}}paused=false;}
    }else if(showQuick){
      nds->setButtons(0);nds->setTouch(0,0,false);
    }else if(showCompanion){
      blocked|=keys&4095u;
      // DS LAYOUT's picker (A on its SET row): the D-pad walks the tiles, A wears one, B leaves it as it was.
      if(layoutPick){
        int cols=pd_layout_picker_columns(canvas.w);
        if(pressed&(1u<<4))layoutSel=std::min(DSL_COUNT-1,layoutSel+1);
        if(pressed&(1u<<5))layoutSel=std::max(0,layoutSel-1);
        if(pressed&(1u<<6))layoutSel=std::max(0,layoutSel-cols);
        if(pressed&(1u<<7))layoutSel=std::min(DSL_COUNT-1,layoutSel+cols);
        if(pressed&1){(*lay)=layoutSel;layoutPick=false;showToast(ds_layout_name((*lay)));if(r3Held)showCompanion=false;}
        if(pressed&(1u<<1)){layoutPick=false;if(r3Held)showCompanion=false;}
        if(!layoutPick)r3Held=false;
        pressed=0;
      }
      // The shell's own controls (as the handheld core's: the DS keys in libretro's order); SET's rows are ours.
      static const int retroBit[12]={RETRO_DEVICE_ID_JOYPAD_A,RETRO_DEVICE_ID_JOYPAD_B,RETRO_DEVICE_ID_JOYPAD_SELECT,
        RETRO_DEVICE_ID_JOYPAD_START,RETRO_DEVICE_ID_JOYPAD_RIGHT,RETRO_DEVICE_ID_JOYPAD_LEFT,RETRO_DEVICE_ID_JOYPAD_UP,
        RETRO_DEVICE_ID_JOYPAD_DOWN,RETRO_DEVICE_ID_JOYPAD_R,RETRO_DEVICE_ID_JOYPAD_L,RETRO_DEVICE_ID_JOYPAD_X,RETRO_DEVICE_ID_JOYPAD_Y};
      unsigned retro=0;for(int k=0;k<12;k++)if(pressed&(1u<<k))retro|=1u<<retroBit[k];
      if(shell->frame.tab!=PD_TAB_SETTINGS || shell->frame.overlay!=PD_OVERLAY_NONE)cheatPage=cheatRemoving=cheatAsking=false;
      if(cheatPage && !layoutPick){
        const int rows=cheatAsking?2:cheatRows();
        if(pressed&(1u<<6))cheatSel=(cheatSel+rows-1)%rows;
        if(pressed&(1u<<7))cheatSel=(cheatSel+1)%rows;
        if(pressed&1){cheatAct(cheatSel);cheatSel=std::min(cheatSel,(cheatAsking?2:cheatRows())-1);}
        if(pressed&2){if(cheatAsking)cheatAct(0);else cheatPage=cheatRemoving=false;retro&=~(1u<<RETRO_DEVICE_ID_JOYPAD_B);}
        retro&=~((1u<<RETRO_DEVICE_ID_JOYPAD_A)|(1u<<RETRO_DEVICE_ID_JOYPAD_UP)|(1u<<RETRO_DEVICE_ID_JOYPAD_DOWN));
      }else if(shell->frame.tab==PD_TAB_SETTINGS && shell->frame.overlay==PD_OVERLAY_NONE && !layoutPick){
        if(pressed&(1u<<6))setting=(setting+DS_SETTINGS-1)%DS_SETTINGS;
        if(pressed&(1u<<7))setting=(setting+1)%DS_SETTINGS;
        if(pressed&1){if(setting==0)bottom=!bottom;else if(setting==1){layoutPick=true;layoutSel=(*lay);}else if(setting==2)prefs.resume=!prefs.resume;else if(setting==3)prefs.battle=1-prefs.battle;else if(setting==4)prefs.hud=!prefs.hud;
          else if(setting==5)prefs.shader=(prefs.shader+1)%POCKET_SHADERS;else if(setting==6)prefs.colors=(prefs.colors+1)%POCKET_COLORS_COUNT;
          else if(setting==7){  // LOOK: THIS GAME keeps SHADER and COLORS as they are now, USUAL goes back to ds-settings.ini's
            if(!gameLook){ownLook.shader=prefs.shader;ownLook.colors=prefs.colors;std::snprintf(ownLook.preset,sizeof ownLook.preset,"%s",pd_ds_preset);gameLook=game_look_save(lookPath,&ownLook);showToast(gameLook?"THIS GAME KEEPS ITS OWN LOOK":"COULDN'T KEEP THIS GAME'S LOOK");}
            else{game_look_forget(lookPath);gameLook=false;const DsPrefs usual=load_prefs(config);prefs.shader=usual.shader;prefs.colors=usual.colors;previous.shader=prefs.shader;previous.colors=prefs.colors;showToast("YOUR USUAL LOOK AGAIN");}}
          else if(setting==8)prefs.dim=!prefs.dim;else if(setting==9)prefs.wingLeft=!prefs.wingLeft;else if(setting==10)prefs.background=(prefs.look()+1)%POCKET_BACKGROUNDS;else if(setting==11)prefs.popout=!prefs.popout;
          else if(setting==12 && nds->cheatsSupported()){cheatPage=true;cheatSel=0;cheatRemoving=cheatAsking=false;cheatNote.clear();cheatFilesList();}
          else if(setting==13 && nds->resolutionSupported()!=0 && nds->wideAvailable()){prefs.resolution=prefs.resolution>=8?1:prefs.resolution+1;}
          else if(setting==DS_SECOND_SCREEN_ROW){
            pd_ds_second_screen=!pd_ds_second_screen;if(pd_ds_second_screen_saved)pd_ds_second_screen_saved(pd_ds_second_screen);
            second.follow(pd_ds_second_screen);}
          else if(setting==DS_AUTOSAVE_ROW){pd_ds_autosave=!pd_ds_autosave;if(pd_ds_autosave_saved)pd_ds_autosave_saved(pd_ds_autosave);}
          else if(setting==DS_SHINY_ROW && ds_shiny_gen(shellGame,shellSnap)){pd_ds_shiny_odds=(pd_ds_shiny_odds+1)%PD_SHINY_CHOICES;if(pd_ds_shiny_odds_saved)pd_ds_shiny_odds_saved(pd_ds_shiny_odds);}
          else if(setting==DS_EDGE_ROW && edgeGame)prefs.edgeMenu=!prefs.edgeMenu;}
      }
      if(retro && shell->control(retro) && (!shell->frame.moreOpened || !pd_ui_back(&shell->frame)))showCompanion=false;
    }else if(!done){
      uint32_t gameKeys=keys&~blocked;
      bool touchMode=(ds_touch_shown(touchPlace) || pop.win) && ((gameKeys&(1u<<2)) || peekShown);
      if(touchMode){if(gameKeys&(1u<<4))touchX=std::min(255,touchX+3);if(gameKeys&(1u<<5))touchX=std::max(0,touchX-3);if(gameKeys&(1u<<6))touchY=std::max(0,touchY-3);if(gameKeys&(1u<<7))touchY=std::min(191,touchY+3);
        stylus.x=float(touchX);stylus.y=float(touchY);stylus.everShown=true;}
      if(!ds_touch_shown(touchPlace) && !pop.win)pointerDown=false;
      if(pointerDown)nds->setTouch(pointerX,pointerY,true);
      else if(stylus.down && (ds_touch_shown(touchPlace) || pop.win))nds->setTouch(touchX,touchY,true);
      else nds->setTouch(touchX,touchY,touchMode && (gameKeys&1));
      uint32_t held=touchMode?0:gameKeys&4095u;if(!autosaveAsk)for(auto p:script)if(frame>=p.at && frame<p.at+p.n)held|=p.mask;
      {
        constexpr uint32_t CHOICE=0xf3;   // A, B and the D-pad
        const uint32_t fresh=held&~bandHeld;bandHeld=held;bandBlock&=held;
        if(bandKeys && !pointerDown && !stylus.down){
          const int dx=((fresh&16)?1:0)-((fresh&32)?1:0),dy=((fresh&128)?1:0)-((fresh&64)?1:0);
          const bool commands=bandView.panel==DsBattlePanel::Actions;
          if(commands){bandCommand=ds_band_step(bandCommand,dx,dy,bandView.enabled(3));bandStrip.actionFocus=bandCommand;}
          bandStrip.select(bandView,commands?0:dx,commands?0:dy,(fresh&1)!=0,(fresh&2)!=0);
          if(bandStrip.tapFrames)bandSettle=12;
          bandBlock|=held&CHOICE;
        }else if(bandSettle>0){bandSettle--;bandBlock|=held&CHOICE;}   // the game turning from one panel to the next
        held&=~bandBlock;
        const DsBattleTap tap=bandStrip.tick();
        if(tap.down && inBattleNow)nds->setTouch(tap.x,tap.y,true);
        bandKeys=false;   // until it's drawn again
        // An intro's choice the game only takes by touch, and MENU AT THE EDGE's presses.
        int tx=0,ty=0;
        if(startKeys.tick(stripShown && stripGame==startGame?startGame:nullptr,stripScreen,held,tx,ty) && !pointerDown)nds->setTouch(tx,ty,true);
        if(edgeTap>0){edgeTap--;nds->setTouch(edgeX,edgeY,true);}
        if(edgeMenu.tick(sequelBand,xmenuDrawn,held,tx,ty))nds->setTouch(tx,ty,true);
      }
      bool rewindScripted=rewindAt>=0 && frame>=rewindAt && frame<rewindAt+rewindFor;
      bool rewinding=pd_ds_rewind_on && ((pd_ds_rewind_held && pd_ds_rewind_held()) || rewindScripted) && !rewindRing.empty();
      if(rewinding){
        if(rewindStep++%6==0){
          if(!nds->loadState(rewindRing.back(),true,err))std::fprintf(stderr,"DS rewind failed: %s\n",err.c_str());
          if(rewindRing.size()>1)rewindRing.pop_back();
          if(rewindScripted)std::fprintf(stderr,"DS rewind to core frame %llu (%zu kept)\n",(unsigned long long)nds->frameCount(),rewindRing.size());
          nds->setButtons(0);nds->runFrame();
        }
        int16_t drop[2048];while(nds->takeAudio(drop,1024)){}
      }else{
        rewindStep=0;
        if(pd_ds_rewind_on && ++rewindTick>=60){
          rewindTick=0;std::vector<uint8_t> w;
          if(nds->saveState(w,err)){rewindRing.push_back(std::move(w));if(rewindRing.size()>20)rewindRing.pop_front();}
        }
        nds->setButtons(held);
        if(resolutionWanted!=resolutionAsked){
          resolutionAsked=resolutionWanted;resolutionNow=nds->setResolution(resolutionAsked);
          if(resolutionAsked>1 && nds->resolutionSupported()==0){prefs.resolution=1;showToast("DS RESOLUTION NEEDS OPENGL 3.2");}
          std::fprintf(stderr,"DS RESOLUTION %dx (asked %dx)\n",resolutionNow,resolutionAsked);
        }
        nds->runFrame();ra_frame();
        if(fastForward){
          // FF SPEED's frames this refresh (1.5x: one more, then none, the fraction carried; MAX: as many as about
          // 80% of a refresh fits), and with FF MUSIC on their sound sped up to one refresh's length, as in a GBA game.
          int n=2;
          if(ffSpeed>0){ffOwed+=ffSpeed/100.0;n=std::max(1,int(ffOwed));ffOwed-=n;}
          else if(ffFrameMs>0)n=std::clamp(int(800.0/nds->fps()/ffFrameMs),2,10);
          uint64_t ran=SDL_GetPerformanceCounter();
          for(int i=1;i<n;i++){nds->runFrame();ra_frame();}
          if(n>1)ffFrameMs=1000.0*(SDL_GetPerformanceCounter()-ran)/SDL_GetPerformanceFrequency()/(n-1);
          int16_t buf[2048];size_t got;ffSound.clear();
          while((got=nds->takeAudio(buf,1024)))if(pd_ds_ff_audio)ffSound.insert(ffSound.end(),buf,buf+got*2);
          if(pd_ds_ff_audio && audio.stream && !ffSound.empty()){
            const double speed=ffSpeed>0?ffSpeed/100.0:double(n);
            const size_t frames=ffSound.size()/2,kept=std::max<size_t>(1,size_t(frames/std::max(1.0,speed)));
            ffOut.resize(kept*2);
            for(size_t i=0;i<kept;i++){size_t j=std::min(frames-1,size_t(i*speed));ffOut[2*i]=ffSound[2*j];ffOut[2*i+1]=ffSound[2*j+1];}
            SDL_AudioStreamPut(audio.stream,ffOut.data(),int(ffOut.size()*2));
          }
        }else ffOwed=0;
      }
      if(nds->batteryWrites()!=lastWrites){lastWrites=nds->batteryWrites();quiet=0;}else quiet++;
      if(quiet>=60 && nds->batteryDirty()){auto s=nds->battery();if(!s.empty() && !atomic_file(save,s.data(),s.size())){failed=true;done=true;}else{nds->clearBatteryDirty();autosaveFlushes++;savedInfoDue=frame+60;}}
      int16_t samples[2048];size_t n;while((n=nds->takeAudio(samples,1024)))if(audio.stream)SDL_AudioStreamPut(audio.stream,samples,int(n*4));
      if(audio.stream){int available=SDL_AudioStreamAvailable(audio.stream);std::vector<uint8_t> out(std::max(0,available));if(available>0){SDL_AudioStreamGet(audio.stream,out.data(),available);ds_game_gain(out);if(SDL_GetQueuedAudioSize(audio.id)>unsigned(got.freq*2))SDL_ClearQueuedAudio(audio.id);SDL_QueueAudio(audio.id,out.data(),available);}}
    }
    if(prefs.popout && !pop.win){
      SDL_Window* game=SDL_RenderGetWindow(renderer);int x,y,w,h;ds_popout_spot(game,prefs,x,y,w,h);
      pop.win=SDL_CreateWindow(PRODUCT_NAME " touch screen",x,y,w,h,SDL_WINDOW_RESIZABLE);
      if(pop.win)pop.ren=SDL_CreateRenderer(pop.win,-1,0);
      if(pop.ren)pop.tex=SDL_CreateTexture(pop.ren,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,256,192);
      if(!pop.tex){std::fprintf(stderr,"TOUCH WINDOW: %s\n",SDL_GetError());pop.close();prefs.popout=false;showToast("NO TOUCH WINDOW HERE");}
      else{pop.id=SDL_GetWindowID(pop.win);if(game)SDL_RaiseWindow(game);pointerDown=false;}
    }else if(!prefs.popout && pop.win){pop.close();pointerDown=false;}
    if(lay==&autoLay && autoLay!=autoLayWas){layPick()=autoLay;pointLay();}  // stepped by hand: the player's pick now
    if(prefs!=previous){
      DsPrefs usual=prefs;
      if(gameLook){  // the game's look to its own file; ds-settings.ini keeps the usual one
        if(prefs.shader!=previous.shader || prefs.colors!=previous.colors){ownLook.shader=prefs.shader;ownLook.colors=prefs.colors;if(!game_look_save(lookPath,&ownLook))std::fprintf(stderr,"DS look write failed\n");}
        const DsPrefs onDisk=load_prefs(config);usual.shader=onDisk.shader;usual.colors=onDisk.colors;
      }
      if(usual!=load_prefs(config) && !save_prefs(config,usual))std::fprintf(stderr,"DS settings write failed\n");
    }
    if((paused || showCompanion || showQuick) && audio.id)SDL_ClearQueuedAudio(audio.id);
    int ow=1024,oh=768;
    if(!ds_display_pixels(renderer,ow,oh)){std::fprintf(stderr,"DS display setup failed: %s\n",SDL_GetError());failed=true;break;}
    {
      // The companion, menus and toasts fill the window at UI SIZE's scale, as the GBA companion's canvas does (at
      // least the 341 x 256 everything is laid out for).
      int sc=ds_ui_scale(341,256,ow,oh),cw=std::clamp(ow/sc,341,1024),ch=std::clamp(oh/sc,256,768);
      if(cw!=canvas.w || ch!=canvas.h){
        SDL_DestroyTexture(ui.p);SDL_DestroyTexture(overlay.p);
        ui.p=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGB888,SDL_TEXTUREACCESS_STREAMING,cw,ch);
        overlay.p=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,cw,ch);
        SDL_SetTextureBlendMode(overlay.p,SDL_BLENDMODE_BLEND);
        uiPixels.assign(size_t(cw)*ch,0);pd_canvas_init(&canvas,cw,ch,uiPixels.data());layoutScroll=0;
      }
    }
    const int look=prefs.look();
    set_color(renderer,showCompanion?0:pocket_backdrop_for(look).outside);SDL_RenderClear(renderer);SDL_SetRenderDrawColor(renderer,0,0,0,255);
    pocket_slang_use(prefs.shader==POCKET_SHADER_PRESET?presetFull().c_str():"");
    const bool heavy=prefs.shader==POCKET_SHADER_XBRZ || prefs.shader==POCKET_SHADER_PRESET;  // SIMPLE: drawn as SHARP
    pocket_shader_set(powerSimple && heavy?POCKET_SHADER_SHARP:prefs.shader,prefs.colors,true);
    if(const char* why=pocket_slang_error();*why)showToast(why);
    // The still wings' dim: any press, a finger, or the wings' facts changing count as activity.
    {uint32_t sign=uint32_t(snap.map)*2654435761u^uint32_t(snap.money)^uint32_t(snap.badges)<<20^uint32_t(snap.party.size())<<26;
     for(auto& m:snap.party)sign=sign*31+uint32_t(m.hp);
     if(keys!=lastActivityKeys || pointerDown || sign!=wingSign){wingActivity=SDL_GetTicks();lastActivityKeys=keys;wingSign=sign;}}
    if(!showCompanion)shellOpen=false;
    bool wingPanels=false;  // the party is in a wing: no HUD party row over the game
    if(showCompanion){
      if(!shellOpen){
        // Opening: the game stands still while the companion shows, so it reads the save, map and battle once.
        shellSnap=snap;ds_map_update(shellMap,shellSnap);
        if(shellSnap.mapX>=0 && shellSnap.mapY>=0){shell->mapX=shellSnap.mapX;shell->mapY=shellSnap.mapY;}
        shell->guideLoadedPage=-1;pd_ui_guide_reset(&shell->frame);
        ds_read_battle_companion(battleField,read32,nds->mainRam(),nds->mainRamSize(),shellSnap,shell->battle);
        shell->update_battle();shellOpen=true;
        if(pmd){
          struct Ram{const uint8_t* p;size_t n;} ram{nds->mainRam(),nds->mainRamSize()};
          pd_pmd_read_explorers(&pmdState,pmdGame,pmdEurope,[](void* ctx,uint32_t addr,void* out,size_t len){
            const auto* r=static_cast<const Ram*>(ctx);
            if(addr<0x02000000u || !r->p || !r->n)return false;
            const size_t at=(addr-0x02000000u)%r->n;  // main RAM mirrors through 0x02000000-0x02FFFFFF
            if(at+len>r->n)return false;
            std::memcpy(out,r->p+at,len);return true;
          },&ram);
        }
      }
      shell->settings.theme=pd_ds_theme;shell->darkMode=pd_ds_dark;
      // SET: the facts (TRAINER, PLACE, MONEY, DEX, or what this cart is), then this app's DS settings.
      char money[32];pd_ui_format_money(shellSnap.valid?shellSnap.money:-1,money,sizeof money);
      const std::string values[]={bottom?"BOTTOM":"TOP",(lay==&autoLay?std::string("AUTO: "):std::string())+ds_layout_name((*lay)),prefs.resume?"ON":"OFF",prefs.battle?"AUTO":"OFF",prefs.hud?"ON":"OFF",
        prefs.shader!=POCKET_SHADER_PRESET?std::string(pocket_shader_name(prefs.shader)):presetRel().empty()?std::string("PRESET (PICK IN SETTINGS)"):[&]{char n[48];pocket_slang_name(presetRel().c_str(),n,sizeof n);return std::string(n);}(),pocket_colors_name(prefs.colors),gameLook?"THIS GAME":"USUAL",prefs.dim?"ON":"OFF",std::string("TOUCH ")+(prefs.wingLeft?"LEFT":"RIGHT"),pocket_background_name(look),prefs.popout?"ON":"OFF",
        !nds->cheatsSupported()?"N/A":!pd_ds_cheats?"OFF":std::to_string(pd_cheats_enabled_count(&cheats))+" ON",
        // N/A: DSperate, or no OpenGL 3.2 here. EXPAND keeps the scale (its margins come from melonDS's OpenGL renderer).
        !nds->wideAvailable() || nds->resolutionSupported()==0?"N/A":prefs.resolution<2?"ORIGINAL":
          std::to_string(prefs.resolution)+(resolutionWanted<prefs.resolution?"x ("+std::to_string(resolutionWanted)+"x, POWER PROFILE)":std::string("x")),
        pd_ds_second_screen?"ON":"OFF",autosaveGame?(pd_ds_autosave?"ON":"OFF"):"N/A",
        ds_shiny_gen(shellGame,shellSnap)?PD_SHINY_LABELS[std::clamp(pd_ds_shiny_odds,0,PD_SHINY_CHOICES-1)]:"N/A",
        !edgeGame?"N/A":prefs.edgeMenu?"ON":"OFF"};
      static const char* const labels[DS_SETTINGS]={"SCREEN","DS LAYOUT","AUTO-RESUME","BATTLES","HUD","SHADER","COLORS","LOOK","DIM COMPANION","DS WING SIDE","BACKGROUND","TOUCH WINDOW","CHEATS","DS RESOLUTION","SECOND SCREEN","AUTOSAVE","SHINY ODDS","MENU AT THE EDGE"};
      pd_option_row rows[6+DS_SETTINGS];int info=0;
      std::string resolutionLabel=std::string(pd_ds_resolution_new?"\x04":"")+labels[13];
      std::string secondLabel=std::string(pd_ds_second_screen_new?"\x04":"")+labels[DS_SECOND_SCREEN_ROW];
      std::string autosaveLabel=std::string(pd_ds_autosave_new?"\x04":"")+labels[DS_AUTOSAVE_ROW];
      std::string edgeLabel=std::string(pd_ds_edge_menu_new?"\x04":"")+labels[DS_EDGE_ROW];
      std::string shinyLabel=std::string(pd_ds_shiny_odds_new?"\x04":"")+labels[DS_SHINY_ROW];
      char pmdPlace[64]="-",pmdMoney[32];
      if(pmd){
        if(pmdState.valid && pd_pmd_in_dungeon(&pmdState))pd_pmd_floor_name(pmdState.dungeon,pmdState.floor,pmdPlace,sizeof pmdPlace);
        else if(pmdState.valid)std::snprintf(pmdPlace,sizeof pmdPlace,"TOWN");
        pd_ui_format_money(pmdState.valid?long(pmdState.money):-1,pmdMoney,sizeof pmdMoney);
        rows[info++]={"TEAM",pmdState.valid && *pmdState.teamName?pmdState.teamName:"-"};
        rows[info++]={"PLACE",pmdPlace};
        rows[info++]={"MONEY",pmdMoney};
      }else if(shellGame==DsGame::Unsupported){
        rows[info++]={"THIS CART",ds_unsupported_label.c_str()};
        rows[info++]={"COMPANION","PLATINUM, HEARTGOLD, SOULSILVER, BLACK, WHITE, BLACK 2, WHITE 2"};
      }else{
        rows[info++]={"TRAINER",shellSnap.valid?shellSnap.trainer.c_str():"-"};
        rows[info++]={"PLACE",shellSnap.valid?ds_place(shellSnap.map,shellGame):"-"};
        rows[info++]={"MONEY",money};
        rows[info++]={"NATIONAL DEX",!shellSnap.dexValid?"-":shellSnap.nationalDex?"UNLOCKED":"LOCKED"};
      }
      // SECOND SCREEN while it's on: the address to open on a phone, and how many watch (or why it can't serve).
      if(pd_ds_second_screen && second.url[0])rows[info++]={"OPEN ON A PHONE",second.url};
      if(pd_ds_second_screen && !second.note.empty())rows[info++]={"SECOND SCREEN",second.note.c_str()};
      for(int i=0;i<DS_SETTINGS;i++)rows[info+i]={i==13?resolutionLabel.c_str():i==DS_SECOND_SCREEN_ROW?secondLabel.c_str():i==DS_AUTOSAVE_ROW?autosaveLabel.c_str():i==DS_SHINY_ROW?shinyLabel.c_str():i==DS_EDGE_ROW?edgeLabel.c_str():labels[i],values[i].c_str()};
      shell->hostRows=rows;shell->hostRowCount=info+DS_SETTINGS;shell->hostInfo=info;shell->hostSelected=setting;
      std::vector<pd_option_row> cheatView;
      std::string cheatCount;
      if(cheatPage && cheatAsking){
        cheatCount=std::to_string(cheats.count);
        cheatView={{"THIS GAME'S CODES",cheatCount.c_str()},{"CANCEL",""},{"REMOVE ALL",""}};
        shell->hostRows=cheatView.data();shell->hostRowCount=int(cheatView.size());shell->hostInfo=1;shell->hostSelected=cheatSel;
        shell->hostTitle="REMOVE ALL CHEATS?";
      }else if(cheatPage){
        // CHEATS' page in SET's place: the last thing it did, then its rows.
        int n=0;
        if(!cheatNote.empty())cheatView.push_back({"NOTE",cheatNote.c_str()});
        const int noteRows=int(cheatView.size());
        cheatView.push_back({"CHEATS",pd_ds_cheats?"ON":"OFF"});
        for(int i=0;i<cheats.count;i++)cheatView.push_back({cheats.list[i].name,cheatRemoving?"REMOVE":cheats.list[i].enabled?"ON":"OFF"});
        cheatView.push_back({"ADD FROM CLIPBOARD",""});
        static std::string importLabels[16];
        for(const auto& f:cheatFiles){importLabels[n]="IMPORT "+f;cheatView.push_back({importLabels[n].c_str(),""});n++;}
        if(cheats.count && cheatRemoving)cheatView.push_back({pd_ds_cheats_clear_new?"\x04""REMOVE ALL":"REMOVE ALL",""});
        if(cheats.count)cheatView.push_back({cheatRemoving?"DONE":"REMOVE",""});
        shell->hostRows=cheatView.data();shell->hostRowCount=int(cheatView.size());shell->hostInfo=noteRows;shell->hostSelected=cheatSel;
        shell->hostTitle="CHEATS";
      }
      if(shell->frame.tab==PD_TAB_ACHIEVEMENTS && (SDL_GetTicks()-raSyncedAt>=250 || raTab.wantBoard || raTab.wantRetry || !raSyncedAt)){
        ra_sync(&raTab);raSyncedAt=SDL_GetTicks()|1;
      }
      shell->draw(&canvas,shellSnap,shellGame!=DsGame::Unsupported,shellMap,shellIcons);
      if(!cheatPage && !layoutPick && setting==DS_SECOND_SCREEN_ROW && shell->frame.tab==PD_TAB_SETTINGS &&
         shell->frame.overlay==PD_OVERLAY_NONE)second.draw_card(&canvas);
      shell->hostRows=nullptr;shell->hostTitle="SETTINGS";
      pd_settings hostLook{};hostLook.theme=pd_ds_theme;hostLook.darkMode=pd_ds_dark;pd_look_apply(nullptr,&hostLook);
      if(layoutPick)pd_layout_picker_draw(&canvas,"DS LAYOUT",ds_layout_options(),DSL_COUNT,(*lay),layoutSel,-1,&layoutScroll,layoutTiles);
      uint8_t v=prefs.dim?150:255;SDL_SetTextureColorMod(ui.p,v,v,v);blit(renderer,ui.p,uiPixels.data(),canvas.w,canvas.h,ow,oh);SDL_SetTextureColorMod(ui.p,255,255,255);}
    else{
      // ONE SCREEN when the game wants the touch screen and no strip knows it: both screens side by side, nothing
      // dimmed (FullDex's spread). The controller stylus still floats it in over the game.
      // FULL SCREEN too: floating it over the game hid what the top screen shows then (Platinum's bag list and its
      // item text sit on the top screen while the touch screen picks the pocket).
      const bool spread=layout==DSL_ONE && (*lay)==DSL_ONE && (touchWanted || battleSpread || pageKind==DS_PAGE_SPREAD) && !stylusShown && !stripShown && !view.bottom && !pop.win && !peekShown;
      auto placeIn=[&](int room){return ds_place_with_pieces(pieceGame,spread?int(DSL_SIDE):layout,ow,oh,view.bottom,
                                                             peekShown || ((touchWanted || stylusShown) && !view.bottom && !pop.win && !stripShown && !spread),
                                                             prefs.wingLeft,room);};
      if(zoomStep && !(expand && !view.bottom && !paused)){  // EXPAND: the camera takes ZOOM (below)
        // Larger game = less wing room: WINGS FIRST, BALANCED, GAME FIRST. AUTO starts from the room it picked for this
        // window (WINGS FIRST on a roomy one), not always BALANCED, so the first step is one step.
        int room=zoomRoom>=0?zoomRoom:pd_ds_wing_room;
        if(room==DS_WING_ROOM_AUTO)room=placeIn(DS_WING_ROOM_AUTO).top.w==placeIn(DS_WING_ROOM_BALANCED).top.w?DS_WING_ROOM_BALANCED:DS_WING_ROOM_WINGS_FIRST;
        if(room<0||room>2)room=DS_WING_ROOM_BALANCED;
        if(placeIn(DS_WING_ROOM_GAME_FIRST).top.w==placeIn(DS_WING_ROOM_WINGS_FIRST).top.w)showToast("ZOOM: NO WINGS IN THIS LAYOUT");
        else{
          zoomRoom=std::clamp(room-zoomStep,int(DS_WING_ROOM_GAME_FIRST),int(DS_WING_ROOM_WINGS_FIRST));
          static const char* const rooms[3]={"ZOOM: GAME FIRST","ZOOM: BALANCED","ZOOM: WINGS FIRST"};showToast(rooms[zoomRoom]);
        }
        zoomStep=0;
      }
      DsPlacement place=placeIn(zoomRoom>=0?zoomRoom:pd_ds_wing_room);
      if((*lay)==DSL_ONE && layout==DSL_PIP && !spread)ds_pip_beside(ow,prefs.wingLeft,place);
      // A BAND page: the top screen's strip over the touch screen, one picture.
      DsBox pageBand{};
      if(pageKind==DS_PAGE_BAND && !stylusShown && !peekShown){
        DsBox touchBox;ds_page_band(pageSet->pages[menuPage],ow,oh,pageBand,touchBox);
        if(touchBox.shown()){place=DsPlacement{};place.used=DSL_ONE;place.touch=touchBox;}else pageBand={};
      }
      // TOUCH IN WING: the touch screen on a card of its own in its wing, titled, so it reads as part of the wing.
      DsBox touchCard{};
      if(place.used==DSL_WING && place.touch.shown() && place.touch.w<place.top.w && !place.touchFloats){
        const DsBox wing=place.touch;
        const int m=std::max(4,wing.w/24),title=std::max(18,wing.w/12),tw=wing.w-2*m,th=tw*3/4;
        place.touch={wing.x+m,wing.y+wing.h-th-m,tw,th};
        touchCard={wing.x+m/2,place.touch.y-title-m/2,wing.w-m,th+title+m};
        if(place.panel[1].shown())place.panel[1].h=std::max(0,touchCard.y-m/2-place.panel[1].y);
      }
      // EXPAND's room: the window, less the side the touch screen sits on when it's beside the game.
      bool wideShown=false;
      // Not in the spread: both screens stay whole, level and centred.
      if(expand && !view.bottom && !paused && !spread && !pageBand.shown()){
        SDL_Rect area{0,0,ow,oh};
        const DsBox &g=place.top,&t=place.touch;
        if(t.shown() && !place.touchFloats && !place.inset){
          if(t.x>=g.x+g.w)area.w=t.x;
          else if(t.x+t.w<=g.x){area.x=t.x+t.w;area.w=ow-area.x;}
          else if(t.y>=g.y+g.h)area.h=t.y;
          else if(t.y+t.h<=g.y){area.y=t.y+t.h;area.h=oh-area.y;}
        }
        // The wings' panels too: the picture stays between them (in Black it ran under the left wing, cutting its
        // text box off).
        int left=area.x,right=area.x+area.w;
        for(const DsBox& p:place.panel)if(p.shown()){
          if(p.x+p.w<=g.x+g.w/2)left=std::max(left,p.x+p.w);
          else if(p.x>=g.x+g.w/2)right=std::min(right,p.x);
        }
        if(right-left>=256){area.x=left;area.w=right-left;}
        wideLevelCount=wide_camera_levels(area.w,area.h,256,192,PK_NDS_WIDE_MAX_W,PK_NDS_WIDE_MAX_H,wideLevels);
        if(zoomStep){
          // ZOOM IN / OUT step the camera (closest first), as in a GBA game.
          int was=wideCam.level;
          wideCam.level=std::clamp(wideCam.level-zoomStep,0,wideLevelCount-1);
          char text[32];std::snprintf(text,sizeof text,"ZOOM %d OF %d",wideCam.level+1,wideLevelCount);
          showToast(wideCam.level==was?(zoomStep>0?"ZOOM: CLOSEST":"ZOOM: FARTHEST"):text);
          zoomStep=0;
        }
        int scene=inBattle?WIDE_SCENE_OFF:nds->topFadedOut()?WIDE_SCENE_FADE:(fieldBits&PK_NDS_FIELD_MENU)?WIDE_SCENE_MENU:
          !(fieldBits&PK_NDS_FIELD_SCREEN)?WIDE_SCENE_OFF:(fieldBits&PK_NDS_FIELD_TEXT)?WIDE_SCENE_TEXT:WIDE_SCENE_FIELD;
        float s=wide_camera_frame(&wideCam,scene,pd_ds_auto_zoom,wideLevels,wideLevelCount,SDL_GetTicks()|1);
        unsigned ww=256,wh=192;wide_camera_window(area.w,area.h,256,192,PK_NDS_WIDE_MAX_W,PK_NDS_WIDE_MAX_H,s,&ww,&wh);
        int wx=-(int(ww)-256)/2,wy=-(int(wh)-192)/2;
        widePixels.resize(size_t(ww)*wh);
        // At DS RESOLUTION's scale the core hands over the last window it put together at that scale (margins and
        // all, drawn by melonDS's OpenGL renderer); it's placed where that window falls in this one.
        int hx=0,hy=0,hw=0,hh=0,hs=0;const uint32_t* hp=wideMargins?nds->wideViewHi(&hx,&hy,&hw,&hh,&hs):nullptr;
        if(hp){
          if(hw*hs!=wideHiTexW || hh*hs!=wideHiTexH){
            if(wideHiTex.p)SDL_DestroyTexture(wideHiTex.p);
            wideHiTex.p=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,hw*hs,hh*hs);
            if(wideHiTex.p)SDL_SetTextureScaleMode(wideHiTex.p,SDL_ScaleModeLinear);
            wideHiTexW=hw*hs;wideHiTexH=hh*hs;
          }
          if(wideHiTex.p){
            int dw=int(std::lround(ww*s)),dh=int(std::lround(wh*s));
            int ox=area.x+(area.w-dw)/2,oy=area.y+(area.h-dh)/2;
            SDL_Rect dst{ox+int(std::lround((hx-wx)*s)),oy+int(std::lround((hy-wy)*s)),int(std::lround(hw*s)),int(std::lround(hh*s))};
            SDL_RenderSetClipRect(renderer,&area);
            SDL_UpdateTexture(wideHiTex.p,nullptr,hp,wideHiTexW*4);SDL_RenderCopy(renderer,wideHiTex.p,nullptr,&dst);
            SDL_RenderSetClipRect(renderer,nullptr);
            wideShown=true;
          }
        }else if(wideMargins && nds->wideView(widePixels.data(),wx,wy,int(ww),int(wh))){
          if(int(ww)!=wideTexW || int(wh)!=wideTexH){
            if(wideTex.p)SDL_DestroyTexture(wideTex.p);
            wideTex.p=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,int(ww),int(wh));
            wideTexW=int(ww);wideTexH=int(wh);
          }
          int dw=int(std::lround(ww*s)),dh=int(std::lround(wh*s));
          SDL_Rect dst{area.x+(area.w-dw)/2,area.y+(area.h-dh)/2,dw,dh};
          SDL_RenderSetClipRect(renderer,&area);
          if(!(pocket_shader_active() && pocket_shader_draw(renderer,widePixels.data(),int(ww),int(ww),int(wh),true,&dst)) && wideTex.p){
            SDL_UpdateTexture(wideTex.p,nullptr,widePixels.data(),int(ww)*4);SDL_RenderCopy(renderer,wideTex.p,nullptr,&dst);
          }
          SDL_RenderSetClipRect(renderer,nullptr);
          wideShown=true;
        }
        nds->wideWindow(wx,wy,int(ww),int(wh));
      }
      // TOUCH IN WING's pop out (above): the touch screen grows from its wing card to as large as fits, over the
      // dimmed game, as ONE SCREEN floats it in. EXPAND's room (above) is the wing layout's either way.
      wingCard=touchCard.shown() && !view.bottom && !paused?touchCard:DsBox{};
      if(!wingCard.shown() || showCompanion){popTarget=false;popAnim=0;}
      popAnim=std::clamp(popAnim+(popTarget?1.0f:-1.0f)/7,0.0f,1.0f);
      if(popAnim>0){
        const DsBox from=place.touch,big=ds_fit(ow/16,oh/16,ow-ow/8,oh-oh/8,256,192,false);
        const float k=popAnim*popAnim*(3-2*popAnim);
        auto mix=[k](int a,int b){return a+int(std::lround((b-a)*k));};
        auto mixBox=[&](const DsBox& a,const DsBox& b){return DsBox{mix(a.x,b.x),mix(a.y,b.y),mix(a.w,b.w),mix(a.h,b.h)};};
        // TOUCH GROWS BESIDE THE GAME: the top screen gives a little room and the touch screen takes it, side by side.
        DsBox bTop,bTouch,bParty;
        if(prefs.touchGrow==1 && ds_wing_beside(ow,oh,place.top,prefs.wingLeft,from.w,bTop,bTouch,bParty)){
          place.top=mixBox(place.top,bTop);place.touch=mixBox(from,bTouch);
          if(place.panel[0].shown())place.panel[0]=mixBox(place.panel[0],bParty);
          place.panel[1]={};touchCard={};
        }else{
          place.touch=mixBox(from,big);
          place.touchFloats=true;touchCard={};
        }
      }
      // The game the cards keep clear of: EXPAND's wide battle picture fills the window's width, so no side bars are
      // free then and the foe's card goes to the strip's left end.
      auto cardGame=[&]{return wideShown?view_rect{0,place.top.y,ow,place.top.h}:view_rect{place.top.x,place.top.y,place.top.w,place.top.h};};
      DsPieceLayout lay;
      DsBand bandNow;  // ONE SCREEN's band as FullDex lays it out (ds_band.h), when it's what shows
      const DsPieceGame* layGame=pieceGame;
      int keep=0;  // the band's left end the foe's card takes
      if(place.pieces){int sc=ds_pieces_detect(*pieceGame,nds->framebuffer(1));if(sc>=0)lay=ds_pieces_arrange(*pieceGame,sc,place.wing);}
      else if(stripShown && !peekShown && stripGame && stripGame==unovaBattle && place.used==DSL_ONE){
        if(bandView.panel!=DsBattlePanel::Native && stripScreen==(bandView.panel==DsBattlePanel::Moves))
          bandNow=ds_band_gen5(sequelBand,stripScreen,nds->framebuffer(1),nds->framebuffer(0),place.top,wideShown?ow:place.top.x+place.top.w);
      }else if(stripShown && !peekShown && stripGame && stripGame==unovaMenu && place.used==DSL_ONE)
        bandNow=ds_band_xmenu_gen5(sequelBand,nds->framebuffer(1),place.top,ow);
      else if(stripShown && !peekShown && stripGame && stripGame==startGame && place.used==DSL_ONE){
        if(ds_pieces_detect(*startGame,nds->framebuffer(1))==stripScreen)bandNow=ds_start_band(*startGame,stripScreen,nds->framebuffer(1),place.top,ow);
      }
      else if(stripShown && !peekShown && !cardsWanted && stripGame && stripGame==pieceGame && (bandView.panel!=DsBattlePanel::Native || (bandLinger>0 && bandLast.first==stripScreen)) &&
              place.used==DSL_ONE && ds_pieces_detect(*stripGame,nds->framebuffer(1))==stripScreen){
        const bool moves=stripScreen==1;   // TOUCH PIECES' COMMAND 0, MOVES 1
        // A pick made, the game wipes its buttons before the next panel: they stay in the band, as they were, till they go.
        if(bandView.panel!=DsBattlePanel::Native){bandLinger=20;bandLast={stripScreen,moves?bandStrip.moveFocus:bandCommand};}
        else bandLinger--;
        bandNow=ds_band_gen4(*stripGame,stripScreen,nds->framebuffer(1),place.top,ow,bandLast.second);
        bandKeys=bandNow.shown() && !showQuick && !paused && bandView.panel!=DsBattlePanel::Native && moves==(bandView.panel==DsBattlePanel::Moves);
      }
      else if(stripShown && !peekShown && stripGame && place.used==DSL_ONE && place.top.shown() && ds_pieces_detect(*stripGame,nds->framebuffer(1))==stripScreen){
        layGame=stripGame;
        DsBox band;
        // FULL SCREEN: the row leaves the band's left end to the foe's card (none when the side bars have room for it).
        keep=cardsWanted && cardInfo.foe[0]?battle_cards_band_room(ow,oh,cardGame(),&cardInfo):0;
        if(stripGame->screens[stripScreen].place)lay=ds_pieces_overlay(*stripGame,stripScreen,place.top,ow);  // over the top screen
        else lay=ds_pieces_strip(*stripGame,stripScreen,place.top,ow,band,keep);                              // along its foot
        if(lay.shown()){place.pieces=true;place.strip=true;place.band=band;}
      }
      if(bandNow.shown()){layGame=stripGame;lay=bandNow.lay;place.pieces=true;place.strip=true;}
      // FULL SCREEN CARDS: the band carries the battle boxes (../battle_box.h) instead of the game's own button art:
      // FIGHT / BAG / POKeMON / RUN, or the moves tinted by kind with the newer games' words, each pressing the game's
      // own button under it (the piece's place becomes the box's, so a press lands on the game's button).
      bool boxesShown=false;
      if(cardsWanted && place.strip && lay.shown() && place.band.shown() && layGame==stripGame &&
         !stripGame->screens[lay.screen].place){
        const DsPieceScreen& sc=stripGame->screens[lay.screen];
        battle_box_fill_source(&cardBattle,&source,!std::strcmp(sc.name,"COMMAND")?BATTLE_BOX_ACTIONS:BATTLE_BOX_MOVES,&dsBox);
        const int need=dsBox.menu==BATTLE_BOX_ACTIONS?4:BATTLE_BOX_BACK+1;
        if(dsBox.menu!=BATTLE_BOX_NONE && sc.count==need && int(lay.placed.size())==need){
          battle_box_place_rect(view_rect{place.band.x+keep,place.band.y,place.band.w-keep,place.band.h},&dsBox,&dsBoxAt);
          if(dsBoxAt.panel){
            for(int i=0;i<need;i++){
              DsPiecePlaced& pl=lay.placed[i];
              if(i<dsBoxAt.buttons && dsBoxAt.bw[i]>0){
                const DsBox b{int(dsBoxAt.bx[i]),int(dsBoxAt.by[i]),int(dsBoxAt.bw[i]),int(dsBoxAt.bh[i])};
                pl.card=b;pl.art=b;
              }else pl=DsPiecePlaced{};
            }
            boxesShown=true;
          }
        }
      }
      if(lay.shown()!=pieceLay.shown() || lay.screen!=pieceLay.screen || (lay.shown() && layGame!=pieceLayGame))pointerDown=false;  // the screen changed under a press
      bool topInset=place.inset && view.bottom;  // PICTURE IN PICTURE swapped: the top screen is the small one
      if(topInset)drawDs(1,touchTex.p,place.touch);
      if(!wideShown)drawDs(0,top.p,place.top);
      // TOUCH IN WING / WINGS: the companion's panels in the wings (under a floating touch screen's dim).
      if(!wideShown && (place.panel[0].shown() || place.panel[1].shown() || place.split()))gutter_screen(renderer,topInset?place.touch:place.top,look);
      for(auto& b:wingButtons)b={};
      if(snap.valid && place.panel[1].shown())ds_map_update(shellMap,snap);  // the right wing's map: its marks as the save has them
      for(int i=0;i<2;i++){
        wingBoxes[i]=place.touchFloats?DsBox{}:place.panel[i];  // dimmed under a floating touch screen: no taps
        const bool battleWing=btWings && wingBattle.inBattle;
        if(wingTex[i].p)draw_wing_panel(renderer,wingTex[i].p,wingPixels,place.panel[i],i,snap,supported,shellGame!=DsGame::Unsupported,shellIcons,prefs.dim,oh,look,SDL_GetTicks()-wingActivity,&shellMap,soulSilverCart,
                                        battleWing?&wingBattle:nullptr,&source,place.panel[i].x<place.top.x?0:1);
      }
      if(place.touchFloats)for(auto& b:wingButtons)b={};
      wingPanels=place.panel[0].shown();
      if(place.touchFloats){SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);SDL_SetRenderDrawColor(renderer,0,0,0,150);SDL_RenderFillRect(renderer,nullptr);SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);}
      if(place.touchFloats || place.inset)frame_screen(renderer,topInset?place.top:place.touch);
      if(touchCard.shown() && !topInset){
        const pocket_backdrop bk=pocket_backdrop_for(look);
        const uint32_t edge=bk.cards?bk.border:0x283040,face=bk.cards?bk.card:0x181c24;
        const int step=std::max(1,touchCard.w/160);
        fill_card(renderer,touchCard,step,edge);
        fill_card(renderer,{touchCard.x+step,touchCard.y+step,touchCard.w-2*step,touchCard.h-2*step},step,face);
        if(cardLabel.p){
          static std::vector<uint32_t> lp(192*24);pd_canvas lc;pd_canvas_init(&lc,192,24,lp.data());
          pd_fill(&lc,0,0,192,24,face);
          const int lw=std::min(192,pd_heading(&lc,2,4,"TOUCH SCREEN",PD_VALUE,PD_VALUE_SHADOW)+4);
          SDL_UpdateTexture(cardLabel.p,nullptr,lp.data(),192*4);
          const int s=std::max(1,(place.touch.y-touchCard.y)/24);
          SDL_Rect src{0,0,lw,24},dst{touchCard.x+2*step,place.touch.y-24*s,lw*s,24*s};SDL_RenderCopy(renderer,cardLabel.p,&src,&dst);
        }
      }
      if(topInset)drawDs(0,top.p,place.top);
      else drawDs(1,touchTex.p,place.touch);
      if(pageBand.shown()){
        // The strip: the whole top screen drawn at the band's scale, clipped to the band.
        const DsBox& src=pageSet->pages[menuPage].band;const double s=double(pageBand.w)/256;
        const DsBox whole{pageBand.x-int(std::lround(src.x*s)),pageBand.y-int(std::lround(src.y*s)),pageBand.w,int(std::lround(192*s))};
        SDL_Rect clip{pageBand.x,pageBand.y,pageBand.w,pageBand.h};SDL_RenderSetClipRect(renderer,&clip);
        drawDs(0,top.p,whole);
        SDL_RenderSetClipRect(renderer,nullptr);
      }
      if(place.strip && lay.shown() && place.band.shown()){
        // The strip's band: the app's dark card colour, a lighter rule along its top, over the battle's message box.
        const pocket_backdrop bk=pocket_backdrop_for(look);
        SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
        set_color(renderer,bk.cards?bk.card:0x20242c,255);
        SDL_Rect b{place.band.x,place.band.y,place.band.w,place.band.h};SDL_RenderFillRect(renderer,&b);
        set_color(renderer,bk.cards?bk.border:0x5a6270,255);
        SDL_Rect rule{place.band.x,place.band.y,place.band.w,std::max(1,place.band.h/52)};SDL_RenderFillRect(renderer,&rule);
        SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
      }
      if(boxesShown){
        if(!cardKit)cardKit=uk_open(renderer);
        if(cardKit){uk_look boxLook;uk_look_for(pd_ds_app_theme,pd_ds_dark,&boxLook);battle_box_draw(cardKit,&boxLook,&dsBoxAt,&dsBox);}
      }else if(bandNow.shown()){
        const double u=double(place.top.h)/192;
        if(bandNow.message.shown()){
          // The game's message box: its left part at the window's edge, closed with its own left edge mirrored.
          const DsBox &m=bandNow.message,&e=bandNow.messageEdge;
          const SDL_Rect clip{m.x,m.y,m.w,m.h};SDL_RenderSetClipRect(renderer,&clip);
          drawDs(0,top.p,{m.x,place.top.y,place.top.w,place.top.h});
          SDL_RenderSetClipRect(renderer,nullptr);
          int hw=0,hh=0;const uint32_t* hi=nds->framebufferHi(0,&hw,&hh);
          const bool sharp=hi && hiTex[0].p && hw==hiW[0];const int k=sharp?std::max(1,hw/256):1;
          if(!sharp)SDL_UpdateTexture(top.p,nullptr,nds->framebuffer(0),256*4);
          const SDL_Rect src{0,DS_BAND_Y*k,DS_BAND_EDGE*k,DS_BAND_H*k},dst{e.x,e.y,e.w,e.h};
          SDL_RenderCopyEx(renderer,sharp?hiTex[0].p:top.p,&src,&dst,0,nullptr,SDL_FLIP_HORIZONTAL);
        }
        if(bandTex.p)draw_band(renderer,bandTex.p,bandNow,u);
      }else if(lay.shown() && pieceTex.p && pieceLabel.p)draw_pieces(renderer,pieceTex.p,pieceLabel.p,*layGame,lay,nds->framebuffer(1),look);
      else if(place.split()){for(int i=0;i<2;i++)gutter_screen(renderer,place.half[i],look);draw_halves(renderer,touchTex.p,nds->framebuffer(1),place);}
      // FULL SCREEN's battle cards over ONE SCREEN's battle: the foe's card at the strip's left end (or in the side bars,
      // with the moves' card), and how each move does on the strip's own move buttons.
      if(cardsWanted && cardInfo.foe[0] && place.used==DSL_ONE && place.top.shown() && !place.touchFloats && !spread &&
         !view.bottom && !bandNow.shown()){
        if(!cardKit)cardKit=uk_open(renderer);
        if(cardKit){
          uk_look cardLook;uk_look_for(pd_ds_app_theme,pd_ds_dark,&cardLook);
          const view_rect g=cardGame();
          const bool inStrip=place.strip && lay.shown() && place.band.shown() && layGame==stripGame;
          const view_rect band=inStrip?view_rect{place.band.x,place.band.y,place.band.w,place.band.h}:view_rect{0,0,0,0};
          battle_cards_draw_ds(cardKit,&cardLook,ow,oh,g,band,&cardInfo);
          if(inStrip && !boxesShown && !std::strcmp(layGame->screens[lay.screen].name,"MOVES"))
            for(int i=0;i<cardInfo.moves && i<4 && i<int(lay.placed.size());i++){
              const DsPiecePlaced& pl=lay.placed[i];
              battle_cards_move_tag(cardKit,&cardLook,pl.card.h*0.26f,float(pl.card.x),float(pl.card.y),float(pl.card.w),cardInfo.pct[i]);
            }
        }
      }
      // MENU AT THE EDGE, over the world.
      edgeLay={};
      if(edgeUp && !paused && !bandNow.shown() && place.used==DSL_ONE && place.top.shown() && bandTex.p){
        const DsBand column=edgeGame==&ds_edge_unova::GAME?ds_edge_unova_band(edgeMenu,place.top,ow):ds_edge_hgss_band(nds->framebuffer(1),place.top,ow);
        if(column.shown()){draw_band(renderer,bandTex.p,column,double(place.top.h)/192);edgeLay=column.lay;}
      }
      pieceLay=paused?DsPieceLayout{}:lay;pieceLayGame=layGame;
      touchPlace=paused?DsPlacement{}:place;
    }
    if(showCompanion){touchPlace={};pieceLay={};}
    bool hudShown=!showCompanion && !paused && (showQuick || (prefs.hud && !wingPanels && snap.valid && !view.bottom && !inBattle && (fieldBits&PK_NDS_FIELD_SCREEN) && !(fieldBits&(PK_NDS_FIELD_LOCKED|PK_NDS_FIELD_MENU))));
    bool toastShown=!showCompanion && !paused && !toast.empty() && int(toastUntil-SDL_GetTicks())>0;
    if(hudShown || toastShown){
      for(auto& p:uiPixels)p=QUICK_CLEAR;
      if(toastShown){int tw=std::min(pd_text_width(toast.c_str())+20,canvas.w-16);pd_title_box(&canvas,(canvas.w-tw)/2,8,tw,22,PD_TITLE_FILL);pd_text_fit(&canvas,(canvas.w-tw)/2+10,pd_text_y(8,22),tw-20,toast.c_str(),PD_TITLE_TEXT,PD_TITLE_SHADOW);}
      if(!hudShown){}
      else if(showQuick)quick_draw(&canvas,nullptr,quickItems,quickTiles,quickSelected);
      else {
        pd_snapshot hs=ds_party_snapshot(snap);hs.valid=true;
        struct HudArt {const DsCompanion* snap;const pd_snapshot* view;const std::vector<std::vector<uint32_t>>* art;} context{&snap,&hs,&shellIcons};
        hud_party_draw(&canvas,&hs,&context,[](pd_canvas* c,void* data,const pd_mon* m,int x,int y,bool faded){
          auto& ctx=*static_cast<HudArt*>(data);auto& mon=ctx.snap->party[m-ctx.view->party];
          if(!ds_party_icon(c,mon,*ctx.art,x,y,faded))pd_text_fit(c,x,y+10,32,m->nickname,faded?0xa8b0c0:0xf8f8f8,0x303840);
        });
      }
      quick_finish(&canvas);blit(renderer,overlay.p,uiPixels.data(),canvas.w,canvas.h,ow,oh);
    }
    if(ds_touch_shown(touchPlace) && !showCompanion && !paused && !showQuick && ((keys&(1u<<2)) || stylusShown || peekShown)){
      int x,y;bool on=true;
      if(touchPlace.pieces && pieceLay.shown())on=ds_pieces_to_window(*pieceLayGame,pieceLay,touchX,touchY,x,y);else ds_touch_to_window(touchPlace,touchX,touchY,x,y);
      if(on){
        if(stylusShown || peekShown){
          const DsBox& tb=touchPlace.split()?touchPlace.half[0]:touchPlace.touch;
          draw_stylus(renderer,x,y,std::max(6,(touchPlace.split()?tb.w*2:tb.w)/48),stylus.down || (peekShown && (keys&1)));
        }else{
      SDL_SetRenderDrawColor(renderer,0,0,0,255);SDL_Rect outline{x-5,y-5,11,11};SDL_RenderDrawRect(renderer,&outline);
      SDL_SetRenderDrawColor(renderer,255,255,255,255);SDL_RenderDrawLine(renderer,x-4,y,x+4,y);SDL_RenderDrawLine(renderer,x,y-4,x,y+4);
        }
    }}
    if(paused){
      pd_backdrop(&canvas);int bx=(canvas.w-311)/2,by=(canvas.h-170)/2;pd_title_box(&canvas,bx,by,311,25,PD_TITLE_FILL);
      pd_text(&canvas,bx+10,pd_text_y(by,25),"PAUSED",PD_TITLE_TEXT,PD_TITLE_SHADOW);pd_list_box(&canvas,bx,by+30,311,140);
      pd_text(&canvas,bx+13,by+50,"B resume   A save state",PD_LABEL,PD_LABEL_SHADOW);pd_text(&canvas,bx+13,by+80,"X load state   START quit",PD_LABEL,PD_LABEL_SHADOW);
      blit(renderer,ui.p,uiPixels.data(),canvas.w,canvas.h,ow,oh);}
    if(healAsk){
      if(!cardKit)cardKit=uk_open(renderer);
      if(cardKit){
        uk_look look;uk_look_for(pd_ds_app_theme,pd_ds_dark,&look);
        const std::string hint=std::string(pd_tr("A CHOOSE"))+" · "+pd_tr("B NO");
        healSheet.ask=pd_tr("HEAL YOUR WHOLE TEAM?");healSheet.detail=pd_tr("HP, PP AND STATUS, AS AT THE NURSE. SAVE IN THE GAME TO KEEP IT.");
        healSheet.answer[0]=pd_tr("NO");healSheet.answer[1]=pd_tr("YES");healSheet.askSelected=healSel;
        game_sheet_question(cardKit,&look,ow,oh,&healSheet,hint.c_str());
        SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
      }
    }
    if(autosaveAsk){  // AUTOSAVE's question over the dimmed game: the save and the autosave side by side
      SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);SDL_SetRenderDrawColor(renderer,0,0,0,0x88);
      SDL_RenderFillRect(renderer,nullptr);SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
      autosave_card k{};k.save=&autosaveSave;k.autosave=&autosaveMine;k.thumb=autosaveThumb.empty()?nullptr:autosaveThumb.data();
      game_display_name(romPath.filename().u8string().c_str(),true,k.game,sizeof k.game);k.now=std::time(nullptr);k.selected=autosaveSel;
      autosave_card_draw(&canvas,&k);quick_finish(&canvas);blit(renderer,overlay.p,uiPixels.data(),canvas.w,canvas.h,ow,oh);
    }
    // Tests: POCKET_DS_SHOTS=N keeps a picture every N frames too, <shot>-<frame>.
    if(static const int every=std::getenv("POCKET_DS_SHOTS")?std::atoi(std::getenv("POCKET_DS_SHOTS")):0;shot && every>0 && frame%every==0){
      std::string path=shot;const size_t dot=path.rfind('.');path.insert(dot==std::string::npos?path.size():dot,"-"+std::to_string(100000+frame).substr(1));
      std::vector<uint32_t> pixels(size_t(ow)*oh);if(!SDL_RenderReadPixels(renderer,nullptr,SDL_PIXELFORMAT_ARGB8888,pixels.data(),ow*4))pd_png_write(path.c_str(),ow,oh,pixels.data());
    }
    if(shot && limit && frame==limit-1){std::vector<uint32_t> pixels(size_t(ow)*oh);if(!SDL_RenderReadPixels(renderer,nullptr,SDL_PIXELFORMAT_ARGB8888,pixels.data(),ow*4))pd_png_write(shot,ow,oh,pixels.data());}
    if(pd_ds_present)pd_ds_present();else SDL_RenderPresent(renderer);
    if(pop.win){
      // TOUCH WINDOW: the touch screen filling its window (whole scales from 3x), dimmed while the game stands still.
      int pw=1,ph=1;SDL_GetRendererOutputSize(pop.ren,&pw,&ph);
      SDL_SetRenderDrawColor(pop.ren,0,0,0,255);SDL_RenderClear(pop.ren);
      pop.at=ds_fit(0,0,pw,ph,256,192);
      SDL_UpdateTexture(pop.tex,nullptr,nds->framebuffer(1),256*4);
      SDL_Rect dst{pop.at.x,pop.at.y,pop.at.w,pop.at.h};SDL_RenderCopy(pop.ren,pop.tex,nullptr,&dst);
      if(showCompanion || paused || showQuick){SDL_SetRenderDrawBlendMode(pop.ren,SDL_BLENDMODE_BLEND);SDL_SetRenderDrawColor(pop.ren,0,0,0,150);SDL_RenderFillRect(pop.ren,nullptr);SDL_SetRenderDrawBlendMode(pop.ren,SDL_BLENDMODE_NONE);}
      else if(stylusShown){
        const int x=pop.at.x+(touchX*pop.at.w+pop.at.w/2)/256,y=pop.at.y+(touchY*pop.at.h+pop.at.h/2)/192;
        draw_stylus(pop.ren,x,y,std::max(6,pop.at.w/48),stylus.down);
      }else if(keys&(1u<<2)){
        const int x=pop.at.x+(touchX*pop.at.w+pop.at.w/2)/256,y=pop.at.y+(touchY*pop.at.h+pop.at.h/2)/192;
        SDL_SetRenderDrawColor(pop.ren,0,0,0,255);SDL_Rect outline{x-5,y-5,11,11};SDL_RenderDrawRect(pop.ren,&outline);
        SDL_SetRenderDrawColor(pop.ren,255,255,255,255);SDL_RenderDrawLine(pop.ren,x-4,y,x+4,y);SDL_RenderDrawLine(pop.ren,x,y-4,x,y+4);
      }
      if(shot && limit && frame==limit-1){
        std::string path=shot;size_t dot=path.rfind('.');path.insert(dot==std::string::npos?path.size():dot,"-touch");
        std::vector<uint32_t> pixels(size_t(pw)*ph);if(!SDL_RenderReadPixels(pop.ren,nullptr,SDL_PIXELFORMAT_ARGB8888,pixels.data(),pw*4))pd_png_write(path.c_str(),pw,ph,pixels.data());
      }
      SDL_RenderPresent(pop.ren);
    }
    frame++;
    if(!limit){double ms=1000.0*(SDL_GetPerformanceCounter()-tick)/SDL_GetPerformanceFrequency();if(ms<1000.0/nds->fps())SDL_Delay(unsigned(1000.0/nds->fps()-ms));}
  }
  nds->setButtons(0);nds->setTouch(0,0,false);
  pop.close();
  // Let an in-progress battery write finish before replacing the disk copy.
  // A bounded failure preserves the last completed save and its startup backup.
  if(!failed && nds->batteryDirty()){
    for(int i=0;i<300 && quiet<60;i++){
      nds->runFrame();
      if(nds->batteryWrites()!=lastWrites){lastWrites=nds->batteryWrites();quiet=0;}else quiet++;
    }
    if(quiet<60){std::fprintf(stderr,"DS: save never settled; preserving disk save\n");failed=true;}
  }
  if(!failed && nds->batteryDirty()){auto s=nds->battery();if(!s.empty() && !atomic_file(save,s.data(),s.size()))failed=true;}
  if(!failed && prefs.resume){
    std::vector<uint8_t> writer;err.clear();
    if(!nds->saveState(writer,err) || !atomic_file(resume,writer.data(),writer.size())){
      std::fprintf(stderr,"DS resume capture failed: %s\n",err.c_str());failed=true;
    }else std::fprintf(stderr,"DS resume captured at core frame %llu\n",(unsigned long long)nds->frameCount());
  }
  double seconds=double(SDL_GetPerformanceCounter()-started)/SDL_GetPerformanceFrequency();
  std::fprintf(stderr,"DS: %d host iterations in %.2fs, core frames %llu\n",frame,seconds,(unsigned long long)nds->frameCount());
  if(cardKit)uk_close(cardKit);
  pocket_shader_free();
  active=nullptr;return failed?1:0;
}
