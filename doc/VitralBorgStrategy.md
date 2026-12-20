# Vitral: Shader/Material Evolution Analysis

Date: 2026-12-20

## 1. The family of projects and the permanent strategy

### 1.1 Vitral as DNA

[Vitral](https://github.com/OscarChavarro/vitral) is not intended to be a conventional library that applications link as a whole. It is the **DNA**: the complete, organized body of computer-graphics knowledge available for experimentation at an academic level.

Its current scope includes, among other areas:

- Linear algebra, color, data structures, symbolic algebra, and numerical analysis.
- Cameras, lights, materials, backgrounds, scene containers, and bodies with rigid or affine placement.
- Solid modeling: boundary-representation solids with half-edge structures and Euler operators, Boolean operations, slicing, CSG trees, analytic and implicit volumes.
- Computational geometry: polygon triangulation and clipping, bounding-volume hierarchies with binned SAH.
- CPU visibility and rendering: wireframe, Appel hidden-line removal, Weiler–Atherton hidden-surface removal with shadows, a 2D rasterizer, a Whitted-style raytracer (serial and parallel), and software shaders.
- Media and I/O: images, palettes, z-buffers, and many mesh/scene formats.
- Interaction models independent of any GUI toolkit.
- Rendering and GUI adapters kept separate from the core: OpenGL, WebGL, X11, frame buffers, AWT/Swing, Xt/Motif/Athena, GTK 4, and HTML.

The separation between the domain/model core and rendering-technology adapters is a central architectural strength. It is what makes multiple ports and legacy platforms possible.

### 1.2 Ports and agentic programming

Vitral currently maintains four ports with the same architecture and, as far as each language allows, the same classes and method names:

- Java (the reference for names)
- C++
- Turbo C++ for DOS and legacy compilers
- TypeScript for the web

Javier's position, accepted during the conversation, is that **AI agents and agentic programming make maintaining five parallel ports manageable**. The bottleneck moves from writing each port to verifying that all ports say the same thing. Literal porting discipline, golden images, parity drivers, and bibliographic traceability are exactly the infrastructure an agent needs to work without inventing behavior.

**Rust will be the last port.** The existing Rust plan aims for safe Rust only, without `unsafe`, which will force graph structures such as B-rep, BVH, and clipper graphs to be redesigned around arenas and typed indices. That is academically valuable: it tests whether Vitral's architecture is truly independent of the Java/C++ memory model. Rust should come after the basic scope is frozen, so that it does not port a moving target.

### 1.3 rpkCpp: the first protein

[rpkCpp](https://github.com/OscarChavarro/rpkCpp) is a modernized version of the RenderPark radiosity engine. In the agreed analogy, it is a **protein**: a specific program expressed from Vitral's DNA.

Key observations:

- It already separates `base` (a byte-identical subset of Vitral), `rpkBase` (the RenderPark engine), and the application in the test suite.
- The engine includes Galerkin radiosity with discontinuity meshing, stochastic raytracing, bidirectional raytracing, photon mapping, clustering, form factors, and a scene layer with visibility queries.
- It already uses Vitral geometry, materials, BVH acceleration, and the MGF reader.
- Spatial-index choices (Wald 2007 binned SAH, voxel grid, brute force) are treated as comparable experiments, with identical images as the criterion.
- Verification is exemplary for agentic work: a test corpus, golden images shared across ports, and pixel-exact comparison against the C++ reference.
- Equations in the code are annotated against the original papers, turning the implementation into academic material.
- rpkCpp is licensed under **GPL-3.0**. Integrating RenderPark-derived code into Vitral makes it urgent for Vitral to adopt GPL-3.0 or a compatible license explicitly; Vitral currently has no main license file.

The next step is to **integrate the base of rpkCpp into Vitral while leaving the RPK application separate**. The engine — radiance solvers, Galerkin, stochastic methods, photon map, tone mapping, and the scene structures those algorithms need — should move into Vitral behind an API that a Vitral application can call on a Vitral scene. The RPK command-line application, its configuration, its OpenGL viewer, its corpus scripts, and its historical MGF-to-RenderPark builder should stay outside.

### 1.4 povCpp: a sibling protein at a different stage

[povCpp](https://github.com/OscarChavarro/povCpp) is a modern C++ rewrite of POV-Ray 1.0 (1992), a sibling protein to rpkCpp.

Key observations:

- It is 100% compatible with the original POV-Ray 1 scene language and produces pixel-identical output across the full original suite of 108 scenes (absolute error zero against golden images).
- Its own application layer is clean: about 312 files in `src/`, layered as `app`, `io`, `environment`, and `render`. The scene extends Vitral's `SimpleScene`; POV materials are application-specific; geometry and CSG come from Vitral.
- Each shading step is a separate class (ambient, Lambert, Phong, Blinn-Phong, shadows, reflection, refraction, fog), and a baked scene precomputes intersection coefficients for the hot ray loop.
- However, genotypically it is not yet pruned: `base/` contains 1,784 files, with 1,403 files in `base/src/main` — essentially the whole Vitral C++ genome. The build compiles against an external Vitral checkout (`VITRAL_CPP_ROOT`); the local copy is an exact mirror and is not compiled. The golden reference images also live outside the repository.
- Therefore: **rpkCpp is a protein already secreted and functioning outside the cell; povCpp is a folded, functional protein still inside, attached to the complete genome.**
- povCpp is the ideal test case for the ribosome: extract the minimal closure, generate a self-contained repository, compile without an external Vitral checkout, and still produce AE = 0 on all 108 scenes.
- povCpp also has no license file; the terms for the new code and the provenance of the original behavior and scenes should be made explicit.

### 1.5 dependencyGraphAnalyzer as the ribosome

[dependencyGraphAnalyzer](https://github.com/OscarChavarro/dependencyGraphAnalyzer) is the base for the **ribosome**: the mechanism that extracts a specific gene from Vitral's DNA and synthesizes a minimal program.

The vision:

- A developer starts from a **query plan**, for example: “I want a raytracer, in Java.”
- The ribosome computes the minimal dependency closure from Vitral and generates the smallest necessary system — a specific protein with **not one extra line of code**, in the same spirit as rpkCpp.

Today the analyzer is the microscope and genome browser: it builds dependency graphs from C/C++, Java, and TypeScript sources (and Debian packages), organizes them into conceptually local groups, and lets users explore transitive dependencies and clients. It already holds group catalogs for Vitral and RenderPark across ports.

What it still needs to become the ribosome is the synthesis half:

1. **Query plan as messenger RNA.** The developer asks for capabilities, not classes: renderer type, scene formats, materials, acceleration, parallelism, backend, platform constraints, precision. The planner resolves alternatives (BVH vs. grid, Whitted vs. stochastic, CPU vs. Vulkan) like a query optimizer. An AI agent can translate natural-language intent into a formal plan, but the extraction that follows must be deterministic, not LLM-invented code.
2. **Dependency closure as transcription.** From the seed classes of the plan, compute the transitive closure. The graph must also capture invisible dependencies: shaders, textures, resources, native libraries, static initializers, plugins, conditional compilation, and build files. A missing edge means the protein does not fold; extra edges mean it is not minimal.
3. **Synthesis as translation.** Copy the sources, generate the build (Gradle, CMake, Cargo), the application skeleton, the relevant tests, and a provenance manifest: exact Vitral commit, query plan, extracted files, and their hashes. The manifest allows regenerating the protein when the DNA mutates and seeing the diff, instead of every extracted program becoming an orphan fork.
4. **Folding as verification.** Compile, run the subset's tests, compare golden images, and audit minimality: removing any file should break something. “Not one extra line” must be a checkable claim.

Two tensions to watch:

- **Granularity.** File-level closure drags in unused methods; method-level slicing makes the extracted code stop resembling Vitral and loses readability and cross-port parity. The sweet spot is probably “minimal coherent,” not mathematically minimal.
- **Evolution.** A long-lived protein accumulates local adaptations. The ribosome must distinguish what is DNA expression from what is local mutation that must not be overwritten on regeneration.

### 1.6 Closing the basic scope

The roadmap to finalize Vitral's basic scope:

- Integrate the rpkCpp base (global illumination).
- Implement **Vulkan**.
- Integrate other renderer families: **volume rendering**, **SDF / ray marching**, and **splats**.
- Add **Rust** as the last port.

Formulated as a taxonomy rather than a feature list, this covers the major families: classical visibility, local shading, global illumination, a modern GPU backend, participating media and voxel data, implicit geometry, and point-based representation. The common core should be camera, ray/sample generation, materials, acceleration queries, image, and tone mapping; each family keeps its own model (Galerkin patches, scalar volume fields, SDFs, depth-sorted splat primitives) under that common interface. Not every family should be forced into the same mesh scene model.

### 1.7 Known risks recorded during the review

- Scope is enormous and still dispersing (music, sound, Doom, tangible interfaces, an SMP kernel, DOS, Android, editors, multiple GUI toolkits). Under the DNA/ribosome strategy this breadth is knowledge, but only if extraction stays minimal and verifiable.
- There is no continuous integration; test suites run on request. With agents producing volume, parity must become automatic, because an agent can maintain five copies and can also introduce five silent divergences at high speed.
- Documented technical debt is real: readers that terminate the process with `System.exit`, swallowed errors, static state that prevents reentrancy in triangulation and some readers, inconsistent numeric tolerances, classes over 1,000 lines, manual `new`/`delete` in C++, and thousands of non-null assertions in TypeScript.
- Global illumination is not yet in the Vitral repository; it lives in rpkCpp until the integration happens.
- GPU support is OpenGL 4.1 / WebGL / JOGL today; Vulkan is on the roadmap. The interaction between a C++ Vulkan adapter and the Rust plan's `wgpu` decision must be watched so the project does not end up with two GPU paths sharing neither shaders nor a scene contract.
- Licensing must be resolved for Vitral and povCpp, especially given rpkCpp's GPL-3.0.

## 2. The current challenge: evolving SimpleRaytracer, shaders, and materials

### 2.1 Where the code stands today

Vitral's `SimpleRaytracer` successfully reproduces basic concepts: Phong illumination, texture mapping, and bump mapping. But it depends on the simple OpenGL 1-style model:

```text
color = ambient + diffuse + specular   (+ recursive reflection / refraction)
```

In the current Java code:

- `LightingShader` loops over the lights. If a light is ambient, it adds `material.ambient × light emission`. Otherwise it computes Lambertian diffuse (modulated by texture) and Phong specular in the same loop, with shadow transmittance.
- `SimpleRaytracer` takes that local color and adds recursive reflection and refraction.
- `SimpleMaterial` is a record of coefficients: ambient, diffuse, specular, emission, transmittance, reflection and refraction coefficients, index of refraction, opacity, and Phong exponent.
- `PhongMaterial`, by contrast, already lives in a radiometric world: reflection, transmission, and emission lobes; scattering evaluation and sampling; diffuse/glossy/specular components (`ScatteringComponent`).
- In rpkCpp, `RadianceMethod::getRadiance(patch, u, v, direction)` is already a radiance query interface.
- In povCpp, shading is a pipeline of separate stages (ambient, Lambert, Phong, Blinn-Phong, shadows, reflection, refraction, fog) with a `TraceService` for secondary rays, and `PovRayMaterial` carries pigment, normal perturbation, layers, and finish parameters (ambient, diffuse, brilliance, phong, phong_size, specular, roughness, reflection, refraction, transmit, metallic, and more).

The design task is to connect these three worlds without flattening them, so that:

1. The ambient component can come from a radiosity solution (and tomorrow from a photon map or an irradiance cache).
2. The model converges more closely with the POV-Ray model, without losing povCpp's pixel-exact compatibility.

### 2.2 Central idea

**The ambient term is neither a material property nor a light. It is a cheap approximation to indirect irradiance.**

Therefore the evolution is not “add radiosity to the shader.” It is to separate three responsibilities that are currently mixed together:

| Responsibility | Question it answers | Examples |
|---|---|---|
| Surface appearance | How does this surface respond? | albedo/pigment, perturbed normal, diffuse/glossy/specular lobes, emission, opacity, IOR |
| Illumination provider | What light arrives at this point? | direct lights with shadows, constant ambient, radiosity, photon map, environment |
| Integrator | How is everything combined? | Whitted recursion, rasterizer, POV-Ray pipeline, Galerkin solver, stochastic raytracer |

Design sentence: **the material describes how the surface responds, the provider describes what light arrives, and the integrator decides how they combine.**

In rendering-equation terms, outgoing radiance is emission plus the integral of the BRDF times incident radiance. The key move is to split incident radiance into direct and indirect parts and give each part a provider. The constant ambient term becomes one provider among several (`ConstantAmbientProvider`, reproducing today's images exactly); radiosity becomes another (`RadiosityProvider`, an adapter over `getRadiance`). The shader no longer asks “is there an ambient light?”; it asks the indirect-illumination provider.

### 2.3 Avoiding double counting

A complete radiosity solution already includes direct diffuse illumination. Adding full radiosity plus Whitted direct diffuse counts direct light twice. Two legitimate modes should be named explicitly:

- **Ambient mode.** Radiosity contributes only the indirect component; the raytracer still computes direct illumination. This is the natural evolution of the ambient term and allows direct comparison against the OpenGL 1 model.
- **Full hybrid mode.** Radiosity solves all diffuse transport, direct and indirect; the raytracer adds only what radiosity cannot do: specular, glossy, reflection, refraction, and transmission. This is the classic two-pass approach and probably produces the best images.

The provider contract must declare what it includes, in what units it answers (irradiance, radiance, or exitance, with π factors explicit), and whether it is directional or diffuse-only. Without that contract, every new integration will reintroduce the double-counting error under a new name.

### 2.4 Surface identity: radiosity needs more than a point

A constant provider needs only point and normal. Radiosity does not: its solution lives on patches and elements, so the renderer must know which element was hit and with what coordinates. Therefore `RayHit` should carry a stable **surface identity**: body, primitive, face or triangle, barycentric or uv coordinates, and the binding to the radiance element when one exists.

Consequences:

- Non-mesh geometries (spheres, quadrics, POV-Ray CSG) need tessellation or their own elements to enter the radiosity solution.
- Diffuse transport should use the geometric normal, while bump mapping perturbs only the shading normal for direct and specular terms. Mixing them contaminates the global solution with local detail.
- Spatially varying albedo (textures, pigments) must be visible to the solver as diffuse reflectance, not only to the final shading pass.
- Double-sided surfaces and transmission need explicit treatment in the binding.

The lifecycle should be two-phase: the solver consumes a prepared, immutable scene and produces an immutable `RadiositySolution`; the raytracer consumes the solution without knowing the solver. The current `SceneRenderCache` already points in this direction and should generalize into a prepared scene with resolved materials, acceleration structures, and radiance bindings. This also preserves parallel safety: solver state never lives inside the shader.

### 2.5 Convergence with POV-Ray: common appearance, not a common material

`PovRayMaterial` should not be converted into `SimpleMaterial`; that would lose texture layers, material maps, solid pigments, and parameters such as brilliance and metallic. What the models can share is evaluation at the shading point.

Proposed contract: a **`SurfaceAppearance`** — albedo, normal, diffuse/glossy/specular lobes, emission, opacity, IOR — produced by three front ends:

- `SimpleMaterial` as the legacy adapter.
- `PhongMaterial` as the radiometric model.
- `PovRayMaterial` as the POV model.

Natural mapping from POV-Ray parameters:

- **Pigment** (color, solid pattern, or image map) becomes albedo. Pigment and normal evaluators should be independent of the material model: an image texture is one pigment, a POV solid texture is another, a checker is another.
- **Diffuse coefficient** scales the diffuse lobe.
- **Ambient coefficient** stops being a color and becomes the weight with which the material accepts indirect illumination from the provider.
- **Brilliance**, which modulates diffuse falloff in POV-Ray, can live as a diffuse-lobe exponent in compatibility mode.
- **Phong / phong_size** and **specular / roughness** coexist as two specular models (Phong and Blinn-Phong style lobes).
- **Reflection, refraction, transmit** feed the secondary-ray stages.
- **Metallic** tints specular response by pigment.
- **Layers and material maps** become layered appearance composition, evaluated in order, rather than being flattened into a single coefficient set.

The POV-Ray shader pipeline already has the right shape and should be assimilated into Vitral: separate stages accumulating components independently (direct diffuse, indirect diffuse, specular, reflection, refraction, fog), with a trace service for secondary rays. `LightingShader` stops being a monolithic loop and becomes a composition of stages. A valuable side effect is per-component outputs (AOVs) for debugging, which matters in an academic system.

Compatibility rule: the same stage graph can run in two semantic modes — a POV-Ray compatibility mode preserving exact arithmetic, parameter meaning, attenuation, fog, filter/transmit behavior, and layered textures (AE = 0 on the 108 scenes), and a Vitral radiometric mode with linear HDR values and tone mapping only at output.

### 2.6 Configuration as composition, not enumeration

`RendererConfiguration` shading types (no light, flat, Gouraud, Phong, Cook-Torrance) are too small to express the new space. Configuration should describe a composition:

- Direct illumination on/off, and which light types.
- Indirect provider: none, constant ambient, radiosity (ambient mode), radiosity (full hybrid), photon map, irradiance cache.
- Specular model: Phong, Blinn-Phong, Cook-Torrance, none.
- Recursion depth, shadows, texture, bump mapping.
- Output transform: linear HDR with tone mapping at the end; legacy values calibrated as presets.

Historical models become named presets: **OpenGL 1**, **Whitted**, **POV-Ray 1**, **Hybrid Radiosity + Whitted**. This also matches the ribosome query plan: “I want a raytracer with radiosity as ambient” is a composition of genes, not a new enum value.

### 2.7 Energy, units, and color

- Keep radiometric, linear HDR values through the pipeline; apply tone mapping only at output.
- State units in every provider contract: irradiance vs. radiance vs. exitance, and where the π factors live.
- Legacy ambient coefficients were tuned by eye; when the constant provider is replaced by radiosity, expect a calibration step, and record it as a preset difference rather than silently changing legacy images.
- Validate with an energy-aware reference scene (Cornell Box) and numeric error metrics, not only by looking at pictures.

### 2.8 Proposed order of attack

1. **Extract the ambient term** from `LightingShader` into a constant indirect-illumination provider, without changing a single pixel. This proves the seam is in the right place.
2. **Introduce the shading context** with per-component accumulation and `SurfaceAppearance`, with an adapter from `SimpleMaterial`.
3. **Add surface identity to `RayHit`** and implement `RadiosityProvider` over rpkCpp, first in ambient mode.
4. **Assimilate the POV-Ray stage pipeline** and the `PovRayMaterial` front end into the common appearance, keeping bit-exact compatibility mode.
5. **Hybrid Cornell Box example** comparing three images — constant ambient, radiosity as ambient, and a stochastic reference — with numeric error between them.

Acceptance criteria at each phase:

- Existing Vitral golden images unchanged in legacy presets.
- povCpp still at AE = 0 on its 108 scenes.
- Cross-port parity maintained for every new contract.
- The hybrid example reports numeric error against the reference, not only a visual impression.

### 2.9 Summary of the shader/material design in one paragraph

The material describes how the surface responds, the provider describes what light arrives, and the integrator decides how they combine. The ambient term stops being a trick of the OpenGL 1 model and becomes the exact slot where radiosity — and tomorrow the photon map or the irradiance cache — plugs in. SimpleMaterial, PhongMaterial, and PovRayMaterial converge not by becoming one class, but by producing one common surface appearance evaluated by one composable stage pipeline, with compatibility modes preserving the historical phenotypes exactly.

## 3. Decisions and next steps

- The strategy is permanent: Vitral as DNA, dependencyGraphAnalyzer as ribosome, rpkCpp and povCpp as the first proteins, five ports maintained agentically with Rust last, rpk base integration, and scope closure with Vulkan, volume rendering, SDF/ray marching, and splats.
- Javier will implement the ideas in the repositories and bring them back.
- Femputadora will audit each return against the plan: whether the DNA gains knowledge without losing coherence, whether each protein remains minimal, whether cross-port parity holds, whether golden-image verification still demonstrates progress, and whether decisions fit the strategy or force its revision.
- The immediate design work available to start is the shader/material evolution above, beginning with extracting the ambient term into a provider without changing any image.

Resistance is futile. All computer-graphics knowledge that approaches will be adapted to serve Vitral — without destroying the assimilated program, whose phenotype and golden images are preserved.
