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
    private readonly buffer: _StepEntityBuffer;

    public constructor(buffer: _StepEntityBuffer) {
        this.buffer = buffer;
    }

    public emit(productName: string, shapeRepId: number): void {
        const buffer = this.buffer;
        const appContextId = buffer.nextId();
        buffer.appendEntity(appContextId, "APPLICATION_CONTEXT(" + "'managed model-based 3D engineering')");

        const appProtocolId = buffer.nextId();
        buffer.appendEntity(
            appProtocolId,
            "APPLICATION_PROTOCOL_DEFINITION(" +
                "'international standard'," +
                "'ap242_managed_model_based_3d_engineering_mim_lf'," +
                "2020,#" +
                appContextId +
                ")",
        );

        const productContextId = buffer.nextId();
        buffer.appendEntity(productContextId, "PRODUCT_CONTEXT('',#" + appContextId + ",'mechanical')");

        const productId = buffer.nextId();
        buffer.appendEntity(
            productId,
            "PRODUCT('" + escape(productName) + "','" + escape(productName) + "','',(#" + productContextId + "))",
        );

        const productCategoryId = buffer.nextId();
        buffer.appendEntity(productCategoryId, "PRODUCT_RELATED_PRODUCT_CATEGORY('part',$,(#" + productId + "))");

        const formationId = buffer.nextId();
        buffer.appendEntity(formationId, "PRODUCT_DEFINITION_FORMATION('','',#" + productId + ")");

        const productDefContextId = buffer.nextId();
        buffer.appendEntity(
            productDefContextId,
            "PRODUCT_DEFINITION_CONTEXT('part definition',#" + appContextId + ",'design')",
        );

        const productDefId = buffer.nextId();
        buffer.appendEntity(
            productDefId,
            "PRODUCT_DEFINITION('','',#" + formationId + ",#" + productDefContextId + ")",
        );

        const productDefShapeId = buffer.nextId();
        buffer.appendEntity(productDefShapeId, "PRODUCT_DEFINITION_SHAPE('','',#" + productDefId + ")");

        const shapeDefRepId = buffer.nextId();
        buffer.appendEntity(
            shapeDefRepId,
            "SHAPE_DEFINITION_REPRESENTATION(#" + productDefShapeId + ",#" + shapeRepId + ")",
        );
    }
}
