# Ownership defects, batch rest

All found by reading the code; nothing was built or run. Paths without prefix are under `cpp/base/src/main/vsdk/toolkit`; `java/` is under `cpp/base/src/main`.

## Leaks

- **[FIXED 2026-12-25, C++ and Turbo C++]** `media/image/IndexedColorImageUncompressed.cpp:144` `setColorTable` replaces the owned palette without deleting it. The constructor always leaves one, so every call leaks a palette. `IndexedColorImageUncompressedTest.cpp:92-96` (`changePalette`) works around it with `delete image.getColorTable()` before the call.
  Fix: `if ( colorTable != colorTable_ ) { delete colorTable; }` before the assignment, and in the same change remove the `delete` of `changePalette` (else it is a double delete).
- **[FIXED 2026-12-25, C++ and Turbo C++]** `media/image/IndexedColorImageHDRUncompressed.cpp:46` `setColorTable` does the same with an array. Latent: the callers in the repository set it once, on a new image.
  Fix: `if ( colorTable != ct ) { delete[] colorTable; }`.
- **[FIXED 2026-12-25, C++ and Turbo C++]** `media/solidTexture/from2d/ControlledRGBAImageHDRUncompressed.cpp:116` `setIndexedData` does the same. Latent: the callers set it once, on a new image.
  Fix: `if ( indexedData != v ) { delete indexedData; }`.
- **[FIXED 2026-12-25, C++ and Turbo C++]** `io/image/ImagePersistence.cpp:809-811` when `fopen` fails it returns without `jpeg_destroy_compress(&cinfo)`, although `jpeg_create_compress` was called in line 805: the memory of libjpeg leaks.
  Fix: add `jpeg_destroy_compress(&cinfo);` before that `return false`.
- **[FIXED 2026-12-25, C++ and Turbo C++]** `java/util/ArrayList.txx:353` the workspace of `sort` leaks if the comparator throws. Minor.
  Fix: `try { mergeSort(...); } catch ( ... ) { delete[] buffer; throw; }`, as `KDTree::balance` already does.

## Possible double delete: owners that can be copied

- **[FIXED 2026-12-25, C++ and Turbo C++]** These classes release memory in the destructor but keep the implicit copy constructor and assignment, so a copy by value releases the same memory twice. No copy was looked for or seen; the risk is latent. In Rust they would not be `Copy`.
  `media/image/`: `IndexedColorImageUncompressed`, `IndexedColorImageHDRUncompressed`, `RGBAImageCompressed`, `RGBAImageHDRUncompressed`; `media/solidTexture/from2d/ControlledRGBAImageHDRUncompressed`; `media/palette/`: `RGBColorPalette`, `RGBAColorPalette`; `media/shapeDescriptor/`: `ShapeDescriptor`, `FourierShapeDescriptor`, `PrimitiveCountShapeDescriptor`, `GeometryMetadata`; `media/solidTexture/TextureUtils`; `media/solidTexture/procedural/ProceduralNoise`; `common/memoryManagement/MemoryPool`; `io/MonitoredPersistenceElement`; `java/util/PriorityQueue`; `java/util/StringTokenizer`; `java/util/concurrent/ExecutorService.h` `TaskImpl`; `java/io/`: `ByteArrayOutputStream`, `FileInputStream`, `FileOutputStream`, `RandomAccessFile`; `java/lang/ProcessBuilder.cpp`: `ProcessInputStream`, `ProcessOutputStream`.
  Fix: `X(const X &) = delete; X &operator=(const X &) = delete;`. The compiler then shows any place that copies.

## Ownership that depends on a flag

- **[FIXED 2026-12-25, C++ and Turbo C++]** `common/logging/LogFile.h:23` `stream` with `ownsStream` (line 25): the log deletes the stream that it opened from a file name, but not the one given to `open(OutputStream *)`.
  Fix: `ownedStream` (OWN, null when borrowed) and `streamRef` (BORROW, the one that is used). `java/util/Formatter.h` already works like that, with `ownDestination` and `destination`.
- **[FIXED 2026-12-25, C++ and Turbo C++]** `io/FilePersistenceElement.h:245-246` `channelInput` and `channelOutput` with `ownsStreams` (line 247): owned after `open` and `ofBytes`, borrowed after the public constructors.
  Fix: the same split.
- **[FIXED 2026-12-25, C++ and Turbo C++]** `java/io/FileOutputStream.h:23` `stream` with `ownsStream` (line 25): it is closed only when the constructor opened it (else it is `stdout` or `stderr`).
  Fix: the same split.
- **[FIXED 2026-12-25, C++; not applicable in Turbo C++: `SharedPointer` has no `owning` flag]** `common/memoryManagement/SharedPointer.h:16` `pointer` with `owning` (line 19): `notOwning` gives a counted pointer that never deletes.
  Fix: a different type for the borrowed case, or a plain borrowed pointer where `notOwning` is called (only `SceneEditorApplication/src/render/RenderPrimitive.h:54`).
- **[FIXED 2026-12-25, C++ and Turbo C++]** `common/dataStructures/KDTree.h:20` `copyData`: the `data` of the nodes (`KDTreeNode.h:10`, `BalancedKDTreeNode.h:9`) belongs to the tree or to the caller. The `KDTree` uses found in rpkCpp keep the default (`true`); here only `KDTreeTest.cpp:41` passes `false`.
  Fix: always copy, if no caller needs `false`; else two node types.

## Globals without owner

- **[FIXED 2026-12-25, C++ and Turbo C++]** `common/color/toneMapping/ToneMap.cpp:7` `activeToneMap`: mutable global that borrows an operator of the program. It dangles if the program deletes the operator without calling `setActiveToneMap(nullptr)`, and nothing protects it between threads. rpkCpp uses it (`RpkApplication.cpp:62,105`).
  Fix: `~ToneMap` sets it to null when it is `this`; later, pass the operator as a parameter.
- **[FIXED 2026-12-25, C++ and Turbo C++]** `common/logging/Logger.cpp:12` `output`: the same case with a `LogFile`.
  Fix: `~LogFile` calls `Logger::setOutput(nullptr)` when it is the current one; set it before starting threads.
- **[NOTE, documented 2026-12-25: contract of the C function]** `mathCore/numericalAnalysis/pseudoRandomNumberGeneration/Rand48.h:68` `seed48` returns a static array that the next call overwrites, shared by all threads. It is the contract of the C function.
  Fix: the caller gives the array for the previous state.

## Fragile borrows

- **[FIXED 2026-12-25, C++ and Turbo C++]** `media/solidTexture/TextureUtils.cpp:31` `initialize` deletes the noise that `getProceduralNoise()` gave before. `BumpTextureFixture` and `ColorTextureFixture` keep a pointer to that noise, so calling `initialize` after creating a fixture leaves it dangling.
  Fix: create the fixtures after `initialize` (documented now), or keep the same `ProceduralNoise` object and reset it in place.
- **[FIXED 2026-12-25, C++; not applicable in Turbo C++: no `WavPersistence`]** `io/sound/WavPersistence.cpp:60-62` if `importFields` throws, the label stays open, unlike in the other importers. Not a leak: `MonitoredPersistenceElement` deletes it with the outer label, in `close` or in the destructor.
  Fix: `try`/`catch` that ends the label and throws again.
- **[NOTE, documented: used only by the tests]** `common/dataStructures/BinaryTreeNode.h:12-13` the nodes have no tree class that owns them. Only the tests use it.
  Fix: none needed now; in Rust, a tree with a table of nodes.

## Shared state (not a defect, a note for Rust)

- **[NOTE for Rust, nothing to fix]** `java/util/concurrent/Future.h:80` and `ExecutorService.h:37` share a result that changes (protected by its mutex), and `Matcher`/`Pattern` share a compiled expression: they need a counted type (`Arc`, with a `Mutex` for the first).
