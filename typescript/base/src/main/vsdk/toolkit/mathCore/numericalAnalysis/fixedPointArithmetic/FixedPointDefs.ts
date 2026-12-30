/**
Port of the C++ `FixedPointDefs.h`.

Fixed point numbers of 32 bits, as 16.16 (16 bits of integer part and 16 of
fraction), as the Doom engine uses them. C++ has the same class
and `typedef int fixed_t`; in TypeScript a `fixed_t` is a `number` that holds a signed 32 bit integer.
*/
export class FixedPointDefs {
    public static readonly FRACBITS = 16;
    public static readonly FRACUNIT = 1 << FixedPointDefs.FRACBITS;
}
