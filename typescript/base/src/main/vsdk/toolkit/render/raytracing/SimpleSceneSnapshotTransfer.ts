import { ObjectGraphTransfer, type TransferableClass } from "../../../../java/concurrent/ObjectGraphTransfer.js";
import type { WorkerTransferValue } from "../../../../java/concurrent/WorkerProtocol.js";
import type { ArrayAllocator } from "../../common/memoryManagement/ArrayAllocator.js";
import type { Geometry } from "../../environment/geometry/Geometry.js";
import { ArrayList } from "../../../../java/util/ArrayList.js";
import { Collections } from "../../../../java/util/Collections.js";
import { ColorRgb } from "../../common/color/ColorRgb.js";
import { CircularArrayList } from "../../common/dataStructures/CircularArrayList.js";
import { Matrix4x4d } from "../../mathCore/linealAlgebra/Matrix4x4d.js";
import { Vector3Dd } from "../../mathCore/linealAlgebra/Vector3Dd.js";
import { CubeMapBackground } from "../../environment/background/CubeMapBackground.js";
import { SphereMapBackground } from "../../environment/background/SphereMapBackground.js";
import { FixedBackground } from "../../environment/background/FixedBackground.js";
import { SimpleBackground } from "../../environment/background/SimpleBackground.js";
import { Camera } from "../../environment/camera/Camera.js";
import { CameraSnapshot } from "../../environment/camera/CameraSnapshot.js";
import { ParametricCurve } from "../../environment/geometry/curve/ParametricCurve.js";
import { NurbsCurve } from "../../environment/geometry/curve/nurbs/NurbsCurve.js";
import { _NurbsCurveData } from "../../environment/geometry/curve/nurbs/_NurbsCurveData.js";
import { NurbsSurface } from "../../environment/geometry/surface/nurbs/NurbsSurface.js";
import { _NurbsSurfaceData } from "../../environment/geometry/surface/nurbs/_NurbsSurfaceData.js";
import { BSplineBasis } from "../../mathCore/numericalAnalysis/bspline/BSplineBasis.js";
import { RangedArray } from "../../common/dataStructures/RangedArray.js";
import { RangedArray2D } from "../../common/dataStructures/RangedArray2D.js";
import { RangedArray2DOfDoubles } from "../../common/dataStructures/RangedArray2DOfDoubles.js";
import { RangedArrayOfDoubles } from "../../common/dataStructures/RangedArrayOfDoubles.js";
import { RangedArrayOfInts } from "../../common/dataStructures/RangedArrayOfInts.js";
import { Triangle } from "../../environment/geometry/element/Triangle.js";
import { Vertex } from "../../environment/geometry/element/Vertex.js";
import { FunctionalExplicitSurface } from "../../environment/geometry/surface/FunctionalExplicitSurface.js";
import { InfinitePlane } from "../../environment/geometry/surface/InfinitePlane.js";
import { ParametricBiCubicPatch } from "../../environment/geometry/surface/ParametricBiCubicPatch.js";
import { TriangleMesh } from "../../environment/geometry/surface/TriangleMesh.js";
import { TriangleMeshGroup } from "../../environment/geometry/surface/TriangleMeshGroup.js";
import { BinnedSahHierarchy } from "../../environment/geometry/boundingVolumeHierarchy/BinnedSahHierarchy.js";
import { BinnedSahTriangleHierarchy } from "../../environment/geometry/boundingVolumeHierarchy/BinnedSahTriangleHierarchy.js";
import { GridTriangleHierarchy } from "../../environment/geometry/boundingVolumeHierarchy/GridTriangleHierarchy.js";
import { GridSpatialIndex } from "../../environment/geometry/spatialIndex/GridSpatialIndex.js";
import { Arrow } from "../../environment/geometry/volume/Arrow.js";
import { Box } from "../../environment/geometry/volume/Box.js";
import { Cone } from "../../environment/geometry/volume/Cone.js";
import { Sphere } from "../../environment/geometry/volume/Sphere.js";
import { Torus } from "../../environment/geometry/volume/Torus.js";
import { Prism } from "../../environment/geometry/volume/Prism.js";
import { QuadMesh } from "../../environment/geometry/surface/QuadMesh.js";
import { Vector2Dd } from "../../mathCore/linealAlgebra/Vector2Dd.js";
import { VoxelVolume } from "../../environment/geometry/volume/VoxelVolume.js";
import { PolyhedralBoundedSolid } from "../../environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { _PolyhedralBoundedSolidEdge } from "../../environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.js";
import { _PolyhedralBoundedSolidFace } from "../../environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.js";
import { _PolyhedralBoundedSolidHalfEdge } from "../../environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.js";
import { _PolyhedralBoundedSolidLoop } from "../../environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.js";
import { _PolyhedralBoundedSolidVertex } from "../../environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.js";
import { AmbientLight } from "../../environment/light/AmbientLight.js";
import { DirectionalLight } from "../../environment/light/DirectionalLight.js";
import { PointLight } from "../../environment/light/PointLight.js";
import { SpotLight } from "../../environment/light/SpotLight.js";
import { MicroFacetedMaterial } from "../../environment/material/MicroFacetedMaterial.js";
import { SimpleMaterial } from "../../environment/material/SimpleMaterial.js";
import { SimpleBody } from "../../environment/scene/SimpleBody.js";
import { AffinePlacement } from "../../environment/scene/AffinePlacement.js";
import { PlanarHalfSpace } from "../../environment/geometry/volume/PlanarHalfSpace.js";
import { QuadricSurface } from "../../environment/geometry/volume/QuadricSurface.js";
import { PolynomialSurface } from "../../environment/geometry/volume/PolynomialSurface.js";
import { BlobComponent } from "../../environment/geometry/volume/BlobComponent.js";
import { BlobSolid } from "../../environment/geometry/volume/BlobSolid.js";
import { HeightFieldBlock } from "../../environment/geometry/volume/HeightFieldBlock.js";
import { HeightFieldSolid } from "../../environment/geometry/volume/HeightFieldSolid.js";
import { SubdividedBezierPatchNode } from "../../environment/geometry/surface/SubdividedBezierPatchNode.js";
import { SubdividedBezierPatch } from "../../environment/geometry/surface/SubdividedBezierPatch.js";
import { SimpleSceneSnapshot } from "../../environment/scene/SimpleSceneSnapshot.js";
import { CsgBody } from "../../environment/scene/csg/CsgBody.js";
import { CsgBodyOperand } from "../../environment/scene/csg/CsgBodyOperand.js";
import { CsgPlacedExpression } from "../../environment/scene/csg/CsgPlacedExpression.js";
import { CsgTree } from "../../environment/scene/csg/CsgTree.js";
import { IndexedColorImageUncompressed } from "../../media/image/IndexedColorImageUncompressed.js";
import { NormalMap } from "../../media/image/NormalMap.js";
import { NormalMapTexture } from "../../media/image/NormalMapTexture.js";
import { RGBAImageCompressed } from "../../media/image/RGBAImageCompressed.js";
import { RGBAImageUncompressed } from "../../media/image/RGBAImageUncompressed.js";
import { RGBImageUncompressed } from "../../media/image/RGBImageUncompressed.js";
import { _AlgebraicExpressionVariableNode } from "../../mathCore/symbolicAlgebra/_AlgebraicExpressionVariableNode.js";
import { _AlgebraicExpressionConstantNode } from "../../mathCore/symbolicAlgebra/_AlgebraicExpressionConstantNode.js";
import { RGBColorPalette } from "../../media/palette/RGBColorPalette.js";
import { _AlgebraicExpressionBinaryOperatorNode } from "../../mathCore/symbolicAlgebra/_AlgebraicExpressionBinaryOperatorNode.js";
import { _AlgebraicExpressionUnaryOperatorNode } from "../../mathCore/symbolicAlgebra/_AlgebraicExpressionUnaryOperatorNode.js";
import { AlgebraicExpression } from "../../mathCore/symbolicAlgebra/AlgebraicExpression.js";
import { Quaterniond } from "../../mathCore/linealAlgebra/Quaterniond.js";

/**
Carries a `SimpleSceneSnapshot` to the workers of a `ParallelRaytracer`, which
rebuild it with `decodeSimpleSceneSnapshot` (see `ObjectGraphTransfer`, and
`ParallelRaytracer` about why a worker can not use the owner's snapshot).

The list below names the classes of everything a scene of the toolkit can
hold: bodies with their geometries (and the data structures inside them),
materials, images, lights, backgrounds and the camera snapshot. Both sides
build the same list from this module, so the indexes agree. The listeners of
an `Entity` (a Java `transient` field, pointing to objects of the GUI) are not
carried.

Shared bulk data: the arrays an object allocates through its `ArrayAllocator`
are shared with the workers, not copied, when the owner built the scene with a
`SharedArrayAllocator`; the rest of the graph is copied. Expected to be
shared:
  - `TriangleMesh`: vertex positions, normals, binormals, tangents, colors and
    texture coordinates, triangle indexes and triangle normals.
  - Acceleration structures: `BinnedSahHierarchy` nodes (`nodeBounds`,
    `nodeLinks`) and `primitiveOrder`, `BinnedSahTriangleHierarchy`
    `leafVertices`, and the frozen arrays of `GridSpatialIndex`.
  - Images (`RGBImageUncompressed`, `RGBAImageUncompressed`,
    `IndexedColorImageUncompressed`, `RGBImageFloatUncompressed`),
    `ZBuffer`, `NormalMap`, the heights of `HeightFieldSolid` and the slices
    of `VoxelVolume`.
Copied, as they are small or not typed arrays: the vertex selections of a
`TriangleMesh`, the fixed boxes of the structures (`vertexBounds`,
`preparedBounds`), the triangle boxes of `GridTriangleHierarchy`, the
half-edge graph of `PolyhedralBoundedSolid`,
the matrices, materials, lights and the camera. `encodeSimpleSceneSnapshot`
with `requireSharedFromBytes` fails if an array of at least that size is not
shared (the strict mode of `ObjectGraphTransfer`). A worker reads the shared
arrays and must not write them: the snapshot is frozen once prepared (see
`SimpleSceneSnapshot`).
*/
/// OWN: object of this module, made on the first use; lives as long as the program
let transfer: ObjectGraphTransfer | null = null;

/// OWN (return): new object; the caller owns it
function sceneTransfer(): ObjectGraphTransfer {
    if (transfer === null) {
        const unmodifiableList: TransferableClass = (Collections.unmodifiableList(new ArrayList<unknown>()) as object)
            .constructor as TransferableClass;
        const classes: TransferableClass[] = [
            // java.util
            ArrayList,
            unmodifiableList,
            // Scene
            SimpleSceneSnapshot,
            SimpleBody,
            AffinePlacement,
            CsgBody,
            CsgTree,
            CsgBodyOperand,
            CsgPlacedExpression,
            CameraSnapshot,
            Camera,
            // Linear algebra and colors
            Vector2Dd,
            Vector3Dd,
            Matrix4x4d,
            ColorRgb,
            // Materials and media
            SimpleMaterial,
            MicroFacetedMaterial,
            RGBImageUncompressed,
            RGBAImageUncompressed,
            RGBAImageCompressed,
            IndexedColorImageUncompressed,
            NormalMap,
            NormalMapTexture,
            // Lights and backgrounds
            AmbientLight,
            DirectionalLight,
            PointLight,
            SpotLight,
            SimpleBackground,
            FixedBackground,
            CubeMapBackground,
            SphereMapBackground,
            // Geometries
            Sphere,
            Cone,
            Arrow,
            Box,
            Torus,
            Prism,
            VoxelVolume,
            InfinitePlane,
            FunctionalExplicitSurface,
            ParametricBiCubicPatch,
            ParametricCurve,
            TriangleMesh,
            TriangleMeshGroup,
            QuadMesh,
            // Ray acceleration structures prepared on meshes and groups
            BinnedSahTriangleHierarchy,
            GridTriangleHierarchy,
            GridSpatialIndex,
            BinnedSahHierarchy,
            PlanarHalfSpace,
            QuadricSurface,
            PolynomialSurface,
            BlobComponent,
            BlobSolid,
            HeightFieldBlock,
            HeightFieldSolid,
            SubdividedBezierPatchNode,
            SubdividedBezierPatch,
            Triangle,
            Vertex,
            PolyhedralBoundedSolid,
            _PolyhedralBoundedSolidFace,
            _PolyhedralBoundedSolidLoop,
            _PolyhedralBoundedSolidHalfEdge,
            _PolyhedralBoundedSolidEdge,
            _PolyhedralBoundedSolidVertex,
            CircularArrayList,
            _AlgebraicExpressionVariableNode,
            _AlgebraicExpressionConstantNode,
            RGBColorPalette,
            _AlgebraicExpressionBinaryOperatorNode,
            _AlgebraicExpressionUnaryOperatorNode,
            AlgebraicExpression,
            Quaterniond,
            NurbsCurve,
            _NurbsCurveData,
            NurbsSurface,
            _NurbsSurfaceData,
            BSplineBasis,
            RangedArray,
            RangedArray2D,
            RangedArray2DOfDoubles,
            RangedArrayOfDoubles,
            RangedArrayOfInts,
        ];
        // Not model data: the listeners (GUI objects), the editor control
        // specifications (rebuilt empty on first use), the ray intersector,
        // the tables of the prepared scene (each worker prepares its own), and
        // the array allocators (a worker allocates through its own; null falls
        // back to `HeapArrayAllocator`, as the Java transient fields)
        transfer = new ObjectGraphTransfer(
            classes,
            new Set<string>([
                "entityListeners",
                "controlSpecifications",
                "rayIntersector",
                "preparedScene",
                "arrayAllocatorRef",
            ]),
        );
    }
    return transfer;
}

/**
@param snapshotRef scene to carry to a worker
@param requireSharedFromBytes strict mode: when given, every typed array of at
least this many bytes must be in shared memory, or encoding fails naming it
@return the scene descriptor of a `ParallelRaytracer.execute`
*/
/// BORROW: `snapshotRef`: valid during the call
export function encodeSimpleSceneSnapshot(
    snapshotRef: SimpleSceneSnapshot,
    requireSharedFromBytes: number | null = null,
): WorkerTransferValue {
    return sceneTransfer().encode(snapshotRef, requireSharedFromBytes);
}

/**
@param descriptor what `encodeSimpleSceneSnapshot` gave
@return the rebuilt scene
*/
/// OWN (return): new object; the caller owns it
export function decodeSimpleSceneSnapshot(descriptor: WorkerTransferValue): SimpleSceneSnapshot {
    const snapshot: unknown = sceneTransfer().decode(descriptor);
    if (!(snapshot instanceof SimpleSceneSnapshot)) {
        throw new Error("The scene descriptor does not hold a SimpleSceneSnapshot");
    }
    return snapshot;
}

/**
Moves the bulk arrays of a snapshot to an allocator, i.e. a
`SharedArrayAllocator`, so the workers that decode the snapshot share them
instead of copying them: the geometries of the bodies (triangle meshes, also
inside groups, height fields and voxel volumes), their textures and normal
maps, and the images of the background (`setArrayAllocator` of each object
moves what it holds). Objects that already use the allocator are left as
they are, so a scene kept between frames moves only what is new. Call it
before preparing the acceleration structures, which then build their arrays
with the same allocator. CSG operands keep their arrays.
@param snapshotRef scene whose arrays are moved
@param allocatorRef where they go
*/
/// BORROW: `snapshotRef`, `allocatorRef`: valid during the call
export function allocateSimpleSceneSnapshotIn(snapshotRef: SimpleSceneSnapshot, allocatorRef: ArrayAllocator): void {
    const bodies = snapshotRef.getSimpleBodies();
    for (let i = 0; i < bodies.size(); i++) {
        /// BORROW: element of `bodies`; valid in this function
        const bodyRef: SimpleBody = bodies.get(i);
        allocateGeometryIn(bodyRef.getGeometry(), allocatorRef);
        moveIn(bodyRef.getTexture(), allocatorRef);
        moveIn(bodyRef.getNormalMap(), allocatorRef);
        moveIn(bodyRef.getNormalMapRgb(), allocatorRef);
    }
    /// BORROW: result of `SimpleSceneSnapshot.getBackground`; valid in this function
    const backgroundRef = snapshotRef.getBackground();
    if (backgroundRef instanceof FixedBackground || backgroundRef instanceof SphereMapBackground) {
        moveIn(backgroundRef.getImage(), allocatorRef);
    } else if (backgroundRef instanceof CubeMapBackground) {
        /// BORROW: element of `backgroundRef.getImages()`; valid in this function
        for (const imageRef of backgroundRef.getImages()) {
            moveIn(imageRef, allocatorRef);
        }
    }
}

interface AllocatedObject {
    /// BORROW (return): object of this one; valid while it lives
    getArrayAllocator(): ArrayAllocator;
    /// BORROW: `inArrayAllocatorRef`: valid during the call
    setArrayAllocator(inArrayAllocatorRef: ArrayAllocator | null): void;
}

/// BORROW: `objectRef`, `allocatorRef`: valid during the call
function moveIn(objectRef: AllocatedObject | null, allocatorRef: ArrayAllocator): void {
    if (objectRef !== null && objectRef.getArrayAllocator() !== allocatorRef) {
        objectRef.setArrayAllocator(allocatorRef);
    }
}

/// BORROW: `geometryRef`, `allocatorRef`: valid during the call
function allocateGeometryIn(geometryRef: Geometry | null, allocatorRef: ArrayAllocator): void {
    if (
        geometryRef instanceof TriangleMesh ||
        geometryRef instanceof HeightFieldSolid ||
        geometryRef instanceof VoxelVolume
    ) {
        moveIn(geometryRef, allocatorRef);
    } else if (geometryRef instanceof TriangleMeshGroup) {
        moveIn(geometryRef, allocatorRef);
        /// BORROW: element of `geometryRef.getMeshes()`; valid in this function
        for (const meshRef of geometryRef.getMeshes()) {
            moveIn(meshRef, allocatorRef);
        }
    }
}
