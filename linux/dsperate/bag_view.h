#pragma once
#include "party_view.h"
struct DsBagPockets { int active; unsigned occupied; };
struct DsDexArt;
// art (may be null): the cart's DEX tables, for who in the party fits a TM / HM.
DsBagPockets ds_bag_view(pd_canvas*,const DsCompanion&,int pocket,int selected,bool details,int sort=0,int tabKey=-1,
                         const DsDexArt* art=nullptr);
