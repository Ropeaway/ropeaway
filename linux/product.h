/* GPL-3.0, see ../NOTICE. The desktop program's name as players see it, in one place, so a rename is one edit here
 * (window titles, menus, notices, --help, files it writes, its user agent).
 *
 * PRODUCT_CREDIT is not branding: it is the attribution NOTICE's additional term (GPL-3.0 section 7(b)) requires
 * wherever the program shows credits or an About screen. It stays word for word whatever PRODUCT_NAME becomes.
 *
 * Left out on purpose: the updater's file names (pokedaisy*.zip, PokeDaisy.exe, the staging folder) and the release
 * repos it asks (updater.c / updater.h). Installed copies look for exactly those, so they change only with a bridge
 * release. */
#ifndef POCKET_PRODUCT_H
#define POCKET_PRODUCT_H

#define PRODUCT_NAME "Ropeaway"
#define PRODUCT_NAME_W L"Ropeaway" /* the same, for WinHTTP */
#define PRODUCT_NAME_CAPS "ROPEAWAY" /* the same, as the pixel titles spell it */

#define PRODUCT_CREDIT "Based on PokeDaisy by Lidor Itzhari"
#define PRODUCT_CREDIT_URL "https://pokedaisy.com"

/* ABOUT reads as credits: who Ropeaway credits for what, what is its own, the notices GPL-3.0 section 0 asks of a
 * program with menus (its copyright, that there is no warranty, where the licenses are), where the source is, and
 * last the 7(b) attribution above, word for word in capitals, as a small notice (about_attribution in main.c). */
#define PRODUCT_CREDIT_TO                                                                                               \
  "Credit to Lidor Itzhari and PokeDaisy's contributors for the companion and the game data, and to the mGBA, "      \
  "melonDS and Azahar teams for the emulators."
#define PRODUCT_OWN_WORK "The Windows and Linux program, its 3DS and fan-game support and its looks are Ropeaway's own work."
#define PRODUCT_NOTICES                                                                                                 \
  "Copyright (C) 2026 the Ropeaway contributors.\n"                                                                    \
  "Free software under the GNU GPL v3, with NO WARRANTY.\n"                                                            \
  "Every credit and license: CREDITS.md, NOTICE and the licenses folder.\n"                                           \
  "Source: github.com/otherwurld/ropeaway"
/* The same, short enough for the older looks' pixel ABOUT card (320 x 240 at the least). */
#define PRODUCT_CREDIT_TO_SHORT "Credit to Lidor Itzhari (PokeDaisy), mGBA and melonDS."
#define PRODUCT_NOTICES_SHORT                                                                                           \
  "(C) 2026 the Ropeaway contributors. GNU GPL v3, NO WARRANTY.\n"                                                     \
  "Licenses: NOTICE. Source: github.com/otherwurld/ropeaway"

#endif
