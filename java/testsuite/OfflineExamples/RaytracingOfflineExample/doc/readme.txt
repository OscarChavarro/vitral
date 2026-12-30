===========================================================================

Notes about the raytracer of this example, written while it was adapted from
the raytracer of MIT:

  - The original project is an assignment of the computer graphics course of
    MIT. Its statement is in ./enunciado_MIT, and the listing of the raytracer
    of these notes, in ./codigo_imprimible.txt.
  - "MIT" is that raytracer, and "AQZ" the one of AQUYNZA, a library in C++
    whose ideas Vitral took. The class names in capital letters are the ones of
    the listing.
  - The example of today uses the classes of Vitral (package
    vsdk.toolkit.render.raytracing).

===========================================================================
WHAT BOTH RAYTRACERS SHARE

  - The basic classes (APLICACION, RAYTRACER_?, GEOMETRIA, ESFERA, LUZ,
    MATERIAL, RAYO and VECTOR) have a 1 to 1 correspondence.
  - There is a hierarchy of GEOMETRIAs.
  - The class "Vector" of Java is the same idea as the class ARREGLO of
    AQUYNZA: a vector that can grow, as a kind of LISTA, by increments that the
    user chooses.

===========================================================================
WHAT IS DIFFERENT

  - The sphere of MIT has the position of its center. In AQZ a sphere is always
    centered at the origin, and geometric transformations are applied to it.
  - The original class VECTOR of MIT has more overloaded versions of its
    operations than the one of AQZ. See in particular the use of
    VECTOR::producto_punto.
  - The original version of MIT does compute an IMAGEN, and writes it to a
    graphic context of Java inside an applet, in a thread other than the one of
    the raytracing.
  - The original version of MIT has no class CAMARA (it uses variables of
    APLICACION) and no class COLOR (it uses groups of variables of MATERIAL).
    Much of the work of a camera is in RAYTRACER_MIT. The class CAMARA of AQZ
    has a clear and useful role.
  - The background color is part of the model of the scene: it is the value used
    when the recursion of the raytracing gets to its limit of levels.
  - Part of the work of the raytracer is in the class RAYO in MIT. AQZ is
    clearer there.
  - In the version of MIT with a CAMARA, a _down is computed before the rays as
    well as an _up, to have the U coordinates (screen space) that grow
    downwards.
  - In MIT with a CAMARA, the previous computation makes each ray with fewer
    operations:
    . The direction of the ray is not normalized at the end, as in AQZ.
    . The vectors computed before are not _right and _up (or _down), but dx and
      dy (i.e. they already have the scale of the coordinates mi_x, mi_y).
  - MIT clamps the resulting color of the pixel to 1 in MATERIAL::Shade, and AQZ
    inside the inner loop of RAYTRACER_*::ejecutar. This changes the reflected
    rays, since MIT also limits the reflected rays that are saturated.
  - The operations of ESFERA in MIT do not use a quadratic equation directly,
    but vector algebra. Their orders of complexity can be compared.
  - The distance to the intersection is kept in the ray, which allows
    optimizations, but breaks the idea of an intersection operation for generic
    use, and not only inside an order by distance in a scene. It is of interest
    for the intersection with bounding spheres / phase 1.

===========================================================================
CONCLUSIONS

  - The background is necessary for the raytracing. The raytracer gets a
    reference to it, and a background has an operation that gives its color for
    a ray.
  - The illumination model is part of the material and NOT of the raytracer, so
    the class MATERIAL has the SHADERS. A MATERIAL does not depend on the
    GEOMETRIA, so the RAYTRACER finds and gives it the information of the
    surface. The recursion of the shader is the only problem of the idea: what
    belongs to the material but depends on the scene goes to the level of the
    viewers.
  - The raytracer of MIT splits the intersection in 2 phases (interseccion and
    informacion_extra). For a sphere this can be faster, and the first phase
    alone is enough for the tests against bounding spheres.
