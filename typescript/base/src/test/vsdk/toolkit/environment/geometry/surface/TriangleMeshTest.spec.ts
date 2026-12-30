// Translation of java/base/src/test/vsdk/toolkit/environment/geometry/surface/TriangleMeshTest.java
// (itself a port of cpp/base/src/test/vsdk/toolkit/environment/geometry/surface/TriangleMeshTest.cpp)
import { describe, expect, it } from "vitest";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { Ray } from "vsdk/toolkit/environment/geometry/element/Ray.js";
import { RayHit } from "vsdk/toolkit/environment/geometry/element/RayHit.js";
import { TriangleMeshAccelerationMethod } from "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/TriangleMeshAccelerationMethod.js";
import { TriangleMesh } from "vsdk/toolkit/environment/geometry/surface/TriangleMesh.js";
import {
    buildGrid,
    assignMeshArrays,
    expectVectorEq,
} from "../boundingVolumeHierarchy/TriangleAccelerationTestSupport.js";
import { GeometryBounds } from "vsdk/toolkit/environment/geometry/element/GeometryBounds.js";
import { RayBoundary } from "vsdk/toolkit/environment/geometry/element/RayBoundary.js";
import { RayCrossingQuery } from "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.js";
import { RayCrossingSupport } from "vsdk/toolkit/environment/geometry/element/RayCrossingSupport.js";
import { RayFirstHitStatus } from "vsdk/toolkit/environment/geometry/element/RayFirstHitStatus.js";
import { Triangle } from "vsdk/toolkit/environment/geometry/element/Triangle.js";
import { SimpleMaterial } from "vsdk/toolkit/environment/material/SimpleMaterial.js";
import { RayCrossingTestCollector } from "../element/RayCrossingTestCollector.js";
import { expectDoubleEq } from "../../../GTestAssertions.js";

describe("TriangleMeshTest", () => {
    it("AccelerationStructureIsPreparedCopiedAndReleased", () => {
        // 1. Arrange
        const mesh = new TriangleMesh();
        const positions: number[] = [];
        const indexes: number[] = [];
        buildGrid(10, positions, indexes);

        const ray = new Ray(new Vector3Dd(0.31, -0.27, 2), new Vector3Dd(0, 0, -1));
        const bruteHit = new RayHit();

        const prepared: number[] = [0, 0, 0, 0, 0, 0];

        const acceleratedHit = new RayHit();

        // Action
        assignMeshArrays(mesh, positions, indexes);

        // Assert
        expect(mesh.getAccelerationStructure() === null).toBe(true);

        // Action
        const isBruteHit = mesh.doIntersectionFirstHit(ray, bruteHit);

        mesh.prepareAccelerationStructure(TriangleMeshAccelerationMethod.WALD2007_BINNED_SAH);

        // Assert
        const built = mesh.getAccelerationStructure();
        expect(isBruteHit).toBe(true);
        expect(built !== null).toBe(true);

        // Action
        mesh.prepareAccelerationStructure(TriangleMeshAccelerationMethod.WALD2007_BINNED_SAH);
        const firstPreparedMinMax = mesh.getPreparedMinMax(prepared);

        // Assert
        const walked = mesh.getMinMax();
        expect(mesh.getAccelerationStructure() === built).toBe(true); // not rebuilt
        expect(firstPreparedMinMax).toBe(true);
        for (let i = 0; i < 6; i++) expect(prepared[i], String(i)).toBe(walked[i]);

        // Action
        const isAcceleratedHit = mesh.doIntersectionFirstHit(ray, acceleratedHit);

        const copy = mesh.clone() as TriangleMesh;

        // Assert
        expect(isAcceleratedHit).toBe(true);
        expectVectorEq(bruteHit.getPoint(), acceleratedHit.getPoint(), "point");
        expectVectorEq(bruteHit.getNormal(), acceleratedHit.getNormal(), "normal");
        expect(copy.getAccelerationStructure() !== null).toBe(true);
        expect(copy.getAccelerationStructure() !== built).toBe(true); // deep copy

        // Action
        mesh.initTriangleArrays(0); // a mutator releases it
        const secondPreparedMinMax = mesh.getPreparedMinMax(prepared);

        // Assert
        expect(mesh.getAccelerationStructure() === null).toBe(true);
        expect(secondPreparedMinMax).toBe(false);

        // Action
        copy.prepareAccelerationStructure(TriangleMeshAccelerationMethod.BRUTE_FORCE);

        // Assert
        expect(copy.getAccelerationStructure() === null).toBe(true);
    });

    it("OrderedCrossingsCarryFaceAndFirstHitDetails", () => {
        // 1. Arrange
        const mesh = new TriangleMesh();
        mesh.initVertexPositionsArray(6);
        const positions = mesh.getVertexPositions()!;
        const values = [0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 2, 1, 0, 2, 0, 1, 2];
        for (let i = 0; i < 18; ++i) positions[i] = values[i]!;
        mesh.initTriangleArrays(2);
        mesh.setTriangleAt(0, new Triangle(0, 1, 2));
        mesh.setTriangleAt(1, new Triangle(3, 4, 5));
        mesh.initVertexUvsArray();
        const uv = mesh.getVertexUvs()!;
        uv[6] = 0;
        uv[7] = 0;
        uv[8] = 1;
        uv[9] = 0;
        uv[10] = 0;
        uv[11] = 1;
        const ray = Ray.fromAffine(new Vector3Dd(0.25, 0.25, 4), new Vector3Dd(0, 0, -1));
        const query = new RayCrossingQuery(2, 4);
        const events = new RayCrossingTestCollector();
        const hit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL | RayHit.DETAIL_UV, false);
        const boundary = new RayBoundary();
        const assigned = new RayBoundary();
        const deferred = new RayHit(RayHit.DETAIL_NORMAL | RayHit.DETAIL_UV, false);

        // Action
        const support = mesh.emitRayCrossings(ray, query, events);
        const queryHitStatus = mesh.queryFirstHit(ray, query, hit, boundary);
        const copied = new RayBoundary(boundary);

        // Assert
        expect(support).toBe(RayCrossingSupport.Supported);
        expect(events.roots.size()).toBe(2);
        expectDoubleEq(2, events.roots.get(0));
        expectDoubleEq(4, events.roots.get(1));
        expect(events.surfaceIndices.get(0)).toBe(1);
        expect(events.surfaceIndices.get(1)).toBe(0);
        expect(events.geometries.get(0)).toBe(mesh);
        expect(queryHitStatus).toBe(RayFirstHitStatus.Hit);
        expectDoubleEq(2, hit.getHitDistance());
        expectDoubleEq(2, hit.getPoint().z());
        expectDoubleEq(1, hit.getNormal().z());
        expectDoubleEq(0.25, hit.getU());
        expectDoubleEq(0.25, hit.getV());
        expect(boundary.getSurfaceIndex()).toBe(1);
        expect(boundary.getGeometry()).toBe(mesh);
        expect(hit.getAvailableDetailMask()).toBe(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL | RayHit.DETAIL_UV);
        expect(copied.getSurfaceIndex()).toBe(1);

        // Action
        assigned.assign(copied);
        const secondHitStatus = mesh.querySurfaceDetail(ray, boundary, deferred);

        // Assert
        boundary.setNormalReversed(true);
        expect(assigned.getSurfaceIndex()).toBe(1);
        expect(secondHitStatus).toBe(RayFirstHitStatus.Hit);
        expectDoubleEq(1, deferred.getNormal().z());
        expectDoubleEq(0.25, deferred.getU());
        expectDoubleEq(0.25, deferred.getV());

        // Action
        const thirdHitStatus = mesh.querySurfaceDetail(ray, boundary, deferred);

        // Assert
        boundary.setSurfaceIndex(99);
        expect(thirdHitStatus).toBe(RayFirstHitStatus.Hit);
        expectDoubleEq(-1, deferred.getNormal().z());

        // Action
        const fourthHitStatus = mesh.querySurfaceDetail(ray, boundary, deferred);
        const fifthHitStatus = mesh.queryFirstHit(ray, new RayCrossingQuery(2.1, 3.9), hit, boundary);

        // Assert
        expect(fourthHitStatus).toBe(RayFirstHitStatus.InvalidInput);
        expect(deferred.hasHitDistance()).toBe(false);
        expect(fifthHitStatus).toBe(RayFirstHitStatus.Miss);
        expect(hit.hasHitDistance()).toBe(false);
        expect(boundary.getSurfaceIndex()).toBe(-1);
    });

    it("CoplanarityInvalidMeshAndEmptyAreExplicit", () => {
        // 1. Arrange
        const mesh = new TriangleMesh();
        mesh.initVertexPositionsArray(6);
        const positions = mesh.getVertexPositions()!;
        const values = [0, 0, 0, 1, 0, 0, 0, 1, 0, 0.25, 0, 0, 0.25, 1, 0, 0.25, 0, 1];
        for (let i = 0; i < 18; ++i) positions[i] = values[i]!;
        mesh.initTriangleArrays(2);
        mesh.setTriangleAt(0, new Triangle(0, 1, 2));
        mesh.setTriangleAt(1, new Triangle(3, 4, 5));
        const ray = Ray.fromAffine(new Vector3Dd(0.25, 0.25, 2), new Vector3Dd(0, 0, -1));
        const events = new RayCrossingTestCollector();
        const bounds = new GeometryBounds();

        // Action
        const firstSupport = mesh.emitRayCrossings(ray, new RayCrossingQuery(0, 4), events);
        const meshHitStatus = mesh.queryFirstHit(ray, new RayCrossingQuery(0, 4), null);

        // Assert
        mesh.getTriangleIndexes()![4] = 999;
        expect(firstSupport).toBe(RayCrossingSupport.Indeterminate);
        expect(events.roots.isEmpty()).toBe(true);
        expect(meshHitStatus).toBe(RayFirstHitStatus.Indeterminate);

        // Action
        const secondSupport = mesh.emitRayCrossings(ray, new RayCrossingQuery(0, 4), events);
        mesh.getBounds(bounds);
        const empty = new TriangleMesh();
        const emptySupport = empty.emitRayCrossings(ray, new RayCrossingQuery(0, 4), events);
        const secondHitStatus = empty.queryFirstHit(
            Ray.fromAffine(new Vector3Dd(), new Vector3Dd()),
            new RayCrossingQuery(0, 4),
            null,
        );
        const thirdHitStatus = empty.queryFirstHit(ray, new RayCrossingQuery(0, 4, 0.01), null);

        // Assert
        expect(secondSupport).toBe(RayCrossingSupport.Indeterminate);
        expect(bounds.getKind()).toBe(GeometryBounds.Kind.Indeterminate);
        expect(emptySupport).toBe(RayCrossingSupport.Supported);
        expect(secondHitStatus).toBe(RayFirstHitStatus.InvalidInput);
        expect(thirdHitStatus).toBe(RayFirstHitStatus.Unsupported);
    });

    /**
    Java has no material ownership flag (`setOwnsMaterials`): the garbage
    collector owns the materials. An absent material table (null) is the
    Java form of the cpp empty list.
    */
    it("MathematicalCopyDoesNotBorrowOwnedAppearance", () => {
        // 1. Arrange
        let copied: TriangleMesh | null = null;
        const boundary = new RayBoundary();

        // Action / Assert
        {
            const original = new TriangleMesh();
            original.initVertexPositionsArray(3);
            const positions = original.getVertexPositions()!;
            const values = [0, 0, 0, 1, 0, 0, 0, 1, 0];
            for (let i = 0; i < 9; ++i) positions[i] = values[i]!;
            original.initTriangleArrays(1);
            original.setTriangleAt(0, new Triangle(0, 1, 2));
            const materials: SimpleMaterial[] = [new SimpleMaterial()];
            original.setMaterials(materials);
            copied = original.copyGeometry() as TriangleMesh;
            expect(copied).not.toBeNull();
            expect(copied.getMaterials() === null || copied.getMaterials()!.length === 0).toBe(true);
        }

        // Action
        const hitStatus = copied.queryFirstHit(
            Ray.fromAffine(new Vector3Dd(0.25, 0.25, 1), new Vector3Dd(0, 0, -1)),
            new RayCrossingQuery(0, 2),
            null,
            boundary,
        );

        // Assert
        expect(hitStatus).toBe(RayFirstHitStatus.Hit);
        expect(boundary.getGeometry()).toBe(copied);
    });
});
