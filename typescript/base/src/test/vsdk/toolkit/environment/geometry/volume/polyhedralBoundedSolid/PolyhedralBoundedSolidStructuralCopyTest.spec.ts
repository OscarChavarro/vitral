import { describe, expect, it } from "vitest";
import { StringBuilder } from "java/lang/StringBuilder.js";
import { PolyhedralBoundedSolidStructuralCopy } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidStructuralCopy.js";
import { PolyhedralBoundedSolidTopologySummary } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTopologySummary.js";
import { PolyhedralBoundedSolidValidationEngine } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.js";
import type { _PolyhedralBoundedSolidVertex } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.js";
import { CsgSampleCorpus } from "../../geometricProcessing/polyhedralBoundedSolidOperators/CsgSampleCorpus.js";
import { CsgSampleCorpusFixtures } from "../../geometricProcessing/polyhedralBoundedSolidOperators/CsgSampleCorpusFixtures.js";
import { PolyhedralBoundedSolidVolumeOracle } from "../../geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidVolumeOracle.js";

/**
Structural copy ([MANT1988] Sec. 15.8, "scopy"): the copy has the same
topology, geometry and identifiers as the source, passes the same
validation, and shares no node with it, so changing one leaves the other
intact.
 */
describe("PolyhedralBoundedSolidStructuralCopyTest", () => {
    function corpusSolids(): [string, CsgSampleCorpus, number][] {
        const rows: [string, CsgSampleCorpus, number][] = [];
        for (const sample of CsgSampleCorpus.values()) {
            rows.push([sample + "/A", sample, 0]);
            rows.push([sample + "/B", sample, 1]);
        }
        return rows;
    }

    it.each(corpusSolids())(
        "given_corpusSolid_when_copied_then_copyIsEqualAndIndependent: %s",
        (_name: string, sample: CsgSampleCorpus, which: number) => {
            // 1. Arrange
            const source = CsgSampleCorpusFixtures.createPair(sample)[which]!;
            const sourceStrict = PolyhedralBoundedSolidValidationEngine.validateStrict(source, new StringBuilder());
            let i: number;

            // Action
            const copy = PolyhedralBoundedSolidStructuralCopy.copy(source);
            const copySummary = PolyhedralBoundedSolidTopologySummary.from(copy);
            const sourceSummary = PolyhedralBoundedSolidTopologySummary.from(source);

            // Assert
            expect(copySummary.toString()).toBe(sourceSummary.toString());
            expect(PolyhedralBoundedSolidVolumeOracle.solidVolume(copy)).toBe(
                PolyhedralBoundedSolidVolumeOracle.solidVolume(source),
            );

            // Action
            const isStrictValid = PolyhedralBoundedSolidValidationEngine.validateStrict(copy, new StringBuilder());

            // Assert
            expect(isStrictValid).toBe(sourceStrict);
            expect(copy.getMaxVertexId()).toBe(source.getMaxVertexId());
            expect(copy.getMaxFaceId()).toBe(source.getMaxFaceId());
            for (i = 0; i < source.getVerticesList().size(); i++) {
                expect(copy.getVerticesList().get(i)).not.toBe(source.getVerticesList().get(i));
                expect(copy.getVerticesList().get(i)!.getPosition()).not.toBe(
                    source.getVerticesList().get(i)!.getPosition(),
                );
                expect(copy.getVerticesList().get(i)!.getId()).toBe(source.getVerticesList().get(i)!.getId());
            }
            for (i = 0; i < source.getPolygonsList().size(); i++) {
                expect(copy.getPolygonsList().get(i)!.getParentSolid()).toBe(copy);
            }
        },
    );

    it("given_copy_when_sourceIsChanged_then_copyIsUntouched", () => {
        // 1. Arrange
        const source = CsgSampleCorpusFixtures.createPair(CsgSampleCorpus.HOLLOW_BRICK)[0]!;
        let i: number;

        // Action
        const copy = PolyhedralBoundedSolidStructuralCopy.copy(source);

        // Assert
        const volume = PolyhedralBoundedSolidVolumeOracle.solidVolume(copy);
        const faces = copy.getPolygonsList().size();

        for (i = 0; i < source.getVerticesList().size(); i++) {
            source.getVerticesList().get(i)!.setPosition(source.getVerticesList().get(i)!.getPosition().multiply(3.0));
        }
        // Java assigns null to the (non-null typed) field; the cast keeps the same corruption.
        source
            .getPolygonsList()
            .get(0)!
            .getBoundariesList()
            .get(0)!
            .getHalfEdgesList()
            .get(0)!
            .setStartingVertex(null as unknown as _PolyhedralBoundedSolidVertex);
        expect(PolyhedralBoundedSolidVolumeOracle.solidVolume(copy)).toBe(volume);
        expect(copy.getPolygonsList().size()).toBe(faces);

        // Action
        const isStrictValid = PolyhedralBoundedSolidValidationEngine.validateStrict(copy, new StringBuilder());

        // Assert
        expect(isStrictValid).toBe(true);
    });

    it("given_null_when_copied_then_null", () => {
        // Action
        const copied = PolyhedralBoundedSolidStructuralCopy.copy(null);

        // Assert
        expect(copied).toBeNull();
    });
});
