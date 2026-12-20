package com.pokedaisy.app

/** Stand-in for GameWorks (it reads the ROM's tables): nothing found. */
object GameWorks {
    fun of(rom: java.io.File, crc: String, title: String?): List<String> = emptyList()
}
