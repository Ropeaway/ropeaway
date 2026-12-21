// GPL-3.0. DS adapters hosted inside the portable PokéDaisy companion shell.
#pragma once
#include "companion.h"
#include "map_view.h"
#include "dex_view.h"
#include <string>
extern "C" {
#include "pd_settings.h"
}
struct pd_pmd_state;
struct pd_achievements;
struct DsCompanionUi {
  enum Row { Layout, Battles, Hud, CompanionButton, ScreenButton, PenSpeed, QuickStyle, Reset, BattleStrip, HudMinimal, HudBalls, HudRepel, HudMap, DarkMode, AutoRun, TabBar, MoreTabs, HudButton, Rows };
  pd_settings settings{};
  pd_ui frame{}, options{};
  pd_snapshot battle{};
  unsigned displayRevision=0;
  int layout=0, autoBattles=1, companionButton=0, screenButton=1, penSpeed=1;
  bool battleStrip=true,hudMinimal=false,darkMode=false,autoRun=false;
  int selected=0,page=0,scroll=0,pocket=0,filter=0,mapX=0,mapY=0;
  int learnRow=0, learnLast=0;
  bool summary=false,details=false;
  int bagTabKey=-1; // the D-pad cursor on the bag's pocket tab bar: that tab's pocket id; -1 = on the list
  unsigned bagPockets=1;
  int dexEntry=0,dexRow=0,dexFilterFocus=-1;
  int placeRow=-1,mapAction=-1;
  int guideLoadedPage=-1,guideMap=-1;
  std::vector<GuideRow> guideRows;
  std::vector<DsMapPlace> mapPlaces;
  DsDexArt dexArt;
  int dexMode=-1,dexCachedSpecies=0,dexDetailRow=0;
  DsDexSection dexSection=DsDexSection::Info;
  std::vector<DsDexEvolution> dexEvolutions;
  std::vector<DsGuideSpot> dexSpots;
  bool dexSpotsReady=false;
  DsDexPage dexPage;
  int setting=0,picker=-1,choice=0;
  std::string path,error;
  // A host with its own settings (the desktop app) lists them here (hostInfo rows of facts first); SETTINGS then
  // shows these rows, hostSelected marks one, and the host handles their input.
  const pd_option_row* hostRows=nullptr;
  const char* hostTitle="SETTINGS"; // the page hostRows fill: SETTINGS, or a page of it (CHEATS)
  int hostRowCount=0,hostInfo=0,hostSelected=0;
  // Set for good by a host that always fills SETTINGS (hostRows is only there while it draws): SETTINGS' input is
  // then the host's too, so A never opens this shell's own pickers under the host's rows.
  bool hostSettings=false;
  // BAG USE of a healing item: the host reads and writes the game, between frames with the field free (null: no USE).
  struct ItemUse {
    void* ctx=nullptr;
    DsHealTargets (*targets)(void*,int item)=nullptr;
    DsHealResult (*use)(void*,int item,int slot,uint32_t pid,int move)=nullptr;
  } itemUse;
  std::string notice; // what the last USE did, over the bottom of the companion until the next press
  void init(const std::string& directory,int legacyLayout=0,bool legacyHud=false);
  void set_game(DsGame game,bool soulSilverVersion=false);
  // Mystery Dungeon: Explorers (the desktop's DS companion): the host's read stands in for the Pokémon tabs, TEAM,
  // DUNGEON, ITEMS and JOBS drawn as for Red Rescue Team (pd_ui_pmd.c). nullptr: not that game.
  void set_pmd(const pd_pmd_state* state,const char* title);
  // RetroAchievements (the desktop): the host's view of the set (ra_sync), which adds the CHEEVOS tab; nullptr: none.
  void set_achievements(pd_achievements* achievements);
  bool achievementsNew=false; // CHEEVOS' tile under MORE wears NEW
  bool save();
  void update_battle();
  void draw(pd_canvas*,const DsCompanion&,bool,const DsMapArt&,const std::vector<std::vector<uint32_t>>&);
  bool control(unsigned pressed); // true closes the companion
  unsigned companion_id() const;
  int hud_id() const;
  int screen_id() const;
  int pen_step() const;
  const char* title() const {return presentation.title;}  // the game's name (nullptr: none set)
private:
  pd_game presentation{};
  pd_battle_source battleSource{};
  const DsCompanion* snapshot=nullptr;
  const DsMapArt* art=nullptr;
  const std::vector<std::vector<uint32_t>>* icons=nullptr;
  bool supported=false;
  const pd_pmd_state* pmd=nullptr;
  bool soulSilver=false;
  DsGame game=DsGame::Platinum;
  const std::vector<int>* dex_order() const;
  void defaults();
  void add_achievements();
  // BAG USE: the item open (0: none), its party list's row, the move list's slot and row, APPLY TO ALL's question.
  int bagShown=0,useItem=0,useRow=0,useMoveSlot=-1,useMoveRow=0,useAsk=-1;
  DsHealTargets useTargets;
  bool useAll[6]{};
  int useAllCount=0;
  std::vector<std::pair<int,int>> benefits; // each healing item in the bag: how many it helps
  uint64_t benefitKey=0;
  void refresh_benefits();
  void draw_use(pd_canvas*);
  bool control_use(unsigned pressed);
  void use_on(int slot,int move);
  void use_on_all();
public:
  int benefit(int item) const;
private:
  void draw_body(pd_ui*,pd_canvas*);
  void draw_settings(pd_canvas*);
  int value(int row) const;
  void apply(int row,int value);
};
