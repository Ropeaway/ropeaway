// The desktop DS companion's CHEEVOS tab (companion_ui.cpp's set_achievements): under MORE only with the host's
// RetroAchievements, the shared ACHIEVEMENTS page drawn in the DS frame, and the controller on it (the D-pad scrolls
// and moves over the buttons, A presses, B steps back). PD_DS_CHEEVOS_SHOTS=<dir> writes what it draws as PNGs.
#include "companion_ui.h"
#include "retro_pad.h"
extern "C" {
#include "pd_achievements.h"
#include "pd_new.h"
#include "pd_png.h"
int ds_test_hit_filter(void);
int ds_test_hit_boards(void);
bool ds_test_cheevos_in_more(const struct pd_ui* ui);
}
#include <cassert>
#include <filesystem>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <unistd.h>
#include <vector>

static pd_achievements ach; // big: kept off the stack
static void press(DsCompanionUi& ui,unsigned id){assert(!ui.control(1u<<id));}
static int hit(const pd_ui& ui,int id){for(int i=0;i<ui.hitCount;i++)if(ui.hits[i].id==id)return i;return -1;}
static bool in_more(DsCompanionUi& ui){return ds_test_cheevos_in_more(&ui.frame);}
static const int HIT_ACH_FILTER=ds_test_hit_filter(),HIT_ACH_BOARDS=ds_test_hit_boards();
int main(){
  std::string tmp=(std::filesystem::temp_directory_path()/("pdds-cheevos-"+std::to_string((long)getpid()))).string();
  std::filesystem::create_directories(tmp);const char* dir=tmp.c_str();
  DsCompanionUi ui;ui.init(dir);ui.set_game(DsGame::Platinum);
  std::vector<uint32_t> px(341*256);pd_canvas c;pd_canvas_init(&c,341,256,px.data());
  DsCompanion s;s.valid=true;
  const char* shots=std::getenv("PD_DS_CHEEVOS_SHOTS");
  auto draw=[&](const char* name){
    ui.draw(&c,s,true,{},{});
    if(shots && *shots)pd_png_write((std::string(shots)+"/"+name+".png").c_str(),c.w,c.h,c.px);
  };
  // Without the host's RetroAchievements: no CHEEVOS anywhere.
  draw("party");
  assert(!(ui.frame.availableTabs&(1u<<PD_TAB_ACHIEVEMENTS)) && !in_more(ui));
  // With them: under MORE (its NEW tag while it's new), and a new game keeps it.
  std::memset(&ach,0,sizeof ach);
  ui.set_achievements(&ach);ui.achievementsNew=true;
  assert(ui.frame.availableTabs&(1u<<PD_TAB_ACHIEVEMENTS));
  ui.set_game(DsGame::Johto);
  assert(ui.frame.availableTabs&(1u<<PD_TAB_ACHIEVEMENTS));
  ui.frame.overlay=PD_OVERLAY_MORE;draw("more");
  assert(in_more(ui));
  ui.frame.overlay=PD_OVERLAY_NONE;
  // Signed out: the page says so, in the DS frame (not the DS tabs' own content).
  ui.frame.tab=PD_TAB_ACHIEVEMENTS;ach.state=PD_ACH_SIGNED_OUT;draw("signed-out");
  assert(hit(ui.frame,HIT_ACH_FILTER)<0);
  // A set: FILTER and LEADERBOARDS on top.
  ach.state=PD_ACH_READY;std::snprintf(ach.user,sizeof ach.user,"PLAYERONE");
  std::snprintf(ach.sections[0],sizeof ach.sections[0],"LOCKED");ach.sectionCount=1;
  for(int i=0;i<12;i++){
    pd_ach& a=ach.list[ach.count++];a.id=1000+i;a.points=5;a.section=0;a.unlocked=i<4;
    std::snprintf(a.title,sizeof a.title,"ACHIEVEMENT %d",i+1);std::snprintf(a.desc,sizeof a.desc,"Do thing number %d.",i+1);
  }
  ach.boardCount=1;ach.boards[0].id=77;std::snprintf(ach.boards[0].title,sizeof ach.boards[0].title,"FASTEST TIME");
  draw("list");
  assert(hit(ui.frame,HIT_ACH_FILTER)>=0 && hit(ui.frame,HIT_ACH_BOARDS)>=0);
  // DOWN scrolls the list, UP back to the top.
  press(ui,RETRO_DEVICE_ID_JOYPAD_DOWN);assert(ui.frame.achScroll>0);
  press(ui,RETRO_DEVICE_ID_JOYPAD_UP);assert(ui.frame.achScroll==0);
  // The cursor onto FILTER, A opens it, DOWN picks LOCKED ONLY, A closes it.
  draw("list");
  for(int i=0;i<4 && ui.frame.focusId!=HIT_ACH_FILTER;i++){press(ui,RETRO_DEVICE_ID_JOYPAD_LEFT);draw("list");}
  assert(ui.frame.focusId==HIT_ACH_FILTER);
  press(ui,RETRO_DEVICE_ID_JOYPAD_A);assert(ui.frame.overlay==PD_OVERLAY_ACH_FILTER);
  draw("filter");
  press(ui,RETRO_DEVICE_ID_JOYPAD_DOWN);assert(ui.frame.achFilter==1);
  press(ui,RETRO_DEVICE_ID_JOYPAD_A);assert(ui.frame.overlay==PD_OVERLAY_NONE);
  // LEADERBOARDS, then B back to the list, then B back to MORE, where it was opened from.
  draw("locked");
  for(int i=0;i<4 && ui.frame.focusId!=HIT_ACH_BOARDS;i++){press(ui,RETRO_DEVICE_ID_JOYPAD_RIGHT);draw("locked");}
  assert(ui.frame.focusId==HIT_ACH_BOARDS);
  press(ui,RETRO_DEVICE_ID_JOYPAD_A);assert(ui.frame.achPage>0);
  draw("boards");
  press(ui,RETRO_DEVICE_ID_JOYPAD_B);assert(ui.frame.achPage==0);
  press(ui,RETRO_DEVICE_ID_JOYPAD_B);assert(ui.frame.overlay==PD_OVERLAY_MORE);
  ui.frame.overlay=PD_OVERLAY_NONE;
  // The host drops RetroAchievements (signed out of the build): the tab goes, PARTY takes its place.
  ui.set_achievements(nullptr);
  assert(!(ui.frame.availableTabs&(1u<<PD_TAB_ACHIEVEMENTS)) && ui.frame.tab==PD_TAB_PARTY);
  std::puts("ds cheevos ok");
  return 0;
}
