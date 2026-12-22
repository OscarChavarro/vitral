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

The shared GLSL directory could evolve toward small, reusable function modules.

```text
etc/glslShaders/
    illumination/
        constantAmbient.glsl
        radiosity.glsl
        lightmap.glsl
        lambert.glsl
        phong.glsl
        cookTorrance.glsl
    phongTexturePixelShader.glsl
    ...
```

A fragment shader could conceptually be composed as follows.

```glsl
#include "illumination/constantAmbient.glsl"
#include "illumination/lambert.glsl"
#include "illumination/phong.glsl"

void main()
{
    vec3 color =
        evaluateIndirectIllumination() +
        evaluateDirectDiffuse() +
        evaluateSpecular();

    fragColor = vec4(color, 1.0);
}
```

A radiosity variant would select a different module for indirect illumination.
The preprocessor would resolve these inclusions before submitting the assembled
source to the GLSL compiler. Uniforms would supply the parameters required by
each algorithm.

This approach fits the `dependencyGraphAnalyzer` strategy particularly well.
Each inclusion defines an explicit dependency that the ribosome can analyze
and extract when synthesizing a program.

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

The existing CPU and GPU implementations follow different historical ambient
illumination conventions.

- [LightingShader.java](../java/base/src/main/vsdk/toolkit/render/shaders/LightingShader.java)
  multiplies the material's ambient coefficient by the emission of each
  ambient light.
- [CookTorranceShader.java](../java/base/src/main/vsdk/toolkit/render/shaders/CookTorranceShader.java)
  also performs that calculation.
- [phongTexturePixelShader.glsl](../etc/glslShaders/phongTexturePixelShader.glsl)
  and six other GLSL shaders use `ambientColor` directly as the ambient
  contribution.

The initial refactoring must preserve both historical conventions.

The proposed implementation sequence is as follows.

1. Extract a `ConstantAmbientProvider` from the CPU lighting shaders.
2. Introduce a `NoIndirectIlluminationProvider` to disable the ambient heuristic.
3. Implement GLSL source inclusion and extract the shared ambient functions.
4. Connect provider selection to `RendererConfiguration` and the existing
   `RenderContext`.
5. Introduce a provider backed by a precomputed radiosity solution.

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
