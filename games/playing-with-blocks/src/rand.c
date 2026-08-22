/* *****************************************************************************
*  games/playing-with-blocks/src/rand.c                                       *
*  --------------------------------------------------------------------------- *
*  Port of the original src/rand.c. Upstream's LCG is declared with           *
*  `unsigned int` and takes its result modulo 2147483648 (2^31) - neither     *
*  survives unmodified on this platform: this dialect has no `unsigned` type  *
*  at all (every int is a plain signed 32-bit word), and the literal          *
*  2147483648 itself is one past INT_MAX so it isn't a valid int literal      *
*  here either.                                                               *
*                                                                              *
*  Fix: `% 2147483648` on an unsigned 32-bit value keeps exactly the low 31   *
*  bits (2^31 is a power of two) - identical, bit-for-bit, to masking with    *
*  0x7FFFFFFF (clearing just the sign bit). The multiply-and-add step itself  *
*  only needs plain 32-bit wraparound, which this platform's `imul`/`iadd`    *
*  opcodes already do the same way regardless of whether the bit pattern is   *
*  read as signed or unsigned - so the whole LCG is bit-identical to          *
*  upstream's, just spelled with a mask instead of a modulus and `int`        *
*  instead of `unsigned int`. The reproducible-seed feature (Options screen's *
*  Seed field, and the Replay button re-using the exact seed from a previous  *
*  game) only needs this generator to be deterministic and self-consistent    *
*  ON THIS PLATFORM - it does not need to reproduce the real Playdate         *
*  version's exact sequence bit-for-bit against another platform, so this     *
*  substitution doesn't lose anything the game actually needs.                *
*                                                                              *
*  `static` (upstream's `seed` global) is dropped - unsupported here, see     *
*  VIRCON32_C_DIALECT.md. This file is the only one that ever touches         *
*  `seed`, so no rename was needed to avoid a collision.                      *
***************************************************************************** */

int seed = 1;

void rand_seed( int s )
{
    seed = s;
}

int rand_next( void )
{
    seed = ( 1103515245 * seed ) + 12345;
    seed = seed & 0x7FFFFFFF;

    return seed;
}
