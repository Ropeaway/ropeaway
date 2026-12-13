package com.pokedaisy.app.companion.data

import java.math.BigInteger
import java.security.MessageDigest

/**
 * Ed25519 signature checks (RFC 8032, section 5.1.7), for DATA PACKS ([DataPacks]): the app takes a pack only when its
 * signature checks out against the key it was built with. Verify only, in plain BigInteger arithmetic after the RFC's
 * own reference code (Android 8 has no Ed25519 of its own); one check per downloaded pack, so speed doesn't matter.
 * The desktop host's twin is 3ds/core/pd_ed25519.c.
 */
object Ed25519 {
    private val TWO: BigInteger = BigInteger.valueOf(2) // BigInteger.TWO is API 33
    private val P: BigInteger = BigInteger.ONE.shiftLeft(255).subtract(BigInteger.valueOf(19))
    private val L: BigInteger = BigInteger.ONE.shiftLeft(252).add(BigInteger("27742317777372353535851937790883648493"))
    private val D: BigInteger = BigInteger.valueOf(-121665).multiply(inv(BigInteger.valueOf(121666))).mod(P)
    private val SQRT_M1: BigInteger = TWO.modPow(P.subtract(BigInteger.ONE).shiftRight(2), P)
    private val G: Array<BigInteger> = run {
        val y = BigInteger.valueOf(4).multiply(inv(BigInteger.valueOf(5))).mod(P)
        val x = recoverX(y, 0)!!
        arrayOf(x, y, BigInteger.ONE, x.multiply(y).mod(P))
    }

    private fun inv(x: BigInteger): BigInteger = x.modPow(P.subtract(TWO), P)

    private fun recoverX(y: BigInteger, sign: Int): BigInteger? {
        if (y >= P) return null
        val x2 = y.multiply(y).subtract(BigInteger.ONE).multiply(inv(D.multiply(y).multiply(y).add(BigInteger.ONE))).mod(P)
        if (x2.signum() == 0) return if (sign != 0) null else BigInteger.ZERO
        var x = x2.modPow(P.add(BigInteger.valueOf(3)).shiftRight(3), P)
        if (x.multiply(x).subtract(x2).mod(P).signum() != 0) x = x.multiply(SQRT_M1).mod(P)
        if (x.multiply(x).subtract(x2).mod(P).signum() != 0) return null
        if (x.testBit(0) != (sign == 1)) x = P.subtract(x)
        return x
    }

    // Points in extended coordinates (X, Y, Z, T).
    private fun add(p: Array<BigInteger>, q: Array<BigInteger>): Array<BigInteger> {
        val a = p[1].subtract(p[0]).multiply(q[1].subtract(q[0])).mod(P)
        val b = p[1].add(p[0]).multiply(q[1].add(q[0])).mod(P)
        val c = TWO.multiply(p[3]).multiply(q[3]).multiply(D).mod(P)
        val d = TWO.multiply(p[2]).multiply(q[2]).mod(P)
        val e = b.subtract(a)
        val f = d.subtract(c)
        val g = d.add(c)
        val h = b.add(a)
        return arrayOf(e.multiply(f).mod(P), g.multiply(h).mod(P), f.multiply(g).mod(P), e.multiply(h).mod(P))
    }

    private fun mul(s: BigInteger, p: Array<BigInteger>): Array<BigInteger> {
        var q = arrayOf(BigInteger.ZERO, BigInteger.ONE, BigInteger.ONE, BigInteger.ZERO)
        var r = p
        var k = s
        while (k.signum() > 0) {
            if (k.testBit(0)) q = add(q, r)
            r = add(r, r)
            k = k.shiftRight(1)
        }
        return q
    }

    private fun same(p: Array<BigInteger>, q: Array<BigInteger>): Boolean =
        p[0].multiply(q[2]).subtract(q[0].multiply(p[2])).mod(P).signum() == 0 &&
            p[1].multiply(q[2]).subtract(q[1].multiply(p[2])).mod(P).signum() == 0

    private fun le(b: ByteArray, from: Int, len: Int): BigInteger {
        val be = ByteArray(len) { b[from + len - 1 - it] }
        return BigInteger(1, be)
    }

    private fun decompress(b: ByteArray, from: Int): Array<BigInteger>? {
        val raw = le(b, from, 32)
        val sign = if (raw.testBit(255)) 1 else 0
        val y = raw.clearBit(255)
        val x = recoverX(y, sign) ?: return null
        return arrayOf(x, y, BigInteger.ONE, x.multiply(y).mod(P))
    }

    /** Whether [sig] (64 bytes) is [publicKey]'s (32 bytes) signature of [msg]. A non-canonical S fails, as in RFC 8032. */
    fun verify(sig: ByteArray, msg: ByteArray, publicKey: ByteArray): Boolean {
        if (sig.size != 64 || publicKey.size != 32) return false
        val a = decompress(publicKey, 0) ?: return false
        val r = decompress(sig, 0) ?: return false
        val s = le(sig, 32, 32)
        if (s >= L) return false
        val sha = MessageDigest.getInstance("SHA-512")
        sha.update(sig, 0, 32)
        sha.update(publicKey)
        sha.update(msg)
        val digest = sha.digest()
        val h = le(digest, 0, 64).mod(L)
        return same(mul(s, G), add(r, mul(h, a)))
    }
}
