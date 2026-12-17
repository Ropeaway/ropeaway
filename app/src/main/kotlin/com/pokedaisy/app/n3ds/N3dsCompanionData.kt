package com.pokedaisy.app.n3ds

import com.pokedaisy.app.companion.N3dsCompanion

/**
 * The 3DS companion panel's view ([N3dsCompanion.View]) from what [N3dsGen6] read: the party named from the cart (a
 * nickname, else its species' name, else its number), the bag's items by name ("#id" when the cart's list doesn't
 * have it), the trainer and the place. Pure, so N3dsCompanionTest checks it.
 */
object N3dsCompanionData {
    fun view(
        title: String,
        known: Boolean,
        sample: N3dsGen6.Sample?,
        tables: N3dsGen6.Tables?,
        icons: Array<IntArray?>?,
        eggIcon: Int,
    ): N3dsCompanion.View {
        if (sample == null || !sample.valid) return N3dsCompanion.View(known = known, title = title)
        return N3dsCompanion.View(
            known = known,
            read = true,
            title = title,
            trainer = sample.trainer,
            place = tables?.place(sample.zone),
            party = sample.party.map { m ->
                N3dsCompanion.Mon(
                    name = m.nickname.ifEmpty { tables?.species(m.species) ?: "#${m.species}" },
                    level = m.level, hp = m.hp, maxHp = m.maxHp, egg = m.egg,
                    icon = icons?.getOrNull(if (m.egg) eggIcon else m.species),
                )
            },
            bag = sample.bag.map { N3dsCompanion.Item(tables?.item(it.id) ?: "#${it.id}", it.count, it.pocket) },
        )
    }
}
