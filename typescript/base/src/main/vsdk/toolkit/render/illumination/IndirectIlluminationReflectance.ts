/**
Material coefficient that scatters the irradiance of an
`IndirectIlluminationProvider` toward the viewer.
*/
export enum IndirectIlluminationReflectance {
    /**
    The RGB ambient coefficient of `SimpleMaterial`, a parameter of the
    classical (heuristic) illumination model only.
    */
    AMBIENT_COEFFICIENT = 0,

    /**
    The diffuse reflectance of the material, modulated by its texture: the
    outgoing diffuse radiosity of a Lambertian surface is the reflectance
    times the irradiance, so the radiance is that over pi.
    */
    DIFFUSE_REFLECTANCE = 1,
}
