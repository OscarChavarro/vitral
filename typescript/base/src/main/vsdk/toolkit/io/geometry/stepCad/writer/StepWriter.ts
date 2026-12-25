import type { OutputStream } from "../../../../../../java/io/OutputStream.js";
import { IllegalArgumentException } from "../../../../../../java/lang/IllegalArgumentException.js";
import { Character } from "../../../../../../java/lang/Character.js";
import type { PolyhedralBoundedSolid } from "../../../../environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { PolyhedralBoundedSolidNumericPolicy } from "../../../../environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.js";
import { FilePersistenceElement } from "../../../FilePersistenceElement.js";
import { StepLengthUnit } from "../StepLengthUnit.js";
import { _StepEntityBuffer } from "./_StepEntityBuffer.js";
import { _StepGeometryEmitter } from "./_StepGeometryEmitter.js";
import { _StepHeaderWriter } from "./_StepHeaderWriter.js";
import { _StepProductStructureEmitter } from "./_StepProductStructureEmitter.js";
import { _StepSolidValidator } from "./_StepSolidValidator.js";
import { _StepTopologyEmitter } from "./_StepTopologyEmitter.js";
import { _StepUnitContextEmitter } from "./_StepUnitContextEmitter.js";

/**
Exports a `PolyhedralBoundedSolid` to an ISO 10303-21 ASCII STEP file
targeting application protocol AP242 (managed model-based 3D engineering,
MIM long form).

This class orchestrates the export pipeline. The actual work is delegated
to internal collaborators in this package:

  - `_StepSolidValidator`           - pre-export manifold / volume checks.
  - `_StepEntityBuffer`             - entity id counter and DATA buffer.
  - `_StepGeometryEmitter`          - low-level geometric primitives.
  - `_StepUnitContextEmitter`       - units + tolerance + context.
  - `_StepTopologyEmitter`          - Mantyla B-Rep to STEP mapping.
  - `_StepProductStructureEmitter`  - AP242 product structure chain.
  - `_StepHeaderWriter`             - ISO 10303-21 file wrapper.

Coordinates are written in the unit specified by the caller
({@link StepLengthUnit}); the default overload uses {@link StepLengthUnit#METERS}.
The geometric tolerance declared in the representation context is
`BIG_EPSILON` of the active numeric policy, scaled to the requested unit.

Java's two `exportSolid` overloads are one method whose length unit
defaults to metres; an explicit `null` unit is still rejected.
*/
export class StepWriter extends FilePersistenceElement {
    private constructor() {
        super();
    }

    /**
    Exports the given solid as an AP242 ASCII STEP file in the requested
    length unit.

    @param solidRef solid to export; must satisfy `validateIntermediate`
        and have non-zero volume.
    @param outputStream destination stream; not closed by this method.
    @param productName product name to encode in the FILE_NAME and
        PRODUCT entities (use a stable identifier, not a file path).
    @param lengthUnit the unit in which coordinates are written.
    @throws Exception when validation fails or write fails.
    */
    /// BORROW: `solidRef`: valid during the call
    public static exportSolid(
        solidRef: PolyhedralBoundedSolid | null,
        outputStream: OutputStream | null,
        productName: string | null,
        lengthUnit: StepLengthUnit | null = StepLengthUnit.METERS,
    ): void {
        if (solidRef === null) {
            throw new IllegalArgumentException("solid is null");
        }
        if (outputStream === null) {
            throw new IllegalArgumentException("outputStream is null");
        }
        if (lengthUnit === null) {
            throw new IllegalArgumentException("lengthUnit is null");
        }
        // String.isBlank: empty or only Character.isWhitespace code points
        const safeName = productName === null || StepWriter.isBlank(productName) ? "VitralSolid" : productName;

        _StepSolidValidator.validate(solidRef);

        const numericContext = PolyhedralBoundedSolidNumericPolicy.forSolid(solidRef);
        const toleranceMeters = numericContext.bigEpsilon();

        /// OWN: released at the end of this function
        const buffer = new _StepEntityBuffer();
        /// OWN: released at the end of this function
        const geometry = new _StepGeometryEmitter(buffer);

        //- 1. Units, tolerance and geometric representation context -----
        /// OWN: released at the end of this function
        const unitContext = new _StepUnitContextEmitter(buffer, lengthUnit);
        const contextId = unitContext.emit(toleranceMeters);

        //- 2. Global axis placement (origin is unit-independent: 0,0,0) -
        const axisOriginCpId = geometry.emitCartesianPoint(0.0, 0.0, 0.0);
        const axisZDirId = geometry.emitDirection(0.0, 0.0, 1.0);
        const axisXDirId = geometry.emitDirection(1.0, 0.0, 0.0);
        const globalAxisPlacementId = geometry.emitAxis2Placement3D(axisOriginCpId, axisZDirId, axisXDirId);

        //- 3. Mantyla B-Rep -> STEP topology + geometry -----------------
        /// OWN: released at the end of this function
        const topology = new _StepTopologyEmitter(buffer, geometry, lengthUnit);
        const manifoldSolidId = topology.emit(solidRef, safeName);

        //- 4. Shape representation linking topology to context ----------
        const shapeRepId = buffer.nextId();
        buffer.appendEntity(
            shapeRepId,
            "ADVANCED_BREP_SHAPE_REPRESENTATION('" +
                _StepEntityBuffer.escape(safeName) +
                "',(#" +
                manifoldSolidId +
                ",#" +
                globalAxisPlacementId +
                "),#" +
                contextId +
                ")",
        );

        //- 5. AP242 product structure -----------------------------------
        /// OWN: released at the end of this function
        const product = new _StepProductStructureEmitter(buffer);
        product.emit(safeName, shapeRepId);

        //- 6. Wrap and write --------------------------------------------
        _StepHeaderWriter.writeHeader(outputStream, safeName);
        _StepHeaderWriter.writeDataSectionOpen(outputStream);
        buffer.writeTo(outputStream);
        _StepHeaderWriter.writeDataSectionClose(outputStream);
    }

    private static isBlank(text: string): boolean {
        let i = 0;
        while (i < text.length) {
            const cp = text.codePointAt(i)!;
            if (!Character.isWhitespace(cp)) {
                return false;
            }
            i += cp > 0xffff ? 2 : 1;
        }
        return true;
    }
}
