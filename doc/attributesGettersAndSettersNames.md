# Names of attributes, getters and setters

The rule for every class of the four ports (`java`, `cpp`, `turboc`,
`typescript`), and the script that checks it, `scripts/checkAttributeNames.py`.

The names matter because the generic editor finds the accessors from them: the
control specification `"double;bottomRadius;(0, INFINITE)"` of an `Entity`
implies `getBottomRadius()` and `setBottomRadius(double)`.

## Rules

1. An attribute is in camelCase, without `_` at its start or end and without
   snake_case. It has more than two letters, except for the names of "Exceptions".
2. Its name says what it holds: `height` and not `h`, `bottomRadius` and not `r1`.
3. Its accessors are `getX()` and `setX(value)`, with the name of the attribute,
   and the parameter of the setter is called `value`. A boolean may have `isX()`
   or `hasX()`.
4. The name is the same in every port. Java is the reference.
5. Constants may be in UPPER_CASE.
6. In C++, a pointer to memory of another owner ends in `Ref`, and its getter does
   not have that suffix.

## Exceptions

All of them are written in `scripts/checkAttributeNames.py`; a new one goes there,
with its reason.

- **E1, value types**: vectors, colors, pixels, `Complex`, quaternions and
  matrices. Their accessors have the name of the component (`x()`, `r()`), so C++
  stores `x_` and TypeScript `xv`.
- **E2, short names with a meaning**: `x`, `y`, `z`, `w`, `u`, `v` (coordinates),
  `id`, `up`, `gl` (the OpenGL context) and `to` (the pair of `from`).
- **E3, emulation of APIs of others**: `src/main/java`, `src/main/jackson`,
  `src/main/org` and `src/main/com` of the ports that are not Java.
- **E4, established notation**:
  - the records of [MANT1988], chapter 15 (`va`, `vb`, `v`, `f`, `cl`, `e`);
  - the plane `a b c d` (`InfinitePlane`);
  - the parameter `t` of a ray (`Ray`, `Intersection`, `RayCrossing`,
    `RayBoundary`, `CsgRayEventGroup`, `CsgSegmentEvent`, `VoxelVolume`);
  - the weights `kd` and `ks`, which are columns of the material files and uniforms
    of the shaders;
  - the records of the MD2 format (`s`, `t`, `st`);
  - the state `h` of SHA-1;
  - `A`, `B` and `C` of `Jacobian` (TypeScript only).
- **E5, immutable records**, whose accessors have the name of the component, as the
  records of Java (`epsilon()`, `status()`): `PolyhedralBoundedSolidNumericPolicy`
  and `_PolyhedralBoundedSolidFace.PointInsideResult`. C++ stores `epsilon_`.
- **Accessors that are views** and do not return the attribute of their name:
  `get*Reference`, `getRaw*`, `get*Enum`, aliases (`WidgetDialog.getChildren`), the
  current state of a gizmo against its configured value (`RayGizmo`,
  `InfinitePlaneGizmo`), read-only and writable views of buffers, and values that
  are computed. The list is `ACCESSOR_EXEMPTIONS` of the script.
- **External formats keep their names**: the arguments of the MCP tools
  (`scene.add_cone` takes `baseRadius`), the keys of JSON files, such as the `"t"` of
  the dump of the Appel algorithm, and the short keys of the change object of
  `SimpleMaterial.ts` (`ior`).

Renaming a private attribute of a `Serializable` class breaks the Java objects
serialized before. That is accepted: no `readObject` is written for compatibility.

## Names in use

Names that are not obvious, or that a reader of the literature would look for with
another one:

| Class | Attributes |
|---|---|
| `Sphere` | `radius`, `radiusSquared` |
| `Cone` | `bottomRadius`, `topRadius`, `height` |
| `Camera` | `position`, `frontWithScale` |
| `RayHit` | `point`, `normal`, `tangent`, `ray`, `storeRay`, `hitDistance`, `hitDistanceKnown`, `requiredDetailMask` |
| `Triangle` and the triangles of the triangulators | `point0`, `point1`, `point2` (indexes) |
| `TriangleMesh` | `triangleIndexes` |
| `FunctionalExplicitSurface` | `tesselationHintX/Y`, `minXBound`...`maxZBound`, `internalTriangleMesh` |
| `ParametricBiCubicPatch` | `geometryMatrixX/Y/Z`, `sParameterMatrix`, `tParameterMatrix`, `sDerivativeParameterMatrix`, `tDerivativeParameterMatrix`, `basisMatrix`, `transposedBasisMatrix`, `coefficientMatrixX/Y/Z` |
| `SimpleBody` | `material`, `texture`, `normalMapRgb` |
| `SimpleBodyGroup` | `rotationInverse` |
| `SimpleScene` | `simpleBodies`, `lights`, `backgrounds`, `cameras` |
| `FixedBackground`, `CubeMapBackground` | `image`, `images` |
| `SimpleMaterial` | `phongExponent` |
| `AnimationEvent` | `time` |
| `RasterTileArea` | `startX`, `startY`, `width`, `height` |
| `ParallelRaytracer` | `openGlDepthRangeNear`, `openGlDepthRangeFar` |
| `KeyEvent` | `unicodeId` |
| `RotateGizmo`, `ScaleGizmo`, `TranslateGizmo` | `transformationMatrix`; the last two also `elements` |
| `CameraControllerOrbiter`, `CameraControllerAquynza` | `deltaMovement` |
| `ViewportWindow`, `WidgetDialog`, `WidgetButtonGroup` | `border`, `widgetElementList`, `commands` |
| `GeometryMetadata` | `filename`, `descriptors` |
| `SimpleCorridorSample` | `width`, `widthTiles`, `length`, `lengthTiles`, `height`, `heightTiles` |

## The guard

```bash
python3 scripts/checkAttributeNames.py [--csv] [--all] [repositoryRoot]
```

It reads the classes of the ports with a scanner of braces and parentheses, not
with a parser: several names in one declaration and the parameter properties of
TypeScript are found. It leaves out `cpp/x86_64_smp_kernel`, which has conventions of
its own. `--all` adds the testsuites, and `--csv` writes every finding with the
exception that covers it. It ends with 1 when there is a violation:

| Problem | Meaning |
|---|---|
| `P` | `_` at the start |
| `S` | `_` at the end |
| `N` | snake_case |
| `C` | One or two letters |
| `M` | A trivial getter `getX()` that returns an attribute with another name |

It runs in:

- Gradle: the task `verifyAttributeNames`, on which `check` depends;
- npm: `npm run check:names`, part of `npm run lint`.

`EntityControlSpecificationsTest` (`java/base`, `typescript/base`) checks that each
control specification has its accessors.
