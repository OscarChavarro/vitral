# Common Material and Illumination Plan

This plan follows the shader and material evolution proposed in
[VitralBorgStrategy.md](VitralBorgStrategy.md). The first experiment is to
make classical ambient illumination an interchangeable strategy of the renderer.
The longer-term direction is to compose illumination functions in both CPU
and GPU rendering.

## 1. GLSL composition mechanisms

GLSL offers several mechanisms for composing and configuring illumination
algorithms.

| Mechanism | Application in Vitral |
|---|---|
| GLSL functions | Modularize illumination calculations. |
| `#include` | Share functions across shaders through a source preprocessor or an OpenGL extension. |
| `#define` and `#if` | Select algorithms at compilation time. |
| `uniform` | Change parameters and select behavior at runtime. |
| Textures and buffers | Query precomputed illumination solutions. |
| Multiple passes | Compose independently executed rendering algorithms. |

Standard GLSL supports function calls within a shader. OpenGL also offers
the `GL_ARB_shading_language_include` extension. A Vitral source preprocessor
would provide a portable inclusion mechanism across OpenGL, WebGL2 and the
future Vulkan backend. See the [GLSL specification](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.4.60.html).

Vitral already shares the files under `etc/glslShaders/` across C++, Java
and TypeScript. The TypeScript port has a
[WebGLShaderPreprocessor](../typescript/webgl/src/main/vsdk/toolkit/render/webgl/WebGLShaderPreprocessor.ts)
that adapts the shared shader sources to GLSL ES 3.00.

## 2. Composition of GLSL shaders

The shared GLSL directory is made of whole programs and of small function
modules that the programs include.

```text
etc/glslShaders/
    illumination/
        illuminationPoint.glsl       struct IlluminationPoint (position, normal, view direction)
        sceneLights.glsl             uniforms of the direct lights
    indirectIllumination/            modules of the indirectIllumination slot
        constantAmbient.glsl
        noIndirectIllumination.glsl
    phongTexturePixelShader.glsl
    ...
```

The Vitral GLSL preprocessor (`GlslSourcePreprocessor`) adds two directives
to the GLSL language. It runs before the GLSL compiler, so the same sources
serve OpenGL, WebGL2 and a future Vulkan backend.

- `#include "path"` inserts the file `path`, relative to `etc/glslShaders/`.
  A file is inserted once per program (later inclusions are skipped), an
  inclusion cycle is an error, and an included file has no `#version`.
  `#line` directives keep the line numbers of the compiler's messages; the
  preprocessor gives the table of source numbers and file names.
- `#slot NAME TYPE FUNCTION(PARAMETERS)` declares a point of the program
  that the composition fills. A module bound to the slot is the file
  `NAME/MODULE.glsl`, which defines `TYPE FUNCTION_MODULE(PARAMETERS)`. The
  preprocessor inserts the modules bound to the slot and generates
  `FUNCTION`, which returns the sum of their results in binding order. A
  slot without a module is an error.

A lit pixel shader therefore reads as follows.

```glsl
#version 410 core

#include "illumination/sceneLights.glsl"
#include "illumination/illuminationPoint.glsl"
#slot indirectIllumination vec3 evaluateIndirectIllumination(IlluminationPoint point)

void main()
{
    ...
    vec3 ambientTerm = evaluateIndirectIllumination(IlluminationPoint(PGlobal, normal, viewDir));
    ...
}
```

The modules a program needs are chosen when it is built, so there is no
combinatorial explosion of files: a program is the pair (vertex file, pixel
file) plus its slot bindings (`GlslProgramComposition`). The renderers keep a
lazy cache of programs by the key of that composition, and only the
combinations that are drawn are compiled. Each module declares the uniforms
it reads (for example `ambientLightsEmission`); a renderer sets a uniform
only when the program has it.

This approach fits the `dependencyGraphAnalyzer` strategy particularly well.
Each inclusion and each slot binding defines an explicit dependency that the
ribosome can analyze and extract when synthesizing a program.

## 3. Evolution of the material model

The architecture distinguishes material properties, illumination providers
and rendering integrators.

| Material | Illumination | Integrator |
|---|---|---|
| Pigment | Direct lights | Whitted |
| Diffuse reflectance | Constant ambient | Rasterization |
| Specular reflectance | Radiosity | Path tracing |
| Emission | Photon map | |
| Transmission | Lightmap | |
| Index of refraction | Environment illumination | |

The RGB ambient coefficient in `SimpleMaterial` should remain available as a
parameter of the classical illumination model.

In a radiometric model, the indirect diffuse outgoing radiance for a
Lambertian surface is

$$
L_{\mathrm{indirect}} = \frac{\rho_d}{\pi} E_{\mathrm{indirect}}
$$

where $\rho_d$ is the diffuse reflectance and $E_{\mathrm{indirect}}$ is the
indirect irradiance. The same material can therefore be used with different
illumination solutions.

## 4. A common architecture for CPU and GPU

```mermaid
flowchart TD
    M[Material] --> S[SurfaceAppearance]
    S --> I[Integrator]
    C[RendererConfiguration] --> I
    C --> P[IndirectIlluminationProvider]
    P --> I
    A[Constant ambient] --- P
    B[Radiosity] --- P
    D[Photon map] --- P
    E[Lightmap] --- P
    I --> F[Software raytracing]
    I --> G[GLSL]
```

On the CPU, the provider can be implemented through polymorphism. On the GPU,
the same composition can be expressed by selecting GLSL functions and
supplying the corresponding data.

For example, the raytracer could query a precomputed radiosity solution
directly on its elements, while OpenGL could visualize the solution through
a lightmap. Both implementations would follow the same illumination semantics.

The provider contract must specify its radiometric units and whether its
contribution includes direct diffuse illumination. A complete radiosity
solution may already include direct diffuse transport, so the integrator must
account for that contribution exactly once.

## 5. Initial changes in Vitral

The CPU and GPU implementations followed different historical ambient
illumination conventions.

- [LightingShader.java](../java/base/src/main/vsdk/toolkit/render/shaders/LightingShader.java)
  multiplies the material's ambient coefficient by the emission of each
  ambient light.
- [CookTorranceShader.java](../java/base/src/main/vsdk/toolkit/render/shaders/CookTorranceShader.java)
  also performs that calculation.
- [phongTexturePixelShader.glsl](../etc/glslShaders/phongTexturePixelShader.glsl)
  and six other GLSL shaders used `ambientColor` directly as the ambient
  contribution, and the renderers sent the ambient lights to them as point
  lights at the origin.

The CPU convention is kept and the GPU adopts it: the `constantAmbient`
module returns `ambientColor * ambientLightsEmission`, where
`ambientLightsEmission` is the sum of the emissions of the ambient lights,
and only the other lights reach the light loop of the shaders. The images
of the raytracer do not change; those of OpenGL do, and get closer to the
raytracer.

The provider contract, on the CPU:

- `IndirectIlluminationProvider::evaluateIrradiance(query)` gives the
  indirect irradiance at a surface point, in the units of the emissions of
  the lights. The query holds the lights, the hit, the shading normal and
  the material.
- `getReflectance()` says which coefficient of the material scales it:
  the ambient coefficient (`constantAmbient`) or the diffuse reflectance
  (the radiometric providers of the future, with the texture applied).
- `includesDirectDiffuse()` is true for a solution that already carries the
  direct diffuse transport, such as a complete radiosity solution: the
  lighting shaders then leave out their own direct diffuse term, so it is
  counted exactly once.
- `getName()` is the name of the GLSL module of the provider, so the CPU
  and the GPU compose the same schemes.

`IndirectIlluminationComposition` holds the providers of a renderer and adds
their contributions in order. `RendererConfiguration` selects them with a
bit mask of `IndirectIlluminationModel` (by default `CONSTANT_AMBIENT`, the
historical behavior; `0` is no indirect illumination), and
`IndirectIlluminationSelector` builds the composition for the CPU shaders
and for the GLSL slot.

Two existing classes provide part of the infrastructure for this evolution.
[SurfaceShadingPoint.java](../java/base/src/main/vsdk/toolkit/environment/material/SurfaceShadingPoint.java)
already describes the shading normal and texture coordinates used by
`PhongMaterial`. [RayHit.java](../java/base/src/main/vsdk/toolkit/environment/geometry/element/RayHit.java)
already carries mesh and triangle identifiers that can serve as part of the
surface identity required to query a radiosity solution.

## 6. Runtime parameters and source composition

Both mechanisms should be available.

- **Source composition** selects the illumination algorithms included in the
  program.
- **Runtime parameters** control the coefficients, intensities and resources
  used by those algorithms.

This would allow combinations such as Lambert diffuse reflection, radiosity
and Cook-Torrance specular reflection, while preserving historical lighting
models and supporting the extraction of minimal programs.

The first milestone is to reproduce all existing reference images using the
new constant ambient provider and to render the same scenes with the ambient
heuristic disabled. This provides a small, verifiable step toward integrating
rpkCpp and maintaining cross-port parity.

## 7. Phases

The C++ port is done first and then ported to Java, TypeScript and Turbo C++.
While the C++ port is in progress the other ports may not work with the
shared shaders of `etc/glslShaders`.

| Phase | Content |
|---|---|
| F0 | Audit of the CPU (serial and parallel raytracer) and GPU paths; golden images of the MIT scenes. |
| F1 | CPU providers: `ConstantAmbientProvider`, `NoIndirectIlluminationProvider`, composition, selection from `RendererConfiguration`; `--indirect-illumination` in RaytracingOfflineExample. |
| F2 | GLSL preprocessor (`#include`, `#slot`) and the modules of `etc/glslShaders`. |
| F3 | OpenGL 4: programs composed by the preprocessor, lazy program cache, ambient lights as `ambientLightsEmission`. |
| F4 | OfflineRasterizationExample and the golden images of the OpenGL 4 pipeline. |
| F5 | Radiosity providers (Galerkin and discontinuity meshing from rpkCpp): out of the scope of this plan; the contract above leaves room for them. |
| F6 | Documentation. |
| F7 | Port to Java (JOGL), TypeScript (WebGL) and Turbo C++. Turbo C++ has only the fixed pipeline of OpenGL 1, so it takes the CPU part (providers, composition, selection, shaders and RaytracingOfflineExample). |

## 8. Verification

- `cpp/testsuite/OfflineExamples/RaytracingOfflineExample/checkGoldenImages.sh`
  renders the 31 MIT scenes with each scheme, serially and in parallel, and
  compares them pixel by pixel with `goldenImages/<scheme>/`. The
  `constantAmbient` images are those of the raytracer before this plan.
- `cpp/testsuite/OpenGL4Examples/OfflineRasterizationExample/checkGoldenImages.sh`
  does the same with the OpenGL 4 renderers in an offscreen framebuffer
  (under `xvfb-run` without a display), with a tolerance per channel.
- The other ports keep no golden images: the `checkGoldenImages.sh` of their
  RaytracingOfflineExample compare their renders, serially and in parallel,
  with the C++ golden images above, pixel by pixel, and the one of the Java
  OfflineRasterizationExample (JOGL 4) compares with the C++ OpenGL 4 golden
  images, with the same tolerance per channel and up to 10 pixels over it per
  image (`--tolerated-pixels`): the two ports round a few silhouette pixels
  and coincident faces (the two windings of a double sided mesh) differently.
- The unit tests of the providers, the composition and the preprocessor
  (which composes every shared lit shader with every module), and the
  OpenGL 4 context tests, which build each program with each scheme.
