// SPDX-License-Identifier: GPL-3.0-or-later
// LANGUAGE (pd_tr.c, pd_tr_gen.c): the menus' words in the app's languages on the desktop host. The table's order,
// what AUTO picks (the game's language, else the system's), that nothing leaves English until a host turns LANGUAGE on,
// and the setting's trip through the settings file.
#include "pd_settings.h"
#include "pd_font.h"
#include "pd_tr.h"
#include "pd_ui.h"
#include "dsperate/ds_language.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    // The table is sorted (pd_tr's lookup is a binary search) and every key has its English.
    assert(pd_tr_table_count > 600);
    for (int i = 0; i < pd_tr_table_count; i++) {
        assert(pd_tr_table[i].key && pd_tr_table[i].text[PD_LANG_EN]);
        if (i) assert(strcmp(pd_tr_table[i - 1].key, pd_tr_table[i].key) < 0);
    }

    // A host without LANGUAGE (the 3DS, libretro) stays in English whatever the setting says.
    pd_tr_apply(PD_LANG_DE, 'D');
    assert(pd_tr_language() == PD_LANG_EN);
    assert(!strcmp(pd_tr("SETTINGS"), "SETTINGS"));

    // The desktop turns it on, with the system in French.
    pd_tr_set_system(PD_LANG_FR);
    pd_tr_apply(PD_LANG_AUTO, 0); // AUTO, no game: the system's
    assert(pd_tr_language() == PD_LANG_FR);
    assert(!strcmp(pd_tr("SETTINGS"), "OPTIONS"));
    char label[40];
    assert(!strcmp(pd_lang_label(PD_LANG_AUTO, label, sizeof label), "AUTO (FRANÇAIS)"));
    pd_tr_apply(PD_LANG_AUTO, 'D'); // a German cart: German
    assert(pd_tr_language() == PD_LANG_DE);
    assert(!strcmp(pd_tr("SETTINGS"), "EINSTELLUNGEN"));
    pd_tr_apply(PD_LANG_AUTO, 'E'); // an English cart: English
    assert(pd_tr_language() == PD_LANG_EN);
    pd_tr_apply(PD_LANG_IT, 'D'); // a picked language beats the cart's
    assert(pd_tr_language() == PD_LANG_IT);
    assert(!strcmp(pd_tr("SETTINGS"), "OPZIONI"));

    // No cart is in Portuguese, so a Portuguese system wins over an English cart.
    pd_tr_set_system(PD_LANG_BR);
    pd_tr_apply(PD_LANG_AUTO, 'E');
    assert(pd_tr_language() == PD_LANG_BR);
    pd_tr_apply(PD_LANG_AUTO, 'S');
    assert(pd_tr_language() == PD_LANG_ES);

    // Japanese and Korean: a Japanese or Korean cart picks its language, and every letter of theirs has a glyph.
    pd_tr_set_system(PD_LANG_EN);
    pd_tr_apply(PD_LANG_AUTO, 'J');
    assert(pd_tr_language() == PD_LANG_JA);
    pd_tr_apply(PD_LANG_AUTO, 'K');
    assert(pd_tr_language() == PD_LANG_KO);
    assert(strcmp(pd_tr_in(PD_LANG_JA, "CLOSE GAME"), "CLOSE GAME") && strcmp(pd_tr_in(PD_LANG_KO, "CLOSE GAME"), "CLOSE GAME"));
    for (int lang = PD_LANG_JA; lang <= PD_LANG_KO; lang++) {
        for (int i = 0; i < pd_tr_table_count; i++) {
            const char* t = pd_tr_table[i].text[lang];
            for (const unsigned char* p = (const unsigned char*)(t ? t : ""); *p;) {
                uint32_t cp = *p++;
                int more = cp >= 0xF0 ? 3 : cp >= 0xE0 ? 2 : cp >= 0xC0 ? 1 : 0;
                cp &= more == 3 ? 0x07 : more == 2 ? 0x0F : more == 1 ? 0x1F : 0x7F;
                while (more-- > 0 && *p) cp = cp << 6 | (*p++ & 0x3F);
                assert(cp == '?' || pd_font_glyph(cp) != pd_font_glyph('?'));
            }
        }
    }
    assert(!strcmp(pd_lang_name(PD_LANG_JA), "日本語") && !strcmp(pd_lang_code(PD_LANG_KO), "KO"));
    pd_tr_apply(PD_LANG_EN, 0);

    // Text the table hasn't got comes back as it is, and {0} takes its argument.
    const char* odd = "NOT A MENU WORD";
    assert(pd_tr(odd) == odd);
    char buf[32];
    assert(!strcmp(pd_trf(buf, sizeof buf, "{0} LEFT TO GO", "3", NULL, NULL, NULL), "3 LEFT TO GO"));
    assert(!strcmp(pd_trf(buf, 6, "{0} LEFT TO GO", "3", NULL, NULL, NULL), "3 LEF"));

    // The language names and codes, and back.
    for (int i = 0; i < PD_LANGS; i++) assert(pd_lang_of_code(pd_lang_code(i)) == i);
    assert(pd_lang_of_code("AUTO") == PD_LANG_AUTO && pd_lang_of_code("XX") == PD_LANG_AUTO);
    assert(!strcmp(pd_lang_name(PD_LANG_DE), "DEUTSCH"));

    // The setting: AUTO to begin with, and kept in the settings file.
    struct pd_settings s;
    pd_settings_defaults(&s);
    assert(s.language == PD_LANG_AUTO);
    const char* path = "linux-language-test.cfg";
    s.language = PD_LANG_PT;
    assert(pd_settings_save(&s, path));
    struct pd_settings back;
    pd_settings_defaults(&back);
    assert(pd_settings_load(&back, path));
    assert(back.language == PD_LANG_PT);
    s.language = PD_LANG_AUTO;
    assert(pd_settings_save(&s, path));
    back.language = PD_LANG_DE;
    assert(pd_settings_load(&back, path));
    assert(back.language == PD_LANG_AUTO);
    remove(path);

    // The DS console's language (ds_language.h): a one-language cart its own, a European one the menus', else English.
    assert(ds_firmware_language("CPUF", PD_LANG_EN) == 2); // a French cart (Platinum), whatever the menus say
    assert(ds_firmware_language("ADAD", PD_LANG_FR) == 3); // a German one (Diamond)
    assert(ds_firmware_language("ADAJ", PD_LANG_EN) == 0); // Japanese
    assert(ds_firmware_language("YFTP", PD_LANG_FR) == 2);  // Mystery Dungeon (Europe) on French menus
    assert(ds_firmware_language("YFTP", PD_LANG_DE) == 3);
    assert(ds_firmware_language("YFTP", PD_LANG_EN) == -1); // English: the firmware's own
    assert(ds_firmware_language("YFTP", PD_LANG_BR) == -1); // no Portuguese on a DS
    assert(ds_firmware_language("IPGE", PD_LANG_FR) == -1); // a US cart has English only

    puts("language ok");
    return 0;
}
