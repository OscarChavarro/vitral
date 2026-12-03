# Bringing RenderPark's material model into VITRAL

Status: proposal, for evaluation. No code has been changed.

Trees compared:

| Short name | Location |
| --- | --- |
| VITRAL | `/home/jedilink/VITRAL/vitral/cpp` at `bb76b501` |
| RPK | `/paradigmas/master/algoritmos_basicos_3d/renderpark/rpkCpp/cpp` at `1791212b` |
| POV | `/paradigmas/master/algoritmos_basicos_3d/povray_1.0_1992/povCpp` at `71c82160` |

## 1. Summary

1. **The physics has already moved.** VITRAL's `PhongLobe`, `PhongMaterial`
   and `ScatteringFrame` hold the whole RPK reflection, transmission and
   emission model. RPK's `material` package is now mostly forwarding views
   over them.
2. **What is missing is integration.** No VITRAL renderer, reader or scene
   class can use a `PhongMaterial`: `SimpleBody`, `RayHit`, `TriangleMesh` and
   `Shader` all require a `SimpleMaterial`.
3. **Refactor VITRAL's package first, in a small way.** Make `Material` an
   abstract class that extends `Entity`, remove the POV-only operations from
   it, and separate "material" from "scattering model". Do this now: the
   Phong classes are used by only 8 or 9 files in each VITRAL port.
4. **Use one shallow `Material` hierarchy, with composition for the physics.**
   A material *has* a scattering model and an emission model. Those are
   separate immutable objects, in one new sub-package.
5. **RPK's package needs a cleanup, not a move.** Most of it should be deleted
   once VITRAL offers the right interfaces. Very little is left to migrate.
6. **Keep the heuristic model.** It is the language of OpenGL, of the Whitted
   raytracer and of their reference images. Convert between the two models
   explicitly, never silently.

## 2. Current state

### 2.1 The three models

| | VITRAL heuristic | RPK / VITRAL radiometric | POV |
| --- | --- | --- | --- |
| Classes | `SimpleMaterial`, `MicroFacetedMaterial` | `PhongMaterial`, `PhongLobe`, `ScatteringFrame`, `ScatteringComponent`, `SurfaceShadingPoint` | `PovRayMaterial`, 15 pigments, 7 normal perturbations |
| Is an `Entity` | Yes | **No** | **No** |
| Where the model lives | In the shader; the material holds coefficients | In the material: evaluate, sample, density, integrate | In the shaders; the pattern is in the pigment or normal |
| Quantities | Coefficients in [0, 1], clamped after each bounce | Reflectance, W/m² and W/m² sr, unbounded | Coefficients in [0, 1] |
| Color variation | `Image` bound to the body or mesh, multiplies diffuse | `Texture` in the material, *replaces* diffuse | Solid (Perlin) and projected textures, with layers |
| Normal variation | `NormalMap` bound to the body or mesh | None; the caller supplies the shading normal | Solid bump patterns and bump maps |
| Immutable | Yes, through `withX` | Yes | **No**; `translate`, `rotate` and `scale` edit in place |
| Consumers | All renderers, readers and gizmos | Galerkin and the RPK path tracers | The POV renderer |

VITRAL already owns the procedural building blocks (`ProceduralNoise`,
`ColorTextureFixture`, `BumpTextureFixture`, `SolidTextureCoordinateMapper` in
`media/solidTexture`). It has no material that uses them. The pigment and
normal hierarchies are in POV, and by an earlier decision
(`povCpp/doc/projectClosingSteps.md`, section 6) `PovRayMaterial` stays there.

### 2.2 What is left in RPK's `toolkit/material`

| Class | What it does now | Proposed outcome |
| --- | --- | --- |
| `RpkMaterial` | Owns a `PhongMaterial`, its texture and the two views | Replace with the VITRAL material |
| `PhongBidirectionalScatteringDistributionFunction` | Forwards to `PhongMaterial` | Delete |
| `PhongEmittanceDistributionFunction` | Forwards to `PhongMaterial` | Delete |
| `BsdfComponent`, `BsdfComponentFlag`, `XxdfComponentFlag` | Same bits as `ScatteringComponent` | Replace with `ScatteringComponent` |
| `Xxdf` | Forwards to `ScatteringFrame` | Delete |
| `ShadingContext`, `ShadingContextFlag` | 8 fields, of which the model reads the normal, the texture coordinate and their flags | Replace with `SurfaceShadingPoint` |
| `RefractionIndex` | Complex index and its geometric approximation, used by the photon map | Move to VITRAL as an immutable value |
| `RendererConfiguration` | Viewer options; collides by name with VITRAL's class | Keep in RPK, move out of `material`, rename |
| `MaterialColorFlags` | Mesh color binding, used by `skin` and `io` | Keep in RPK, move to `skin` |

`bsdfShadingFrame` and `edfShadingFrame` always return false, and
`edfIsTextured` always returns false. They can be deleted with their callers'
dead branches.

**The RPK ports are not at the same point.** C++ and Java use VITRAL's Phong
classes. TypeScript and Turbo C++ do not: each still has its own reflection
and transmission classes, and their VITRAL subsets lack the Phong files.

### 2.3 Structural problems in VITRAL's package

1. **`Material` is not an `Entity`.** In Java it is an interface, so it cannot
   extend `Entity`. `SimpleMaterial` inherits from both and `PhongMaterial`
   only from `Material`. The double inheritance already costs code: the Turbo
   C++ `SimpleMaterial` overrides `instanceOf` only to resolve the ambiguity.
2. **`Material` carries POV's contract.** `copy`, `translate`, `rotate` and
   `scale` have no production callers in any VITRAL port. They exist for POV.
   The last three are also mutators, which contradicts immutability.
3. **Two roles in one class.** `PhongMaterial` is both the thing a surface
   refers to (name, sidedness) and the mathematical model. A second physical
   model would have to duplicate the first role.
4. **Unrelated classes.** `RendererConfiguration` and `ShadingType` describe a
   renderer. The first one also makes `material` depend on
   `geometry/boundingVolumeHierarchy`.
5. **File reading inside a material.** The constructor of
   `MicroFacetedMaterial` parses a CSV file and assigns over `*this`.
6. **A second image class.** `material/Texture` duplicates `media/Image`.
7. **Opposite conventions.** `isSided()` means one-sided, `isDoubleSided()`
   means the contrary. Incoming directions point to the surface in
   `ScatteringFrame` and away from it in `PhongLobe` and `SnellRefraction`.

### 2.4 Defects and inherited quirks

The rows marked *run* were confirmed with a throwaway program linked against
the current sources. The others come from reading the code.

| # | Where | Behavior | Evidence |
| --- | --- | --- | --- |
| Q1 | `MicroFacetedMaterial` | `copy()` and every `withX()` return a plain `SimpleMaterial` and lose the microfacet data | `copy()` run in C++; the other ports do not override it either |
| Q2 | `Texture::evaluateColor` | A white texture returns 0.25: the bilinear weights add up to 1 and are then multiplied by 0.25. The weights are also the position in the image, not in the texel | Run |
| Q3 | `PhongMaterial::scatteringEvaluate` | Transmission is ignored without a reflection lobe: 0 instead of 0.159 | Run |
| Q4 | `PhongMaterial`, null medium | Index 0 in evaluate and sample, 1 in density. For one glossy case, evaluate gives 0.085 with a null medium and 6.62 with air | Run |
| Q5 | `PhongLobe::transmissionDensity` | The density of diffuse transmission is negative (-0.318) | Run |
| Q6 | Textured `PhongMaterial` | The texture also scatters below the surface | Run |
| Q7 | `PhongLobe::reflectionDensity` | Weighs both parts, even one that was not requested | Reading |
| Q8 | `CookTorranceShader` and its GLSL version | The specular term is not multiplied by N·L, although the diffuse term is | Reading |
| Q9 | Same | The CSV file asks for conductor Fresnel in 15 of its metals, with `eta` and `kappa`, but the CPU shader and the GLSL shader use Schlick | Reading |
| Q10 | `SimpleRaytracer` | Clamps to 1 after every bounce and writes 8-bit pixels, so HDR radiance cannot reach the output | Reading |

Q3 to Q7 are RPK behavior, reproduced on purpose to keep its images identical.
Q2 and Q6 are probably free to fix: the MGF reader never creates a texture,
and only the binary model reader can.

The Phong lobe itself is sound as a reflection model. With Ks = 1 its albedo
is 1.000 at normal incidence, 0.866 at 30° and 0.50 at 60°: it never creates
energy, but it loses it toward grazing angles. It has no Fresnel term, so RPK
glass has a constant split between reflection and transmission. "Physically
based" here means *energy conserving and radiometric*. It does not mean that
the model is a measured or microfacet one.

## 3. Requirements

| # | Requirement | Consequence |
| --- | --- | --- |
| R1 | Every material is an `Entity` | `Material` becomes an abstract class |
| R2 | Reentrant, ideally immutable | No setters, no caches filled on demand, no statics; scratch, random variates and counters come from the caller |
| R3 | RPK images do not change during the move | Same arithmetic and order; quirks are fixed later, one by one |
| R4 | VITRAL and POV images do not change during the move | The heuristic shaders keep their formulas |
| R5 | Four ports, 1:1 | No templates or lambdas in the design, no covariant returns and no RTTI (Turbo C++ 3.0), 8.3 names |
| R6 | No `friend` | The constructor establishes the full state |
| R7 | Room for other models | Adding a microfacet or a measured model does not change `Material` |

**What "immutable Entity" means.** `Entity` itself has mutable parts: the
listener list and the control specifications, both created on first use. The
rule should be written in the class comment:

- The *appearance state* of a material never changes after construction.
- Rendering code receives `const Material *` in C++, and calls only the query
  methods in every port. The `Entity` bookkeeping belongs to the GUI thread.
- An editor does not edit a material. It builds a new one, replaces it in the
  body, and calls `update()` **on the body**.
- In Java, the models referenced by a material must be `Serializable`, because
  `Entity` is.

## 4. Alternatives

### A. Minimal: keep the flat package

Make `PhongMaterial` an `Entity`, widen `SimpleBody` and `RayHit` to
`Material`, and replace `RpkMaterial` with `PhongMaterial`.

- For: the smallest change, with little risk for RPK.
- Against: every consumer needs downcasts to know what it has. The next
  physical model repeats the name, sidedness, texture and media code.

### B. Two families: `HeuristicMaterial` and `RadiometricMaterial`

Two abstract branches under `Material`, each with its sub-package.

- For: the difference between the two models is visible in the types.
- Against: microfacet data belongs to both branches. Renderers still have to
  ask for the type. Moving `SimpleMaterial` touches about 175 C++, 84 Java, 80
  TypeScript and 71 Turbo C++ files for no functional gain.

### C. One material, with composition (recommended)

`Material` is a thin abstract `Entity`. It *answers* with the representation
that each renderer needs: display coefficients, a scattering model or an
emission model. The models are separate immutable classes.

- For: no downcasts. New models do not add material classes. It matches RPK's
  structure (a material with an optional BSDF and an optional EDF), so RPK
  adopts it almost by renaming.
- Against: one virtual call per evaluation in the RPK path tracers. This has
  to be measured, although each evaluation already calls `pow`.

### D. Only physical materials

Express `SimpleMaterial` as a BSDF and remove the heuristic shaders.

- For: one model in the whole toolkit.
- Against: it changes every VITRAL and POV reference image. Fixed-function
  OpenGL, the didactic shaders and the CPU/GLSL parity are part of what VITRAL
  offers. Not recommended.

## 5. Recommended design

### 5.1 Packages

```
environment/material/
    Material                abstract, extends Entity
    SimpleMaterial          heuristic coefficients            (stays here)
    MicroFacetedMaterial    heuristic + microfacet data       (stays here)
    RadiometricMaterial     owns a scattering and an emission model   (new)
    MaterialConverter       explicit conversions, section 5.5         (new)
environment/material/scattering/
    SurfaceScattering       abstract: BRDF + BTDF                     (new)
    SurfaceEmission         abstract: EDF                             (new)
    PhongScattering         from PhongMaterial
    PhongEmission           from PhongMaterial
    MicrofacetScattering    later, stage 6
    PhongLobe, ScatteringFrame, ScatteringArithmetic,
    ScatteringComponent, SurfaceShadingPoint     (moved, few users)
    RefractionIndex         from RPK, immutable
render/
    RendererConfiguration, ShadingType           (optional, stage 7)
```

One sub-package is enough. `scattering` contains pure functions of directions
that know nothing about scenes, images or entities. `heuristic` or `phong`
sub-packages would separate classes that change together.

### 5.2 Classes

```cpp
class Material : public Entity {
  public:
    const java::String &getName() const;
    bool isDoubleSided() const;

    // Coefficients for OpenGL and the heuristic shaders. SimpleMaterial
    // returns itself. May be null for a material of an application.
    virtual const SimpleMaterial *getDisplayMaterial() const;

    // Radiometric models; null when the material does not have one
    virtual const SurfaceScattering *getScatteringModel() const;
    virtual const SurfaceEmission *getEmissionModel() const;
};

class SurfaceScattering {
  public:
    virtual ~SurfaceScattering() {}
    virtual ColorRgb integrated(const SurfaceShadingPoint &point,
        int components) const = 0;
    virtual ColorRgb evaluate(const SurfaceShadingPoint &point,
        double inIndex, double outIndex,
        const Vector3Dd &in, const Vector3Dd &out, int components) const = 0;
    virtual Vector3Dd sample(const SurfaceShadingPoint &point,
        double inIndex, double outIndex, const Vector3Dd &in,
        bool russianRoulette, int components,
        double x1, double x2, double *density) const = 0;
    virtual void density(const SurfaceShadingPoint &point,
        double inIndex, double outIndex,
        const Vector3Dd &in, const Vector3Dd &out, int components,
        double *density, double *survival) const = 0;
    virtual double getRefractionIndex() const = 0;
};
```

`SurfaceEmission` has `emittance`, `evaluate` and `sample`, with the same
conventions.

Reasons for the less obvious choices:

- **`RadiometricMaterial` replaces `PhongMaterial`.** Its constructor takes the
  name, the sidedness and the two models, and owns them. "Phong" then names
  only the mathematical model. Today it can be confused with Phong *shading*,
  which is the other model.
- **Media are passed as refraction indices, not as materials.** `PhongLobe`
  already takes indices, and the VITRAL raytracer already keeps a stack of them
  (`TraceWorkspace::mediumIndices`). This also takes Q4 out of VITRAL: the
  "0 or 1 for an unknown medium" choice stays in RPK, at its call sites.
- **Models are not shared between materials.** RPK identifies a medium by
  comparing BSDF pointers (`SimpleRaytracingPathNode::GetMatchingNode`).
  Ownership by one material keeps that valid.
- **The names end in `Model`** because `SimpleMaterial::getEmission()` already
  returns a color.
- **`getDisplayMaterial()` is computed in the constructor**, not on demand, to
  keep reads free of side effects.
- **A base class that names one of its subclasses** is the price of having no
  downcasts. TypeScript needs `import type` there, to avoid an initialization
  cycle.

### 5.3 Spatial variation: resolve first, scatter second

Texture mapping, projections, Perlin patterns and bump maps all answer the
same question: *what are the parameters at this point?* They do not depend on
the scattering model. So the caller resolves them before it calls the model,
and passes the result in `SurfaceShadingPoint`:

| Field | Filled from |
| --- | --- |
| Shading normal | Interpolated normal, then normal map or solid bump |
| Geometric normal (new) | Geometry; detects directions that cross the surface because of a perturbed normal |
| Texture coordinate | Geometry |
| Diffuse factor (new, default white) | Texture map, projected image, or solid texture |

This has three benefits:

- The heuristic features (textures, bump maps, procedural patterns) work with
  the physical model at no extra cost.
- The models stay pure functions. The noise generator and its counters are not
  reentrant when shared, and they stay in the caller's workspace.
- `material/Texture` can be deleted, together with Q2, Q6 and the special
  texture branch in sampling. RPK's "replace the diffuse color" becomes a
  white diffuse color with a factor.

`computeBlinnPerturbedNormal` is duplicated in `LightingShader` and
`CookTorranceShader`. It should become one class that the physical path also
uses.

### 5.4 Scene binding

`SceneSolid::getSurfaceMaterial()` already returns a `Material`, and becomes
the authoritative answer:

- `SimpleBody`, `RayHit` and `TriangleMesh` store `const Material *`.
- `SimpleBody::getMaterial()` keeps its current meaning, the display material,
  so its 40 to 58 uses per port stay. It becomes `const` in C++.
- Heuristic renderers call `getDisplayMaterial()` at a single point per
  renderer. In the raytracer that is `resolveMaterial`.
- `SimpleScene` gets `addMaterial`, next to `addImage` and `addNormalMap`, so
  that bodies can share materials that the scene owns.

The result is that any material can be shown by any renderer, and a radiosity
solver can read a VITRAL scene. The second point is what section 2 of
`rpkCpp/doc/vitralAlignmentPlan.md` ("Adapt a VITRAL scene to radiosity
input") needs.

### 5.5 Conversions

Both conversions lose information, so they are explicit functions with a
documented meaning.

A heuristic light of color `I` produces `kd · I · cosθ`. A diffuse BRDF is
`kd / π`, so that light is equivalent to a normal irradiance of `π · I`. With
this convention:

| From `SimpleMaterial` | To the radiometric model |
| --- | --- |
| `diffuse` | Kd, unchanged |
| `specular` ks, exponent n | Ks = 2 · ks / (n + 2), Ns = n. Same peak and same energy at normal incidence |
| Kd + Ks > 1 | Scale both and report it, as the MGF reader does |
| `ambient` | Dropped; global illumination replaces it |
| `reflectionCoefficient`, `refractionCoefficient` | No exact equivalent in a single lobe, see D5 |

The display direction inverts the first two rows and clamps to [0, 1].

A consequence to keep in mind: the default `SimpleMaterial` (ks = 1, n = 128)
becomes Ks = 0.0154. Heuristic highlights look strong only because a point
light has no size.

### 5.6 HDR output

The material model already computes unbounded colors. The raytracer discards
them (Q10). Using the model therefore also needs:

- an output path to `RGBImageFloatUncompressed`, without clamping;
- tone mapping at the end, with `common/color/toneMapping`, which is already in
  VITRAL. `ToneMap::activeToneMap` is a mutable static, so the new path should
  pass the operator as a parameter;
- a documented unit for lights: the `π · I` convention above for existing
  lights, and emissive geometry for real radiometric scenes.

## 6. Changes in RPK before and after

**Should RPK's package be modified before moving it? Yes, but only to remove
things.** Each item reduces what must be mapped later, can be done today with
no VITRAL change, and must keep all images identical:

1. Replace the three flag headers with `ScatteringComponent`. The values are
   the same bit by bit. Pass them as `int` instead of `char`.
2. Delete `Xxdf` (5 calls), the shading frame functions that always return
   false, and `edfIsTextured`.
3. Reduce `ShadingContext` to `SurfaceShadingPoint`.
4. Pass refraction indices instead of BSDF pointers where only the index is
   read. Keep the pointers that identify a medium.
5. Move `RendererConfiguration` and `MaterialColorFlags` out of `material`.

**State: done in C++ (2026-12-02); Java, TypeScript and Turbo C++ are
pending.** What is left in `cpp/rpkBase/.../toolkit/material` is `RpkMaterial`,
the two views, `RefractionIndex` (now immutable) and `BsdfComponentInfo`. The
last one only names the masks that cover both lobes, which
`ScatteringComponent` lacks; add them there in stage 3 and delete it.
`RendererConfiguration` moved to `render` without a rename, and
`MaterialColorFlags` to `skin`. Item 4 is done only in the photon map and
specular samplers: the views still pass media, because `PhongMaterial` takes
materials and not indices until stage 3.

After VITRAL has the new classes, `RpkMaterial` and the two views are replaced
with `RadiometricMaterial` and its models. A null BSDF becomes a null
scattering model. RPK's `toolkit/material` package then disappears.

Renaming or restructuring the RPK classes to look like VITRAL before that
would be work done twice.

## 7. Changes in POV

`Material` loses `copy`, `translate`, `rotate` and `scale`. POV calls them
through the base class at 14 places, in `CsgOperand`, `PovrayBody` and
`SimpleBodyBuilder`. It gets its own abstract class:

```
Material (VITRAL) <- TransformableMaterial (POV) <- PovRayMaterial
```

`PovRayMaterial` becomes an `Entity` through this chain. It keeps its
semantics, its shaders and its place outside VITRAL. Its state is edited only
while parsing. Making it immutable would be good but is independent work: it
includes the static list in `PovRayMaterialConstancy`.

The vulkan `simpleRaytracer` also has a copy of `Material` and
`SimpleMaterial`, and is refreshed like any other VITRAL update.

## 8. Stages

Each stage is one reviewable change that leaves every tree working. C++ goes
first. Java, the reference, follows when a stage is accepted, and then
TypeScript and Turbo C++.

| Stage | Tree | Content | Gate |
| --- | --- | --- | --- |
| 1 | RPK | Cleanup of section 6 | RPK corpus identical (AE = 0) |
| 2 | VITRAL, POV | `Material` becomes an abstract `Entity` with name and sidedness; POV gets `TransformableMaterial`; Q1 disappears with `copy()`, and `withX()` is fixed in `MicroFacetedMaterial` | VITRAL builds and tests pass; raytracer images unchanged; POV golden images unchanged |
| 3 | VITRAL | `scattering` package; `PhongMaterial` split into `RadiometricMaterial`, `PhongScattering` and `PhongEmission`, with the same arithmetic | Existing Phong tests, ported to the new classes, with the same values |
| 4 | RPK | Adopt stage 3; delete `RpkMaterial` and the views | RPK corpus identical; CPU time within the measured spread |
| 5 | VITRAL | Scene binding and `MaterialConverter` | Heuristic images unchanged; a body with a `RadiometricMaterial` is visible in OpenGL and in the raytracer |
| 6 | VITRAL | Radiometric shader, float output and tone mapping; `MicrofacetScattering` with N·L and conductor Fresnel; CSV reader moved to `io` | Albedo at most 1 by numerical integration; sampling density integrates to 1; a Cornell box compared with RPK |
| 7 | VITRAL | Optional: move `RendererConfiguration` and `ShadingType` to `render` | Build only; a mechanical change in 200 C++ and 141 Java files |
| 8 | VITRAL, RPK | Fix the quirks that the owner chooses, one per change | New reference images approved one by one |

Notes:

- Stages 1 and 2 are independent and can be done in any order.
- Stage 4 needs special care with time. In RPK, moving code to VITRAL has
  already produced slowdowns caused only by calls across the library boundary.
  If the virtual calls are visible in a profile, let the RPK loops hold a
  `const PhongScattering *`.
- Closing stage 4 in TypeScript and Turbo C++ means replacing their own
  reflection and transmission classes. That is a real port, not a rename.
- Do not combine a move with a quirk fix. An image difference would then have
  two possible causes.

## 9. Decisions to take

| # | Question | Recommendation |
| --- | --- | --- |
| D1 | Which alternative: A, B, C or D? | C |
| D2 | Remove `copy`, `translate`, `rotate` and `scale` from `Material`? | Yes. This changes a public interface in four ports and in POV |
| D3 | Replace the name `PhongMaterial`, or keep it for the entity? | Replace it with `RadiometricMaterial`; "Phong" stays in the models |
| D4 | Resolve textures outside the scattering model (5.3), or keep a texture inside it as RPK does? | Outside. First confirm that no RPK scene in use has a texture |
| D5 | How to represent an ideal mirror next to a glossy highlight, which one Phong lobe cannot do? | Leave it out of stage 5 and report it in the conversion. Decide in stage 6 between several lobes and an explicit ideal component |
| D6 | Fix Q3 to Q7 in VITRAL, or keep RPK's behavior forever? | Fix them in stage 8. VITRAL should not publish a negative density |
| D7 | Fix Q8 and Q9 in the heuristic Cook-Torrance shader? | Keep the heuristic shader as it is, since it has CPU/GLSL parity, and do it correctly in `MicrofacetScattering` |
| D8 | Do stage 7? | Yes, but last, in a quiet moment for all the ports |

D1 to D3 are enough to start stages 1 to 3.

## 10. Out of scope

- Moving the Galerkin solver or the RPK path tracers to VITRAL. The governing
  plan for that is `rpkCpp/doc/vitralAlignmentPlan.md`.
- Moving POV's pigments, normals and layers to VITRAL. Section 5.3 leaves the
  place ready: a pigment would produce the diffuse factor, and a normal
  pattern the shading normal.
- Spectral rendering, participating media and subsurface scattering.
