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

/* What ABOUT shows under the credit: what is Ropeaway's own, then the notices GPL-3.0 section 0 asks of a program
 * with menus (its copyright, that there is no warranty, where the licenses are) and where the source is. */
#define PRODUCT_OWN_WORK "The Windows and Linux program, its 3DS and fan-game support and its looks are Ropeaway's own work."
#define PRODUCT_NOTICES                                                                                                 \
  "Copyright (C) 2026 the Ropeaway contributors.\n"                                                                    \
  "Free software under the GNU GPL v3, with NO WARRANTY.\n"                                                            \
  "Uses mGBA, melonDS, Azahar, rcheevos, SDL2 and other open-source software: see NOTICE and the licenses folder.\n" \
  "Source: github.com/Ropeaway/ropeaway"
/* The same, short enough for the older looks' pixel ABOUT card (320 x 240 at the least). */
#define PRODUCT_NOTICES_SHORT                                                                                           \
  "Its desktop, 3DS and fan-game parts and its looks are Ropeaway's own work.\n"                                      \
  "Copyright (C) 2026 the Ropeaway contributors.\n"                                                                    \
  "GNU GPL v3, NO WARRANTY. Licenses: see NOTICE.\n"                                                                   \
  "Source: github.com/Ropeaway/ropeaway"

#endif
