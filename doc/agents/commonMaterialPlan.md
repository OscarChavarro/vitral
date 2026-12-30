# Materials and illumination

A renderer of Vitral asks interchangeable providers for the indirect
illumination, on the CPU and in GLSL. There are two material models: the
coefficients of OpenGL (`SimpleMaterial`), which every renderer uses, and a
radiometric one (`PhongMaterial`), which only the radiosity solver and rpkCpp
use. What is left is to bind the second one to scenes, and to connect the
radiosity solution to the raytracer.

## What exists

### Indirect illumination on the CPU (four ports)

Package `render/illumination`. The material says how a surface responds, the
provider says what light arrives, and the integrator combines them.

- `IndirectIlluminationProvider::evaluateIrradiance(query)`: indirect
  irradiance at a point, in the units of the emissions of the lights. The
  query has the lights, the hit, the shading normal and the material.
- `getReflectance()`: which coefficient scales it, the ambient one or the
  diffuse reflectance with its texture.
- `includesDirectDiffuse()`: true for a solution that already has the direct
  diffuse light. The shaders then leave out their own, so it is counted once.
- `getName()`: also the name of its GLSL module.

`IndirectIlluminationComposition` adds the providers of a renderer.
`RendererConfiguration` selects them with the mask `IndirectIlluminationModel`
(`CONSTANT_AMBIENT` by default, 0 for none); in the programs,
`--indirect-illumination constantAmbient|none`.

Providers: `ConstantAmbientProvider`, `NoIndirectIlluminationProvider`, and
`GalerkinIndirectIlluminationProvider`
(`render/globalIllumination/galerkin`), which reads a solved `GalerkinSolver`,
includes the direct diffuse light, and has no GLSL module.

### GLSL composition (C++, Java, TypeScript)

`GlslSourcePreprocessor` (`render/glsl`) runs before the GLSL compiler, so the
same sources of `etc/glslShaders` serve OpenGL and WebGL 2. It adds:

- `#include "path"`, relative to `etc/glslShaders`. A file is inserted once; a
  cycle is an error; an included file has no `#version`. `#line` keeps the
  lines of the messages of the compiler.
- `#slot NAME TYPE FUNCTION(PARAMETERS)`: a point that the composition fills.
  The module `NAME/MODULE.glsl` defines `FUNCTION_MODULE`; `FUNCTION` returns
  the sum of the bound modules, in their order. A slot without modules is an
  error.

`GlslProgramComposition` is a pair of files plus its slot bindings, and the key
of the program cache of each renderer, so only what is drawn is compiled. A
module declares the uniforms that it reads. Modules of the slot
`indirectIllumination`: `constantAmbient` (`ambientColor *
ambientLightsEmission`) and `noIndirectIllumination`. Turbo C++ has only the
fixed pipeline and none of this.

### Radiometric material (four ports)

`environment/material`: `PhongMaterial` (reflection, transmission, emission),
`PhongLobe` [LAFO1994], `ScatteringFrame`, `ScatteringComponent` and
`SurfaceShadingPoint`. It evaluates, samples and gives densities, with
unbounded radiometric values. `MgfMaterialConverter` makes one from an MGF
material. rpkCpp uses these classes directly.

### Verification

`checkGoldenImages.sh` of `RaytracingOfflineExample` compares each scheme of
illumination, in every port, with the golden images of C++, pixel by pixel. The
one of `OfflineRasterizationExample` (C++ with OpenGL 4, Java with JOGL) has a
tolerance per channel; Java admits up to 10 pixels over it per image, because
silhouettes and coincident faces round differently.

## Limits

- `SimpleBody`, `TriangleMesh` and `SurfaceAppearance` hold a `SimpleMaterial`,
  so a scene cannot carry a `PhongMaterial`.
- `Material` is not an `Entity`, and it still has `copy`, `translate`, `rotate`
  and `scale`, which only povCpp calls.
- `RendererConfiguration` and `ShadingType` describe a renderer and are in the
  package of the materials. `material/Texture` duplicates `media/Image`.
- `SimpleRaytracer` writes 8 bits per channel, so high dynamic range is lost.
- No option of a program selects the Galerkin provider.

Defects of the models, present in the code:

| Where | Defect |
|---|---|
| `MicroFacetedMaterial` | The `withX()` that it inherits return a plain `SimpleMaterial` |
| `Texture::evaluateColor` | The bilinear weights are the position in the image, not in the texel |
| `PhongMaterial::scatteringEvaluate` | Transmission counts only if there is also a reflection lobe |
| `PhongMaterial`, no medium | The refraction index is 0 to evaluate and sample, 1 for the density |
| `PhongLobe::transmissionDensity` | The density of diffuse transmission is negative |
| `CookTorranceShader` and its GLSL | The specular term lacks N·L. The metals that ask for conductor Fresnel get the approximation of Schlick |

Those of `PhongMaterial` and `PhongLobe` define the images of rpkCpp: fix them
one by one, each with new reference images, never together with a move.

## Future work

Order: C++ first, then Java, TypeScript and Turbo C++. In the design: no
templates, lambdas, RTTI or covariant returns (Turbo C++ 3.0), no `friend`.

### 1. One `Material`, with composition

`Material` becomes a thin abstract `Entity` with name and sidedness. It answers
with the representation that each renderer needs:

```cpp
virtual const SimpleMaterial *getDisplayMaterial() const;
virtual const SurfaceScattering *getScatteringModel() const;  // null: none
virtual const SurfaceEmission *getEmissionModel() const;      // null: none
```

- New package `environment/material/scattering`: `SurfaceScattering`
  (integrated, evaluate, sample, density, refraction index) and
  `SurfaceEmission`, both abstract; `PhongScattering` and `PhongEmission`, from
  `PhongMaterial`; and the present `PhongLobe`, `ScatteringFrame`,
  `ScatteringComponent`, `SurfaceShadingPoint`.
- `RadiometricMaterial` owns one model of each and replaces `PhongMaterial`.
- Media are passed as refraction indices, not as materials.
- Materials are immutable: an editor replaces the material of the body.
  Rendering receives `const Material *`.
- `copy`, `translate`, `rotate` and `scale` go to a class of povCpp between
  `Material` and `PovRayMaterial`.

`SimpleMaterial` stays: it is the language of OpenGL and of the reference
images. Two families of materials (heuristic and radiometric) were discarded,
because microfacet data belong to both and renderers would need casts.

Check: golden images of Vitral, povCpp and rpkCpp unchanged; time of the path
tracers of rpkCpp within the noise, since each evaluation gains a virtual call.

### 2. Scenes with any material

- `SimpleBody` and `TriangleMesh` keep a `const Material *`.
  `SimpleBody::getMaterial()` still gives the display material.
- Texture, solid pattern and bump map are resolved before the scattering model
  is called, and passed in `SurfaceShadingPoint` (new fields: geometric normal
  and diffuse factor). `material/Texture` then disappears. The code that perturbs
  the normal, repeated in `LightingShader` and `CookTorranceShader`, becomes
  one class.
- `MaterialConverter`, explicit in both directions. A light of colour `I` is an
  irradiance of `pi * I`. Kd does not change; Ks = 2 ks / (n + 2); if Kd + Ks is
  over 1 both are scaled and it is reported; the ambient term is dropped.

Check: heuristic images unchanged; a body with a `RadiometricMaterial` is seen
in OpenGL and in the raytracer.

### 3. Radiosity in the raytracer

- A program solves a scene with `GalerkinSolver` and gives its provider to
  `SimpleRaytracer`, selected by a new constant of `IndirectIlluminationModel`.
- Two modes, both explicit: the solution as the whole diffuse light (what the
  provider does today), or only its indirect part, with the direct light and its
  shadows from the raytracer.
- For GLSL, a module that reads the solution from a texture or from vertex
  colours.
- The hit identity (`RayHit`: body, mesh, triangle) names the element. Diffuse
  transport uses the geometric normal, never the perturbed one.

Check: a Cornell box with constant ambient, with both modes, and with the path
tracer of rpkCpp as the reference, with the numeric error of each one.

### 4. High dynamic range

An output of `SimpleRaytracer` to `RGBImageFloatUncompressed` without clamping,
and tone mapping at the end with `common/color/toneMapping`, whose operator is
a parameter and not the static `ToneMap::activeToneMap`. Then, a
`MicrofacetScattering` with N·L and conductor Fresnel. Check: its albedo is at
most 1 and its density integrates to 1.

### 5. Last and mechanical

Move `RendererConfiguration` and `ShadingType` to `render`.

## References

- [LAFO1994] Lafortune, E., Willems, Y. "Using the Modified Phong Reflectance
  Model for Physically Based Rendering", Report CW 197, K.U. Leuven, 1994.
- [COOK1982] Cook, R., Torrance, K. "A Reflectance Model for Computer
  Graphics", ACM Transactions on Graphics 1(1), 1982.
