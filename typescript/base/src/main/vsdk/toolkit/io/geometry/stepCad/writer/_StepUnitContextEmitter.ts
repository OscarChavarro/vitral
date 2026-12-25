import type { StepLengthUnit } from "../StepLengthUnit.js";
import { _StepEntityBuffer } from "./_StepEntityBuffer.js";

const fmt = _StepEntityBuffer.fmt;

/**
Emits the AP242 unit + tolerance + geometric representation context
cluster: SI_UNIT for the requested length unit, radian/steradian, the
UNCERTAINTY_MEASURE_WITH_UNIT carrying the kernel's BIG_EPSILON (scaled to
the requested unit), and the composite GEOMETRIC_REPRESENTATION_CONTEXT.

This is an internal collaborator of `StepWriter`.
*/
export class _StepUnitContextEmitter {
    /// BORROW: buffer of the writer; must outlive this emitter
    private readonly bufferRef: _StepEntityBuffer;
    private readonly lengthUnit: StepLengthUnit;

    private lengthUnitId = 0;
    private planeAngleUnitId = 0;
    private solidAngleUnitId = 0;
    private uncertaintyId = 0;

    /// BORROW: `bufferRef`: kept in attribute `bufferRef`
    public constructor(bufferRef: _StepEntityBuffer, lengthUnit: StepLengthUnit) {
        this.bufferRef = bufferRef;
        this.lengthUnit = lengthUnit;
    }

    /**
    Emits the full unit/context cluster and returns the id of the
    GEOMETRIC_REPRESENTATION_CONTEXT entity, which other entities
    reference.
    @param toleranceMeters the distance tolerance (BIG_EPSILON), in metres.
        The value is automatically scaled to the configured length unit.
    @return the geometric representation context entity id.
    */
    public emit(toleranceMeters: number): number {
        this.lengthUnitId = this.emitLengthUnit();
        this.planeAngleUnitId = this.emitPlaneAngleUnit();
        this.solidAngleUnitId = this.emitSolidAngleUnit();
        this.uncertaintyId = this.emitUncertainty(toleranceMeters * this.lengthUnit.getMetreScale());
        return this.emitGeometricRepresentationContext();
    }

    //=================================================================

    private emitLengthUnit(): number {
        const id = this.bufferRef.nextId();
        this.bufferRef.appendEntity(
            id,
            "( LENGTH_UNIT() NAMED_UNIT(*) SI_UNIT(" + this.lengthUnit.getSiPrefix() + ",.METRE.) )",
        );
        return id;
    }

    private emitPlaneAngleUnit(): number {
        const id = this.bufferRef.nextId();
        this.bufferRef.appendEntity(id, "( NAMED_UNIT(*) PLANE_ANGLE_UNIT() SI_UNIT($,.RADIAN.) )");
        return id;
    }

    private emitSolidAngleUnit(): number {
        const id = this.bufferRef.nextId();
        this.bufferRef.appendEntity(id, "( NAMED_UNIT(*) SI_UNIT($,.STERADIAN.) SOLID_ANGLE_UNIT() )");
        return id;
    }

    private emitUncertainty(toleranceMeters: number): number {
        const id = this.bufferRef.nextId();
        this.bufferRef.appendEntity(
            id,
            "UNCERTAINTY_MEASURE_WITH_UNIT(LENGTH_MEASURE(" +
                fmt(toleranceMeters) +
                "),#" +
                this.lengthUnitId +
                ",'DISTANCE_ACCURACY_VALUE'," +
                "'Tolerance derived from PolyhedralBoundedSolid BIG_EPSILON')",
        );
        return id;
    }

    private emitGeometricRepresentationContext(): number {
        const id = this.bufferRef.nextId();
        this.bufferRef.appendEntity(
            id,
            "( GEOMETRIC_REPRESENTATION_CONTEXT(3) " +
                "GLOBAL_UNCERTAINTY_ASSIGNED_CONTEXT((#" +
                this.uncertaintyId +
                ")) " +
                "GLOBAL_UNIT_ASSIGNED_CONTEXT((#" +
                this.lengthUnitId +
                ",#" +
                this.planeAngleUnitId +
                ",#" +
                this.solidAngleUnitId +
                ")) " +
                "REPRESENTATION_CONTEXT('Vitral','3D') )",
        );
        return id;
    }
}
