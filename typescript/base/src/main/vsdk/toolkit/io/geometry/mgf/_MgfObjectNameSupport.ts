import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { MgfError } from "./MgfError.js";
import { MgfSceneBuilder } from "./MgfSceneBuilder.js";
import { _MgfEntityControl } from "./_MgfEntityControl.js";
import type { _MgfReaderState } from "./_MgfReaderState.js";
import { _MgfTokenValidator } from "./_MgfTokenValidator.js";

export class _MgfObjectNameSupport {
    private constructor() {}

    /**
    Hierarchical object names tracking
    */
    /// BORROW: `stateRef`: valid during the call
    public static mgfObjectNewSurface(stateRef: _MgfReaderState): void {
        stateRef.getGeometry().getSceneBuilder().beginSurface();
        stateRef.getGeometry().setInSurface(true);
    }

    /**
    Handle an object entity statement
    */
    /// BORROW: `stateRef`: valid during the call
    private static handleObject2Entity(av: ArrayList<string>, stateRef: _MgfReaderState): number {
        const ac = av.size();
        if (ac === 1) {
            // Just pop top object
            return stateRef.getObjects().popName();
        }
        if (ac !== 2) {
            return MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
        }
        if (!_MgfTokenValidator.isName(av.get(1))) {
            return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
        }
        return stateRef.getObjects().pushName(av.get(1));
    }

    /**
    Ends the current surface, named after the current object name, which is
    cleared when the builder keeps the surface
    */
    /// BORROW: `stateRef`: valid during the call
    public static mgfObjectSurfaceDone(stateRef: _MgfReaderState): void {
        if (stateRef.getGeometry().getSceneBuilder().endSurface(stateRef.getGeometry().getCurrentObjectName())) {
            stateRef.getGeometry().setCurrentObjectName("");
        }
        stateRef.getGeometry().setInSurface(false);
    }

    /**
    Reports each object still open at the end of the input as an error, innermost
    first, and closes it as an "o" line would: the geometry read is kept, as
    after any other error of the input
    */
    /// BORROW: `stateRef`: valid during the call
    public static closeObjectsOpenAtEnd(stateRef: _MgfReaderState): void {
        const endOfObject = new ArrayList<string>();
        endOfObject.add("o");
        while (stateRef.getObjects().getNumberOfOpenObjects() > 0) {
            const message = `Object '${stateRef.getObjects().getInnermostName()}' is not closed at the end of the file`;
            _MgfEntityControl.doError(message, stateRef);
            _MgfObjectNameSupport.handleObjectEntity(endOfObject, stateRef);
        }
    }

    /**
    Handle an object entity statement
    */
    /// BORROW: `stateRef`: valid during the call
    public static handleObjectEntity(argv: ArrayList<string>, stateRef: _MgfReaderState): number {
        /// BORROW: result of `_MgfGeometryAssembly.getSceneBuilder`; valid in this function
        const builderRef = stateRef.getGeometry().getSceneBuilder();
        if (argv.size() > 1) {
            // Beginning of a new object. As in RenderPark's reader, its name goes to the
            // surface ended here or, when the builder drops that surface, to the
            // next surface kept
            if (stateRef.getGeometry().isInSurface()) {
                stateRef.getGeometry().setCurrentObjectName(argv.get(1));
                _MgfObjectNameSupport.mgfObjectSurfaceDone(stateRef);
            }
            if (!builderRef.beginObject()) {
                _MgfEntityControl.doError("Objects are nested too deep for the scene builder", stateRef);
            }
            _MgfObjectNameSupport.mgfObjectNewSurface(stateRef);
        } else {
            // End of object definition
            if (stateRef.getGeometry().isInSurface()) {
                _MgfObjectNameSupport.mgfObjectSurfaceDone(stateRef);
            }
            const result = builderRef.endObject();
            if (result === MgfSceneBuilder.OBJECT_STACK_UNDERFLOW) {
                _MgfEntityControl.doError("Object stack underflow ... unbalanced 'o' contexts?", stateRef);
            } else if (result === MgfSceneBuilder.OBJECT_CLOSED_WITH_GEOMETRY) {
                _MgfObjectNameSupport.mgfObjectNewSurface(stateRef);
            }
        }
        return _MgfObjectNameSupport.handleObject2Entity(argv, stateRef);
    }
}
