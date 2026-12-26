#ifndef GAME_FABS_H
#define GAME_FABS_H

// Absolute value of a float, as a small inline around the fabs instruction.
// USER-APPROVED EXCEPTION (2026-12-26), like FastSqrt and VecNormalize: only in a unit that then fully matches.
// Reconstruction: that the original had this inline is inferred from the generated code, not seen directly. With the
// compiler's own __fabsf, or the library form (float)__fabs((double)x), 16 functions that match with it do not match
// (fn_801C7D78, LinkNodeCheck, SwarmUpdate, users of VecNormalize, ...).
inline float FAbs(register float x) {
    register float r;
    asm { fabs r, x }
    return r;
}

#endif
