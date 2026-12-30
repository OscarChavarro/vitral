# Vulkan 1.4 in the C++ port

The GPU renders the scenes of Vitral with the images of the CPU raytracer, and
is available in the example programs, in the Scene Editor and to other
projects. The module is `cpp/vulkan14`, optional, only in C++. How it works,
what it traces and how it is verified is in [vulkan.md](../vulkan.md). This
document keeps the rules for whoever changes it and what is pending.

## Rules

- `cpp/vulkan14` depends on `vitral_base` and the Vulkan SDK. No header of
  `base` includes Vulkan. Without the SDK, CMake skips the module with a
  message and the rest is built. The other ports have no trace of it.
- Shaders are sources in `etc/vulkanShaders`, compiled at build time. No SPIR-V is
  committed.
- **A geometry module mirrors one class of Vitral**: same name, same local
  coordinates, same algorithm. It knows nothing about materials, and takes the
  interval of `t` and the exclusions from the caller. If an integrator needs a
  change in it, the defect is in the interface: do not fork it.
- An integrator has its own shaders in `integrators/<name>`, or in its own
  project, and includes the geometry modules.
- A new geometry needs its module, its packer, its case in
  `geometryDispatch.glsl` and a differential test against the CPU: hits,
  crossings and classification, with grazing rays and rays from inside.
- **Similarity limits are frozen** (`similarityThresholds.txt`). To loosen one,
  look at the difference image and write the reason.
- No claim about speed without a table against the CPU with all its threads.

## Limits

- The measurements and the similarity checks are of Linux with an NVIDIA card.
  On macOS the example programs choose MoltenVK (`moltenVkDriver.sh`), with
  `gpu-compute`; there is no record of the similarity check there. Windows has
  not been tried.
- Subclasses of `ImplicitSolid` written in C++ have no shader.
- An edited scene is uploaded whole.
- The GTK 4, framebuffer and kernel variants of the Scene Editor have no GPU
  mode.

## Future work

1. **Review of the similarity limits by a person.** Run `checkSimilarity.sh` and
   `compareImages.sh` of `VulkanWhittedRaytracer`, look at the sheets, and
   accept or tighten each limit.
2. **macOS and Windows.** Run the tests of `cpp/vulkan14` and `checkSimilarity.sh`
   in `gpu-compute` with MoltenVK, and on Windows; record the limits that
   differ.
3. **Incremental update.** When only placements change, update the instances and
   refit the top level (`VulkanTopLevelAccelerationStructureBuilder` and
   `VulkanComputeAccelerationStructure::cmdUpdateInstances` can do it) instead
   of rebuilding `VulkanPreparedScene`. Check: the image after an edit is the
   one of a complete rebuild.
4. **GPU mode in the GTK 4 editor**, which has no 2D canvas to show the image.
5. **A native Metal layer for macOS**, over the same records and contracts. The
   names of the options already speak of the GPU and not of Vulkan
   ([gpuCommonOptions.md](../gpuCommonOptions.md)).
6. **Implicit solids of the user**: a way for a subclass of `ImplicitSolid` to
   give its GLSL function. Until then it is traced as polygons, or refused.
