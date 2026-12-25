// Phosphor model shared by the decay, deposit and compose shaders.
//
// Two images hold the state of the tube face (both rgba16f, one texel per
// window pixel):
//
// stored image (persistent, it is the phosphor):
//   r: energy still held by the fast component of the phosphor
//   g: energy held by the slow component (refresh display), or charge of
//      the storage target (direct view storage tube)
//   b: burn-in, 0 (new phosphor) .. 1 (exhausted)
//   a: long term average of the luminance shown, the dose that burns
//
// frame image (what the eye sees, sampled by the compose pass):
//   r: fast component luminance, low pass filtered with the persistence of
//      vision (energy per simulated second)
//   g: slow component energy at the end of the frame (same as stored.g)
//   b: burn-in (copy of stored.b)
//   a: unused
//
// Energies are in "peak exposure seconds" times the beam energy scale: a
// line written at the nominal speed and refreshed 60 times per second has a
// fast luminance close to 1.

#ifndef PHOSPHOR_GLSL
#define PHOSPHOR_GLSL

const uint PHOSPHOR_ERASE = 1u;
const uint PHOSPHOR_ERASE_BURN = 2u;
const uint PHOSPHOR_APPLY_BURN_DOSE = 4u;
const uint PHOSPHOR_ERASE_HISTORY = 8u;
const uint PHOSPHOR_STORAGE_MODE = 16u;

/**
Luminance of the slow component. On a refresh display it is the emission
rate of an exponential decay (energy / tau). On a storage tube the target
is bistable: once charged above the threshold it glows at a fixed level
(the flood guns keep it lit), so the charge is mapped through a saturating
curve.
@param scale 1 / tau (refresh) or the storage gain (storage)
*/
float slowLuminance(float energy, bool storageMode, float scale, float storeLevel)
{
    if (storageMode) {
        float charge = 1.0 - exp(-max(energy, 0.0) * scale);
        return storeLevel * smoothstep(0.25, 0.9, charge);
    }
    return max(energy, 0.0) * scale;
}

#endif
