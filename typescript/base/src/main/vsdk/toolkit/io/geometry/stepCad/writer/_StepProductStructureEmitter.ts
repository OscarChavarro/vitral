import { _StepEntityBuffer } from "./_StepEntityBuffer.js";

const escape = _StepEntityBuffer.escape;

/**
Emits the AP242 product structure chain that wraps the
ADVANCED_BREP_SHAPE_REPRESENTATION: APPLICATION_CONTEXT,
APPLICATION_PROTOCOL_DEFINITION, PRODUCT_CONTEXT, PRODUCT,
PRODUCT_RELATED_PRODUCT_CATEGORY, PRODUCT_DEFINITION_FORMATION,
PRODUCT_DEFINITION_CONTEXT, PRODUCT_DEFINITION,
PRODUCT_DEFINITION_SHAPE, SHAPE_DEFINITION_REPRESENTATION.

This is an internal collaborator of `StepWriter`.
*/
export class _StepProductStructureEmitter {
    /// BORROW: buffer of the writer; must outlive this emitter
    private readonly bufferRef: _StepEntityBuffer;

    /// BORROW: `bufferRef`: kept in attribute `bufferRef`
    public constructor(bufferRef: _StepEntityBuffer) {
        this.bufferRef = bufferRef;
    }

    public emit(productName: string, shapeRepId: number): void {
        /// BORROW: attribute `bufferRef`; valid in this function
        const bufferRef = this.bufferRef;
        const appContextId = bufferRef.nextId();
        bufferRef.appendEntity(appContextId, "APPLICATION_CONTEXT(" + "'managed model-based 3D engineering')");

        const appProtocolId = bufferRef.nextId();
        bufferRef.appendEntity(
            appProtocolId,
            "APPLICATION_PROTOCOL_DEFINITION(" +
                "'international standard'," +
                "'ap242_managed_model_based_3d_engineering_mim_lf'," +
                "2020,#" +
                appContextId +
                ")",
        );

        const productContextId = bufferRef.nextId();
        bufferRef.appendEntity(productContextId, "PRODUCT_CONTEXT('',#" + appContextId + ",'mechanical')");

        const productId = bufferRef.nextId();
        bufferRef.appendEntity(
            productId,
            "PRODUCT('" + escape(productName) + "','" + escape(productName) + "','',(#" + productContextId + "))",
        );

        const productCategoryId = bufferRef.nextId();
        bufferRef.appendEntity(productCategoryId, "PRODUCT_RELATED_PRODUCT_CATEGORY('part',$,(#" + productId + "))");

        const formationId = bufferRef.nextId();
        bufferRef.appendEntity(formationId, "PRODUCT_DEFINITION_FORMATION('','',#" + productId + ")");

        const productDefContextId = bufferRef.nextId();
        bufferRef.appendEntity(
            productDefContextId,
            "PRODUCT_DEFINITION_CONTEXT('part definition',#" + appContextId + ",'design')",
        );

        const productDefId = bufferRef.nextId();
        bufferRef.appendEntity(
            productDefId,
            "PRODUCT_DEFINITION('','',#" + formationId + ",#" + productDefContextId + ")",
        );

        const productDefShapeId = bufferRef.nextId();
        bufferRef.appendEntity(productDefShapeId, "PRODUCT_DEFINITION_SHAPE('','',#" + productDefId + ")");

        const shapeDefRepId = bufferRef.nextId();
        bufferRef.appendEntity(
            shapeDefRepId,
            "SHAPE_DEFINITION_REPRESENTATION(#" + productDefShapeId + ",#" + shapeRepId + ")",
        );
    }
}
