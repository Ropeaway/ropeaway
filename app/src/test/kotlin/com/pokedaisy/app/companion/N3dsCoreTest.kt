package com.pokedaisy.app.companion

import org.junit.Assert.assertEquals
import org.junit.Assert.assertNotEquals
import org.junit.Test

/** 3DS CORE: Azahar by default; AZAHAR RF run only where it can (an Adreno GPU, the build has it); a state each. */
class N3dsCoreTest {
    @Test fun azaharIsTheDefault() {
        assertEquals(N3dsCore.AZAHAR, N3dsCore.of(0))
        assertEquals(N3dsCore.AZAHAR, N3dsCore.of(7))
        assertEquals(N3dsCore.AZAHAR_RF, N3dsCore.of(1))
    }

    @Test fun rfRunsOnlyWhereItCan() {
        assertEquals(N3dsCore.AZAHAR, N3dsCore.AZAHAR_RF.runs(rf = false))
        assertEquals(N3dsCore.AZAHAR_RF, N3dsCore.AZAHAR_RF.runs(rf = true))
        assertEquals(N3dsCore.AZAHAR, N3dsCore.AZAHAR.runs(rf = true))
    }

    @Test fun eachCoreKeepsItsOwnState() {
        assertEquals("Game.state", N3dsCore.AZAHAR.stateName("Game")) // as before there were two
        assertNotEquals(N3dsCore.AZAHAR.stateName("Game"), N3dsCore.AZAHAR_RF.stateName("Game"))
    }
}
