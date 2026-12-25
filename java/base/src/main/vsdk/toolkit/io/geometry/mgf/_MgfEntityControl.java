package vsdk.toolkit.io.geometry.mgf;

import java.util.ArrayList;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.io.PersistenceElement;

public class _MgfEntityControl {
    /// BORROW: `stateRef`: valid during the call.
    public static void doError(String errmsg, _MgfReaderState stateRef)
    {
        Logger.reportMessage(null, Logger.ERROR, "", String.format("%s line %d: %s", stateRef.getInputs().getCurrent().getFileName(), stateRef.getInputs().getCurrent().getLineNumber(), errmsg));
    }

    /// BORROW: `stateRef`: valid during the call.
    public static void doWarning(String errmsg, _MgfReaderState stateRef)
    {
        stateRef.warning(errmsg);
    }

    /**
    Pass entity to its handler. Comments and unknown entities are ignored; "ies"
    is skipped with a warning
    */
    /// BORROW: `stateRef`: valid during the call.
    public static int mgfHandle(ArrayList<String> arguments, _MgfReaderState stateRef)
    {
        switch ( _MgfEntity.number(arguments.get(0)) ) {
            case _MgfEntity.COLOR:
            case _MgfEntity.CXY:
            case _MgfEntity.C_MIX:
                return _MgfColorEntitySupport.handleColorEntity(arguments, stateRef);
            case _MgfEntity.C_SPEC:
            case _MgfEntity.CCT: {
                // A spectrum is converted at once to the xy chromaticity the materials use
                int status = _MgfColorEntitySupport.handleColorEntity(arguments, stateRef);
                if ( status == MgfError.MGF_OK ) {
                    stateRef.getColors().getCurrentColor().fixColorRepresentation(MgfColor.XY_IS_SET);
                }
                return status;
            }
            case _MgfEntity.MGF_MATERIAL:
            case _MgfEntity.SIDES:
            case _MgfEntity.RD:
            case _MgfEntity.TD:
            case _MgfEntity.ED:
            case _MgfEntity.RS:
            case _MgfEntity.TS:
            case _MgfEntity.IR:
                return _MgfMaterialEntitySupport.handleMaterialEntity(arguments, stateRef);
            case _MgfEntity.VERTEX:
            case _MgfEntity.MGF_POINT:
            case _MgfEntity.MGF_NORMAL:
                return _MgfVertexFaceEntitySupport.handleVertexEntity(arguments, stateRef);
            case _MgfEntity.FACE:
                return _MgfVertexFaceEntitySupport.handleFaceEntity(arguments, stateRef);
            case _MgfEntity.SPHERE:
            case _MgfEntity.TORUS:
            case _MgfEntity.CYLINDER:
            case _MgfEntity.RING:
            case _MgfEntity.CONE:
            case _MgfEntity.PRISM:
                return _MgfVertexFaceEntitySupport.handleSurfaceEntity(arguments, stateRef);
            case _MgfEntity.TRANSFORM:
                return _MgfTransformationSupport.handleTransformationEntity(arguments, stateRef);
            case _MgfEntity.OBJECT:
                return _MgfObjectNameSupport.handleObjectEntity(arguments, stateRef);
            case _MgfEntity.INCLUDE:
                return MgfReader.handleIncludedFile(arguments, stateRef);
            case _MgfEntity.IES:
                _MgfEntityControl.doWarning("ies entity not supported, skipped", stateRef);
                return MgfError.MGF_OK;
            default:
                return MgfError.MGF_OK;
        }
    }

    /**
    Opens the file of an "i" entity, named relative to the file that includes it
    */
    /// BORROW: `stateRef`: valid during the call.
    public static int mgfOpen(String includedName, _MgfReaderState stateRef)
    {
        String fileName = includedName;
        if ( stateRef.getInputs().getCurrent() != null ) {
            fileName = MgfIncludeResolver.resolve(includedName, stateRef.getInputs().getCurrent().getFileName());
        }
        /// BORROW: result of `_MgfInputStack.getIncludeResolver`; valid in this method.
        MgfIncludeResolver resolverRef = stateRef.getInputs().getIncludeResolver();
        /// OWN: ownership passes to the new input of the input stack, which holds it when popped.
        PersistenceElement source = resolverRef != null ? resolverRef.open(fileName) : null;
        if ( source == null ) {
            return MgfError.MGF_ERROR_CAN_NOT_OPEN_INPUT_FILE;
        }
        stateRef.getInputs().push(fileName, source);
        return MgfError.MGF_OK;
    }
}
