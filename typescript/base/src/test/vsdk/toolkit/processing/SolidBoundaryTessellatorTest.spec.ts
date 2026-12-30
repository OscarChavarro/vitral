// Port of cpp/base/src/test/vsdk/toolkit/processing/SolidBoundaryTessellatorTest.cpp
import { describe, it } from "vitest";
import { expectEq, expectGt, expectLt, expectNe, expectNear, expectTrue } from "../GTestAssertions.js";
import { TessellationMeshCheck } from "./TessellationMeshCheck.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { GeometryBounds } from "vsdk/toolkit/environment/geometry/element/GeometryBounds.js";
import { BlobComponent } from "vsdk/toolkit/environment/geometry/volume/BlobComponent.js";
import { BlobSolid } from "vsdk/toolkit/environment/geometry/volume/BlobSolid.js";
import { Box } from "vsdk/toolkit/environment/geometry/volume/Box.js";
import { Sphere } from "vsdk/toolkit/environment/geometry/volume/Sphere.js";
import { SimpleBody } from "vsdk/toolkit/environment/scene/SimpleBody.js";
import { CsgBody } from "vsdk/toolkit/environment/scene/csg/CsgBody.js";
import { CsgBodyEvaluator } from "vsdk/toolkit/environment/scene/csg/CsgBodyEvaluator.js";
import { CsgOperation } from "vsdk/toolkit/environment/scene/csg/CsgOperation.js";
import { SolidBoundaryTessellationReport } from "vsdk/toolkit/processing/SolidBoundaryTessellationReport.js";
import { SolidBoundaryTessellator } from "vsdk/toolkit/processing/SolidBoundaryTessellator.js";

describe("SolidBoundaryTessellatorTest", () => {
    // A placed sphere: a closed, outward mesh of genus 0 whose vertices lie on the
    // sphere, with the area and volume of the sphere within the resolution.
    it("SphereMeshIsClosedOutwardAndOnTheSurface", () => {
        // 1. Arrange
        const ball = new SimpleBody();
        ball.setGeometry(new Sphere(1.0));
        ball.setPosition(new Vector3Dd(0.3, -0.2, 0.1));
        const region = new GeometryBounds();
        const isAccepted = region.setFinite(new Vector3Dd(-0.8, -1.3, -1.0), new Vector3Dd(1.4, 0.9, 1.2));
        const report = new SolidBoundaryTessellationReport();
        let onSurface = 0;

        // Action
        const mesh = SolidBoundaryTessellator.tessellate(ball, region, 32, report);

        // Assert
        expectTrue(isAccepted);
        expectNe(null, mesh);
        expectTrue(TessellationMeshCheck.isClosedAndOriented(mesh!));
        expectEq(2, TessellationMeshCheck.eulerCharacteristic(mesh!));
        expectNear((4.0 * Math.PI) / 3.0, TessellationMeshCheck.enclosedVolume(mesh!), (0.03 * 4.0 * Math.PI) / 3.0);
        expectNear(4.0 * Math.PI, TessellationMeshCheck.area(mesh!), 0.05 * 4.0 * Math.PI);
        expectEq(0, report.getMidpointCrossings());
        expectEq(0, report.getRegionCrossings());
        expectEq(0, report.getPointClassifiedLines());
        expectEq(report.getTriangles(), mesh!.getNumTriangles());
        expectEq(report.getBoundaryVertices() + report.getCellVertices(), mesh!.getNumVertices());
        expectGt(report.getBoundaryVertices(), 0.95 * mesh!.getNumVertices());

        // 1. Arrange
        const normals = mesh!.getVertexNormals()!;

        for (let v = 0; v < mesh!.getNumVertices(); v++) {
            // Action
            const p = TessellationMeshCheck.vertex(mesh!, v).subtract(ball.getPosition());

            // Assert
            if (Math.abs(p.length() - 1.0) < 1e-9) onSurface++;
            // Vertex normals are the sphere's outward normals.
            const n = new Vector3Dd(normals[v * 3]!, normals[v * 3 + 1]!, normals[v * 3 + 2]!);
            expectNear(1.0, p.length(), report.getCellSize());
            expectGt(n.dotProduct(p.normalized()), 0.9);
        }

        // Assert
        expectEq(report.getBoundaryVertices(), onSurface);
    });

    // A CSG difference: the cavity is a second shell facing into it.
    it("CsgDifferenceKeepsTheCavity", () => {
        for (let e = 0; e < 2; e++) {
            // 1. Arrange
            const body = new CsgBody(
                CsgOperation.DIFFERENCE,
                e === 0 ? CsgBodyEvaluator.ROTH : CsgBodyEvaluator.CROSSING_MEMBERSHIP,
            );
            const outer = new SimpleBody();
            outer.setGeometry(new Box(2.0, 2.0, 2.0));
            const hole = new SimpleBody();
            hole.setGeometry(new Sphere(0.6));
            const isOuterLeafAdded = body.addLeaf(0, outer);
            const isHoleLeafAdded = body.addLeaf(0, hole);
            const region = new GeometryBounds();
            const isAccepted = region.setFinite(new Vector3Dd(-1.23, -1.23, -1.23), new Vector3Dd(1.23, 1.23, 1.23));
            const report = new SolidBoundaryTessellationReport();
            const expected = 8.0 - (4.0 * Math.PI * 0.216) / 3.0;

            // Action
            const mesh = SolidBoundaryTessellator.tessellate(body, region, 24, report);

            // Assert
            expectTrue(isOuterLeafAdded);
            expectTrue(isHoleLeafAdded);
            expectTrue(isAccepted);
            expectNe(null, mesh);
            expectTrue(TessellationMeshCheck.isClosedAndOriented(mesh!), String(e));
            // Two spheres' worth of Euler characteristic: the box shell and the cavity.
            expectEq(4, TessellationMeshCheck.eulerCharacteristic(mesh!), String(e));
            expectNear(expected, TessellationMeshCheck.enclosedVolume(mesh!), 0.04 * expected, String(e));
            expectEq(0, report.getRegionCrossings(), String(e));
            expectGt(report.getExactCrossings(), 0, String(e));
        }
    }, 20_000);

    // A blob of two merged components is one closed shell.
    it("MergedBlobIsOneShell", () => {
        // 1. Arrange
        const blob = new BlobSolid(0.6, false);
        blob.addComponent(new BlobComponent(new Vector3Dd(-0.8, 0, 0), 1.5, 1.0));
        blob.addComponent(new BlobComponent(new Vector3Dd(0.8, 0, 0), 1.5, 1.0));
        const body = new SimpleBody();
        body.setGeometry(blob);
        const region = new GeometryBounds();

        // Action
        body.getSolidWorldBounds(region);
        const report = new SolidBoundaryTessellationReport();

        // Assert
        expectEq(GeometryBounds.Kind.Finite, region.getKind());

        // Action
        const mesh = SolidBoundaryTessellator.tessellate(body, region.inflated(0.1), 40, report);

        // Assert
        expectNe(null, mesh);
        expectTrue(TessellationMeshCheck.isClosedAndOriented(mesh!));
        expectEq(2, TessellationMeshCheck.eulerCharacteristic(mesh!));
        expectGt(TessellationMeshCheck.enclosedVolume(mesh!), 0);
        expectEq(0, report.getRegionCrossings());

        for (let v = 0; v < mesh!.getNumVertices(); v++) {
            // 1. Arrange
            const p = TessellationMeshCheck.vertex(mesh!, v);

            // Action
            const fieldValue = blob.evaluateField(p);

            // Assert
            // Every vertex is within a cell of the threshold surface.
            expectLt(Math.abs(fieldValue), 1.0, String(v));
        }
    });

    // A solid larger than the region is closed by the region's sides.
    it("RegionClosesASolidThatLeavesIt", () => {
        // 1. Arrange
        const ball = new SimpleBody();
        ball.setGeometry(new Sphere(3.0));
        const region = new GeometryBounds();
        const isAccepted = region.setFinite(new Vector3Dd(-1, -1, -1), new Vector3Dd(1, 1, 1));
        const report = new SolidBoundaryTessellationReport();

        // Action
        const mesh = SolidBoundaryTessellator.tessellate(ball, region, 8, report);

        // Assert
        expectTrue(isAccepted);
        expectNe(null, mesh);
        expectTrue(TessellationMeshCheck.isClosedAndOriented(mesh!));
        expectNear(8.0, TessellationMeshCheck.enclosedVolume(mesh!), 1e-9);
        expectGt(report.getRegionCrossings(), 0);
        expectEq(0, report.getExactCrossings());
    });

    it("InvalidRequestsAndEmptyResults", () => {
        // 1. Arrange
        const ball = new SimpleBody();
        ball.setGeometry(new Sphere(1.0));
        const report = new SolidBoundaryTessellationReport();
        const region = new GeometryBounds();

        // Action
        const firstMesh = SolidBoundaryTessellator.tessellate(ball, region, 8, report);
        region.setUnbounded();
        const secondMesh = SolidBoundaryTessellator.tessellate(ball, region, 8, report);
        const isFirstAccepted = region.setFinite(new Vector3Dd(-1, -1, -1), new Vector3Dd(1, 1, 1));
        const thirdMesh = SolidBoundaryTessellator.tessellate(ball, region, 0, report);
        const fourthMesh = SolidBoundaryTessellator.tessellate(
            ball,
            region,
            SolidBoundaryTessellator.MAXIMUM_RESOLUTION + 1,
            report,
        );
        const isSecondAccepted = region.setFinite(new Vector3Dd(5, 5, 5), new Vector3Dd(6, 6, 6));
        const mesh = SolidBoundaryTessellator.tessellate(ball, region, 8, report);

        // Assert
        expectEq(null, firstMesh);
        expectEq(null, secondMesh);
        expectTrue(isFirstAccepted);
        expectEq(null, thirdMesh);
        expectEq(null, fourthMesh);
        // A region away from the solid gives an empty mesh.
        expectTrue(isSecondAccepted);
        expectNe(null, mesh);
        expectEq(0, mesh!.getNumTriangles());
    });
});
