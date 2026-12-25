package vsdk.toolkit.io.geometry.mgf;

import java.util.ArrayList;

public class _MgfObjectNameSupport {
    /**
    Hierarchical object names tracking
    */
    /// BORROW: `stateRef`: valid during the call.
    public static void mgfObjectNewSurface(_MgfReaderState stateRef)
    {
        stateRef.getGeometry().getSceneBuilder().beginSurface();
        stateRef.getGeometry().setInSurface(true);
    }

    /**
    Handle an object entity statement
    */
    /// BORROW: `stateRef`: valid during the call.
    private static int handleObject2Entity(ArrayList<String> av, _MgfReaderState stateRef)
    {
        int ac = av.size();
        if ( ac == 1 ) {
            // Just pop top object
            return stateRef.getObjects().popName();
        }
        if ( ac != 2 ) {
            return MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
        }
        if ( !_MgfTokenValidator.isName(av.get(1)) ) {
            return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
        }
        return stateRef.getObjects().pushName(av.get(1));
    }

    /**
    Ends the current surface, named after the current object name, which is
    cleared when the builder keeps the surface
    */
    /// BORROW: `stateRef`: valid during the call.
    public static void mgfObjectSurfaceDone(_MgfReaderState stateRef)
    {
        if ( stateRef.getGeometry().getSceneBuilder().endSurface(stateRef.getGeometry().getCurrentObjectName()) ) {
            stateRef.getGeometry().setCurrentObjectName("");
        }
        stateRef.getGeometry().setInSurface(false);
    }

    /**
    Reports each object still open at the end of the input as an error, innermost
    first, and closes it as an "o" line would: the geometry read is kept, as
    after any other error of the input
    */
    /// BORROW: `stateRef`: valid during the call.
    public static void closeObjectsOpenAtEnd(_MgfReaderState stateRef)
    {
        ArrayList<String> endOfObject = new ArrayList<String>();
        endOfObject.add("o");
        while ( stateRef.getObjects().getNumberOfOpenObjects() > 0 ) {
            String message = String.format(
                "Object '%s' is not closed at the end of the file",
                stateRef.getObjects().getInnermostName());
            _MgfEntityControl.doError(message, stateRef);
            _MgfObjectNameSupport.handleObjectEntity(endOfObject, stateRef);
        }
    }

    /**
    Handle an object entity statement
    */
    /// BORROW: `stateRef`: valid during the call.
    public static int handleObjectEntity(ArrayList<String> argv, _MgfReaderState stateRef)
    {
        /// BORROW: result of `_MgfGeometryAssembly.getSceneBuilder`; valid in this method.
        MgfSceneBuilder builderRef = stateRef.getGeometry().getSceneBuilder();
        if ( argv.size() > 1 ) {
            // Beginning of a new object. As in RenderPark's reader, its name goes to the
            // surface ended here or, when the builder drops that surface, to the
            // next surface kept
            if ( stateRef.getGeometry().isInSurface() ) {
                stateRef.getGeometry().setCurrentObjectName(argv.get(1));
                _MgfObjectNameSupport.mgfObjectSurfaceDone(stateRef);
            }
            if ( !builderRef.beginObject() ) {
                _MgfEntityControl.doError("Objects are nested too deep for the scene builder", stateRef);
            }
            _MgfObjectNameSupport.mgfObjectNewSurface(stateRef);
        }
        else {
            // End of object definition
            if ( stateRef.getGeometry().isInSurface() ) {
                _MgfObjectNameSupport.mgfObjectSurfaceDone(stateRef);
            }
            int result = builderRef.endObject();
            if ( result == MgfSceneBuilder.OBJECT_STACK_UNDERFLOW ) {
                _MgfEntityControl.doError("Object stack underflow ... unbalanced 'o' contexts?", stateRef);
            }
            else if ( result == MgfSceneBuilder.OBJECT_CLOSED_WITH_GEOMETRY ) {
                _MgfObjectNameSupport.mgfObjectNewSurface(stateRef);
            }
        }
        return _MgfObjectNameSupport.handleObject2Entity(argv, stateRef);
    }
}
