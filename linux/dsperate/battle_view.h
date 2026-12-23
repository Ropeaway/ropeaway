// GPL-3.0. Screen policy only; the game owns all battle menus and actions.
#pragma once
struct DsScreenView { bool bottom=false; };
inline DsScreenView ds_battle_view(int mode,bool battle,bool selecting,bool normalBottom,int overrideScreen=-1){
  if(!mode || !battle)return {normalBottom};
  if(overrideScreen>=0)return {overrideScreen==1};
  return {selecting};
}
