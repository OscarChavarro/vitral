//= References:                                                             =
//= [HART1996a] Hart, John C. "Sphere Tracing: A Geometric Method for the   =
//=     Antialiased Ray Tracing of Implicit Surfaces", The Visual           =
//=     Computer 12, 1996.                                                  =
//=     PDF: doc/references/[HART1996a]_*.pdf                               =

#ifndef __SIGNED_DISTANCE_QUALITY__
#define __SIGNED_DISTANCE_QUALITY__

/**
What `Geometry::signedDistance` gives:
- `Unsupported`: nothing; the geometry can not be raymarched.
- `Bound`: a value whose magnitude never exceeds the distance to the surface:
  the "signed distance bound" of [HART1996a], definition 2.
- `Exact`: the Euclidean distance to the surface, but for rounding.
*/
enum class SignedDistanceQuality { Unsupported, Bound, Exact };

#endif
