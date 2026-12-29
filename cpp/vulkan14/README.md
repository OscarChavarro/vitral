# vitral_vulkan14

Vulkan 1.4 support layer for vitral: device context, memory, buffers,
images, descriptor sets, graphics and ray tracing pipelines, acceleration
structures (hardware, and a software BVH for compute shaders), swap chain and
frame loop. This core knows nothing about any
application model (no scene, material or camera class): applications map
their own data onto these building blocks, the way the OpenGL4 module is used
by the vitral OpenGL testsuite. Over it, the packages `session`,
`preparedScene`, `simpleRaytracer` and `simpleRaymarcher` render the scenes of vitral on the GPU
with the images of the raytracer of the CPU: see
[doc/vulkan.md](../../doc/vulkan.md).

It is built where CMake finds the Vulkan 1.4 SDK (the loader and `glslc`),
and skipped with a message elsewhere. Only the C++ port has it.

- C++11, global namespace, one class per file (file name = class name),
  header guards `__VULKAN_CLASS_NAME__`, no `#pragma`.
- No STL: containers, strings, locks and files come from vitral's `java::`
  layer (`java::ArrayList`, `java::HashMap`, `java::String`,
  `java::ReentrantLock`, `java::FileInputStream`). Unsigned integer helpers
  that would come from `<algorithm>` / `<bit>` are in
  `common/VulkanUnsignedMath`.
- Explicit `new` / `delete` ownership, documented on each method that
  returns a new object; no smart pointers.
- Free functions are static methods of a class (`VulkanBuffers`,
  `VulkanImages`, `VulkanShaders`, ...).
- Errors are reported through `VulkanError::checkResult` (macro
  `VULKAN14_CHECK`), with an optional hook to redirect them.

Depends on `vitral_base` and the Vulkan SDK only; GLFW (or any other
windowing layer) is needed just to create the `VkSurfaceKHR` given to
`VulkanSwapChainFrames`.

## Packages

All classes live under `src/main/vsdk/toolkit/render/vulkan14/`.

| Package | Purpose | Main classes |
|---|---|---|
| `context` | Instance, physical device selection, logical device and queues from a list of required / optional layers, extensions and feature structs; extension queries per device; portability (`VK_KHR_portability_enumeration` always optional, `VK_KHR_portability_subset` on request) | `VulkanContext`, `VulkanContextCreateInfo`, `VulkanPortabilitySubset` |
| `debug` | Object names and command labels (`VK_EXT_debug_utils`), result checking | `VulkanDebugUtil`, `VulkanError` |
| `memory` | Resource allocator: buffers, images and textures with their memory, staging uploads | `VulkanResourceAllocator`, `VulkanResourceAllocatorDma` |
| `memory/memoryLowLevelAllocator` | Device memory blocks sub-allocated with a range allocator | `VulkanDeviceMemoryAllocator`, `VulkanDeviceMemoryUsage` (bytes held and their peak), `VulkanMemAllocator`, `VulkanRangeAllocator` |
| `memory/memoryCopy` | Staging buffers for host to device copies | `VulkanStagingMemoryManager` |
| `resource` | Handles returned by the allocator | `VulkanBufferResource`, `VulkanImageResource`, `VulkanTextureResource`, `VulkanAccelKHRResource` |
| `buffer` | Buffer create infos, device addresses, sub-allocation of large buffers | `VulkanBuffers`, `VulkanBufferSubAllocator` |
| `image` | Image create infos and layout barriers, offscreen color / depth targets, read back of an image to a vitral `RGBImageUncompressed` | `VulkanImages`, `VulkanOffscreenRenderTarget`, `VulkanImageReader` |
| `samplers` | Shared sampler objects keyed by their state | `VulkanSamplerPool` |
| `command` | Short lived command buffers submitted and waited | `VulkanCommandPool` |
| `descriptorSets` | Descriptor set layout / pool / writes from a list of bindings; push descriptor layouts (`createPushLayout`, for `vkCmdPushDescriptorSet`, core in Vulkan 1.4) | `VulkanDescriptorSetBindings` |
| `shader` | SPIR-V loading from search paths, shader modules | `VulkanSpirvReader`, `VulkanShaders` |
| `pipeline` | Graphics pipeline state and generator (dynamic rendering), fullscreen triangle pass (input image as a push descriptor) | `VulkanGraphicsPipelineGeneratorCombined`, `VulkanFullscreenPass` |
| `dynamicRendering` | Attachment infos and `Barrier2` transitions for `vkCmdBeginRendering` | `VulkanRenderingAttachments` |
| `swapChain` | Swap chain images and semaphores; per image command buffers, fences, depth buffer and present | `VulkanSwapChain`, `VulkanSwapChainFrames` |
| `bottomLevelAccelerationStructure` | BLAS inputs (triangles or AABBs) and batched builds with compaction | `VulkanBlasInput`, `VulkanBlasBuilder`, `VulkanAccelerationStructures` |
| `topLevelAccelerationStructure` | TLAS from instances (transform, BLAS, custom index, mask, hit group offset); build or refit | `VulkanTlasInstance`, `VulkanTopLevelAccelerationStructureBuilder` |
| `rayTracing` | Extension entry points, BLAS / TLAS ownership, ray tracing pipeline builder, shader binding table | `VulkanRaytracingBuilderKhr`, `VulkanRayTracingPipelineBuilder`, `VulkanShaderBindingTable` |
| `computeRayTracing` | Ray tracing without ray tracing extensions: two level acceleration structure (BLAS per triangle mesh, TLAS over `VulkanTlasInstance`) built by vitral (`BinnedSahHierarchy`, `BinnedSahInstanceHierarchy`), flattened to `std430` storage buffers and traversed by `etc/vulkanShaders/computeShaders/computeAccelerationStructure.glsl`; optional traversal counters | `VulkanComputeAccelerationStructure`, `VulkanBvhNode`, `VulkanComputeTraversalCounters` |
| `session` | The device, allocator, command pool and pipeline cache that a program without its own setup needs (`loadPipelineCache` and `savePipelineCache` keep the compiled shaders in a file); images traced by groups of rows and read back to the memory of the CPU; work cut into timed submissions, and buffers that grow | `VulkanSession`, `VulkanRowSubmitter`, `VulkanReadbackBuffer`, `VulkanTimedCommands`, `VulkanGrowingBuffer` |
| `preparedScene` | The scene of the CPU as flat tables: placed geometries, constructive solids and hierarchies, with a packer for each class of geometry (its GLSL module is in `etc/vulkanShaders/geometry`) | `VulkanPreparedScene`, `VulkanGeometryPackers`, `VulkanSceneBuffers`, `VulkanSceneAccelerationStructure` |
| `galerkin` | Links of a Galerkin solve (shadow rays, form factors, error and oracle), in groups that are computed while the host stores the previous one, and its light transport over the links and the radiance that the device keeps: `QueuedLinkEvaluator` and `QueuedLightTransport` of `cpp/base` | `VulkanLinkEvaluator`, `VulkanLightTransport` |
| `solidTexture` | Tables of noise, sine, color maps, palettes and images of the solid textures, for `etc/vulkanShaders/solidTexture` | `VulkanSolidTextureTables` |
| `simpleRaytracer` | `SimpleRaytracer` on the GPU, with hardware ray tracing or compute shaders | `VulkanSimpleRaytracer`, `VulkanShadingTables` |
| `simpleRaymarcher` | `SimpleRaymarcher` on the GPU: raymarching of signed distances in compute shaders (`etc/vulkanShaders/sdf`) | `VulkanSimpleRaymarcher` |
| `crt` | Simulated calligraphic CRT: phosphor decay, beam deposit and tube optics for the frames of `CrtDisplay` (`cpp/base`, `vsdk/toolkit/media/crt`), in a window or without one; its shaders are in `etc/vulkanShaders/crt` | `VulkanCrtRenderer` |
| `common` | Alignment and unsigned integer helpers | `VulkanAlignmentUtils`, `VulkanUnsignedMath` |

The ray tracing packages (`bottomLevelAccelerationStructure`,
`topLevelAccelerationStructure`, `rayTracing`, `computeRayTracing`) and the
ones of the scene (`session`, `preparedScene`, `simpleRaytracer`, `simpleRaymarcher`, `galerkin`) use the
other ones, never the other way around, so they can become a separate
library. `scripts/checkVulkanCoreDependencies.sh` checks it (includes,
symbols, and a link of the core objects alone).

## Typical uses

Offline ray tracing (no window, no swap chain extension):

1. `VulkanContext` with the acceleration structure, ray tracing pipeline and
   deferred host operations extensions; after `initDevice`,
   `VulkanRayTracingExtensions::load(context)` (the context does not load
   extension entry points).
2. `VulkanResourceAllocatorDma` for the scene buffers;
   `VulkanBlasInput::fromTriangles` / `fromAabbs` per geometry,
   `VulkanRaytracingBuilderKhr::buildBlas`, then
   `VulkanTopLevelAccelerationStructureBuilder` with the instances.
3. `VulkanOffscreenRenderTarget` (RGBA32F storage image).
4. `VulkanRayTracingPipelineBuilder` (stages, groups in ray generation /
   miss / hit order, set layouts, push constants, recursion depth) and
   `VulkanShaderBindingTable::create`. Descriptors that change per frame or
   per resize (TLAS, output image) fit a push descriptor set
   (`VulkanDescriptorSetBindings::createPushLayout`); small per frame data
   such as the camera fits the 256 bytes of push constants that Vulkan 1.4
   guarantees.
5. Record `cmdTraceRays` in a `VulkanCommandPool` command buffer, submit,
   and `VulkanImageReader::readColor` to get an image vitral can save.

Interactive display: the same, plus `VulkanSwapChainFrames` on the window
surface and a `VulkanFullscreenPass` that samples the offscreen image
(`VulkanRenderingAttachments::cmdTransitionStorageImageForSampling` between
the two passes).

Ray tracing on a device without `VK_KHR_ray_tracing_pipeline` (NVIDIA
Pascal, MoltenVK), core Vulkan 1.4 only:

1. `VulkanContext` without ray tracing extensions;
   `VulkanPortabilitySubset::requestOptional` on the create info (required by
   the specification on MoltenVK, a no-op elsewhere).
   `VulkanRayTracingExtensions::load(context)` loads nothing on such a
   device, so the application can call it unconditionally.
2. `VulkanComputeAccelerationStructure`: `addTriangleMesh` per mesh,
   `build` with the same `VulkanTlasInstance` list as the hardware TLAS, and
   `cmdUpdateInstances` in the frame command buffer when the transforms
   change.
3. A compute shader that includes `computeAccelerationStructure.glsl` (with
   its `CAS_*` bindings) and calls `casTraceClosest` / `casTraceAny`; it
   writes the same offscreen storage image, so presentation and read back do
   not change.

A raster application uses `VulkanGraphicsPipelineGeneratorCombined` with
`VulkanSwapChainFrames::cmdBeginRendering` (or an offscreen target as color
attachment) and the same allocator and descriptor classes.

`cpp/testsuite/Vulkan14Examples/VulkanWhittedRaytracer` is the reference user
of the module; `cpp/testsuite/Vulkan14Examples/CrtSimulator` is a raster /
compute user with images that keep their contents between frames.

## Tests

`cpp/vulkan14/src/test` compares each geometry with the CPU over sets of rays
(closest hit, any hit, crossings and classification, in single and double
precision), and whole images and depth buffers. They skip themselves without
a device:

```bash
cd cpp/build/vulkan14 && ctest -j 8
```

`cpp/testsuite/Vulkan14Examples/VulkanWhittedRaytracer/scripts/checkSimilarity.sh`
compares all the scenes of `etc/geometry/mitscenes`.
