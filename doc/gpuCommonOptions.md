# Common options of the programs that use the GPU

The programs built on Vitral that compute on a GPU name their options as this
document says. The names speak of the GPU and not of an API (Vulkan today),
so that another one can come later. A program declares only those that do
something in it, with the package of
[commandLineOptions.md](commandLineOptions.md).

| Option | Values | Default | Meaning |
|---|---|---|---|
| `--gpu` | flag | off | Compute on the GPU, without a window |
| `--gpu-stages` | `radiance` \| `raytracing` \| `all` | `all` | The stages of the program that `--gpu` moves to the GPU |
| `--gpu-precision` | `single` \| `double` | `single` | Number type of the shaders |
| `--gpu-method` | `gpu-compute` \| `rtx` | `gpu-compute` | How the shaders find the faces that a ray hits |
| `--gpu-device` | index or name | the best one | The device |
| `--gpu-memory-limit` | MB | what is free | Refuse tables that need more |
| `--gpu-solution-transfer` | `auto` \| `cpu` \| `gpu` | `auto` | Where the solution of a radiance method on the GPU stays |

rpkCpp has all of them. povCpp (`--vulkan`, `--vulkan=double`)
and the Scene Editor (`--gpu-raytracing-method`) still have their own names.

## Semantics

- **Nothing falls back to the CPU.** A build without the GPU module, a machine
  without a device, a device without what the options ask for, or a method or
  scene that the GPU does not have ends with a message that names it. The
  options exist in every build.
- **Stages.** `all` moves the stages that have a GPU version; the program
  says which ones stay on the CPU. A stage that is named and has no GPU
  version is an error.
- **Precision.** `double` computes as the CPU and aims at its image; it is for
  validation, because consumer GPUs have few double precision units. `single`
  gives isolated different pixels, which each program measures.
- **Method.** `gpu-compute` walks the hierarchy in the shader and runs on any
  Vulkan 1.4 device. `rtx` uses ray queries (`VK_KHR_ray_query`).
- **Device.** An index is the one of the Vulkan loader (`vulkaninfo
  --summary`). A name is any part of the device's, in upper or lower case. By
  default software devices (llvmpipe) are not used; naming one uses it, when it
  has Vulkan 1.4.
- **Memory.** The size of a table is known before it is created. The tables of a
  radiosity solve grow while it runs, so they are checked each time. When
  they do not fit, the program ends with the bytes that it needs and those
  that are available. Without `--gpu-memory-limit`, what is available comes
  from the driver (`VK_EXT_memory_budget`), or is the memory of the device
  where the driver does not tell. The limit is for the tables; the allocator
  takes memory from the driver in blocks of 128 MB, so a small scene commits
  more than its tables.
- **Solution transfer.** With `cpu`, each iteration of the radiance method copies
  its solution to the CPU. With `gpu` it stays on the device, where the raytracing
  method reads it; what needs it on the CPU copies it once, and the log says so.
  `auto` is `gpu` when the raytracing method reads it on the device, and `cpu`
  otherwise. The results are the same. Giving the option without a radiance
  method on the GPU is an error.

## In Vitral

`VulkanSession` has them: `setDeviceSelector`, `setMemoryLimit`,
`getMemoryCapacity`, `hasMemoryFor` and `getMemoryUsage`, whose
`VulkanDeviceMemoryUsage` gives the requested and committed bytes, now and at
most. `VulkanTableBuffers`, `VulkanSceneBuffers` and
`VulkanPlanarFaceAccelerationStructure` give the bytes that they need
(`getRequiredBytes`). `VulkanComputeDevice` picks the precision and the method.
