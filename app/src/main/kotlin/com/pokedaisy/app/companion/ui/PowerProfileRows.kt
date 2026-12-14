package com.pokedaisy.app.companion.ui

import com.pokedaisy.app.companion.NewFeatures
import com.pokedaisy.app.companion.PowerField
import com.pokedaisy.app.companion.PowerProfile
import com.pokedaisy.app.companion.PowerProfiles
import com.pokedaisy.app.companion.PowerSetting
import com.pokedaisy.app.companion.PowerValues
import com.pokedaisy.app.companion.i18n.tk
import com.pokedaisy.app.companion.i18n.tr

/*
 * POWER PROFILES' rows ([com.pokedaisy.app.companion.PowerProfiles]), on both screens' SETTINGS (the companion's and
 * the top screen's), with the desktop's words: APP's POWER PROFILE and EDIT PROFILES, and EDIT PROFILES' page.
 */

/** APP > POWER PROFILE (AUTO says what it picked: "AUTO, ON BATTERY") and EDIT PROFILES under it. [pick] opens
 * POWER PROFILE's pick-list ([powerSettingLabels], [powerSettingDetail]); [edit] opens EDIT PROFILES. */
fun powerProfileRows(setting: PowerSetting, active: PowerProfile, pick: () -> Unit, edit: () -> Unit): List<SettingRow> = listOf(
    SettingRow(
        tk("POWER PROFILE"), PowerProfiles.settingLabel(setting, active),
        labelBadge = NewFeatures.badge(NewFeatures.POWER_PROFILES),
    ) { pick() },
    SettingRow(tk("EDIT PROFILES"), null, opensPage = true) { edit() },
)

/** POWER PROFILE's choices, AUTO first. */
fun powerSettingLabels(): List<String> = PowerSetting.entries.map { it.label }

/** The line under a choice in POWER PROFILE's pick-list ("LASTS LONGER, ALWAYS"). */
fun powerSettingDetail(label: String): String? = PowerSetting.entries.firstOrNull { it.label == label }?.detail

/** The choice a pick-list label stands for. */
fun powerSettingOf(label: String): PowerSetting? = PowerSetting.entries.firstOrNull { it.label == label }

/**
 * EDIT PROFILES: a group a profile (PLUGGED, BATTERY, DOCKED), its four rows (FF LIMIT, DS RESOLUTION LIMIT, SHADERS,
 * REDRAW) each stepping to its next choice when picked; then ALL PROFILES with RESET TO DEFAULT and IN USE NOW.
 */
fun editProfilesRows(
    values: (PowerProfile) -> PowerValues,
    set: (PowerProfile, PowerValues) -> Unit,
    active: PowerProfile,
): List<SettingRow> =
    PowerProfile.entries.flatMap { p ->
        listOf(groupTitle(p.label)) + PowerField.entries.map { f ->
            SettingRow(f.label, PowerProfiles.valueLabel(values(p), f)) { set(p, PowerProfiles.step(values(p), f)) }
        }
    } + listOf(
        groupTitle(tk("ALL PROFILES")),
        SettingRow(tk("RESET TO DEFAULT"), null) { PowerProfile.entries.forEach { set(it, PowerProfiles.defaults(it)) } },
        // Shown, not picked: the profile AUTO (or the player) has in use right now.
        SettingRow(tk("IN USE NOW"), active.label, enabled = false) {},
    )

/** DS RESOLUTION's value, saying when POWER PROFILE's DS RESOLUTION LIMIT holds it lower ("8x (2x, POWER PROFILE)"),
 * as on the desktop. */
fun dsResolutionHeldLabel(scale: Int, held: Int?): String =
    if (held == null || held >= scale) dsResolutionLabel(scale)
    else "${tr(dsResolutionLabel(scale))} (${tr(dsResolutionLabel(held))}, ${tr("POWER PROFILE")})"
