// The shared UI's inner ids for test_cheevos.cpp (pd_ui_internal.h is C only).
#include "pd_ui.h"
#include "pd_ui_internal.h"
int ds_test_hit_filter(void) { return HIT_ACH_FILTER; }
int ds_test_hit_boards(void) { return HIT_ACH_BOARDS; }
// Whether MORE lists CHEEVOS.
bool ds_test_cheevos_in_more(const struct pd_ui* ui) {
    enum pd_tab more[UI_BAR_CHOICES];
    const int n = ui_more_tabs(ui, NULL, more);
    for (int i = 0; i < n; i++)
        if (more[i] == PD_TAB_ACHIEVEMENTS) return true;
    return false;
}
