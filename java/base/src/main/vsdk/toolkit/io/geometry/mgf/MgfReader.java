package vsdk.toolkit.io.geometry.mgf;

import java.util.ArrayList;
import java.util.StringTokenizer;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.io.PersistenceElement;

/**
Reader of MGF scenes (doc/references/mgfFileFormatSpecs/). It reads lines
from a `PersistenceElement`, splits each line into words and gives each
entity to its handler (_MgfEntityControl.mgfHandle). An "i" entity reads the
included file through the same loop, inside a transform when it has one.
The scene goes to a `MgfSceneBuilder`, in input order.
*/
public class MgfReader {
    /**
    Parse current input line
    */
    /// BORROW: `stateRef`: valid during the call.
    private static int parseCurrentLine(_MgfReaderState stateRef)
    {
        // The words of the line are local to each call: the lines of an included
        // file are parsed while the words of its "i" entity are still in use
        ArrayList<String> words = new ArrayList<String>();
        // Copy line, removing the continuations
        StringBuilder buffer = new StringBuilder();
        String inputLine = stateRef.getInputs().getCurrent().getInputLine();
        for ( int i = 0; i < inputLine.length(); i++ ) {
            char current = inputLine.charAt(i);
            if ( current == '\\' && i + 1 < inputLine.length() && inputLine.charAt(i + 1) == '\n' ) {
                i++;
                continue;
            }
            buffer.append(current);
        }
        StringTokenizer tokenizer = new StringTokenizer(buffer.toString(), " \t\r\n\f\u000B");
        while ( tokenizer.hasMoreTokens() ) {
            words.add(tokenizer.nextToken());
        }
        if ( words.isEmpty() ) {
            // No words in line
            return MgfError.MGF_OK;
        }
        return _MgfEntityControl.mgfHandle(words, stateRef);
    }

    /// BORROW: `stateRef`: valid during the call.
    public static int handleIncludedFile(ArrayList<String> av, _MgfReaderState stateRef)
    {
        int ac = av.size();
        // Entity "xf arguments...", the transform arguments of the include
        ArrayList<String> transformArgument = new ArrayList<String>();
        ArrayList<String> transformClose = new ArrayList<String>();
        /// BORROW: result of `_MgfTransformStack.getCurrent`; valid in this method.
        _MgfTransformContext originTransformRef = stateRef.getTransforms().getCurrent();
        if ( ac < 2 ) {
            return MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
        }
        int rv = _MgfEntityControl.mgfOpen(av.get(1), stateRef);
        if ( rv != MgfError.MGF_OK ) {
            return rv;
        }
        /// BORROW: result of `_MgfInputStack.getCurrent`; valid in this method.
        _MgfInput includedRef = stateRef.getInputs().getCurrent();
        if ( ac > 2 ) {
            transformArgument.add(_MgfEntity.name(_MgfEntity.TRANSFORM));
            transformClose.add(_MgfEntity.name(_MgfEntity.TRANSFORM));
            for ( int i = 1; i < ac - 1; i++ ) {
                transformArgument.add(av.get(i + 1));
            }
            rv = _MgfEntityControl.mgfHandle(transformArgument, stateRef);
            if ( rv != MgfError.MGF_OK ) {
                stateRef.getInputs().pop();
                return rv;
            }
        }
        do {
            while ( stateRef.getInputs().getCurrent().readNextLine() ) {
                rv = parseCurrentLine(stateRef);
                if ( rv != MgfError.MGF_OK ) {
                    Logger.reportMessage(null, Logger.ERROR, "handleIncludedFile", String.format("%s: %d: %s:\n%s",
                        includedRef.getFileName(), includedRef.getLineNumber(),
                        MgfError.message(rv), includedRef.getInputLine()));
                    stateRef.getInputs().pop();
                    return MgfError.MGF_ERROR_IN_INCLUDED_FILE;
                }
            }
            if ( ac > 2 ) {
                rv = _MgfEntityControl.mgfHandle(transformClose, stateRef);
                if ( rv != MgfError.MGF_OK ) {
                    stateRef.getInputs().pop();
                    return rv;
                }
            }
        } while ( stateRef.getTransforms().getCurrent() != originTransformRef );
        stateRef.getInputs().pop();
        return MgfError.MGF_OK;
    }

    /**
    Reads one MGF stream; included files come from the resolver.
    @param sourceRef the scene, positioned at its start (not owned)
    @param sourceName the name of the scene, for diagnostics and to resolve
    the names of included files
    @param includesRef opens the files of "i" entities; null when there is
    none (an "i" entity is then an error)
    @return MGF_OK or the first error, already reported
    */
    /// BORROW: `sourceRef`: data of the caller, valid during the read.
    /// BORROW: `includesRef`: resolver of the caller, or null; valid during the read.
    /// BORROW: `builderRef`: scene builder of the caller; valid during the read.
    public static int read(
        PersistenceElement sourceRef,
        String sourceName,
        MgfIncludeResolver includesRef,
        MgfReaderConfiguration configuration,
        MgfSceneBuilder builderRef)
    {
        if ( configuration.getLightQuarterCircleDivs() <= 0 ) {
            Logger.reportMessage(null, Logger.ERROR, "", String.format("Number of quarter circle divisions of the lights (%d) should be positive", configuration.getLightQuarterCircleDivs()));
        }
        if ( configuration.getReflectorQuarterCircleDivs() <= 0 ) {
            Logger.reportMessage(null, Logger.ERROR, "", String.format("Number of quarter circle divisions of the reflectors (%d) should be positive", configuration.getReflectorQuarterCircleDivs()));
        }
        if ( sourceRef == null ) {
            Logger.reportMessage(null, Logger.ERROR, "", String.format("%s: %s", sourceName,
                MgfError.message(MgfError.MGF_ERROR_CAN_NOT_OPEN_INPUT_FILE)));
            return MgfError.MGF_ERROR_CAN_NOT_OPEN_INPUT_FILE;
        }
        _MgfReaderState state = new _MgfReaderState(configuration, includesRef, builderRef);
        builderRef.beginScene();
        _MgfObjectNameSupport.mgfObjectNewSurface(state);
        state.getInputs().pushReference(sourceName, sourceRef);
        int status = MgfError.MGF_OK;
        while ( status == MgfError.MGF_OK ) {
            if ( !state.getInputs().getCurrent().readNextLine() ) {
                break;
            }
            status = parseCurrentLine(state);
            if ( status != MgfError.MGF_OK ) {
                _MgfEntityControl.doError(MgfError.message(status), state);
            }
        }
        if ( status == MgfError.MGF_OK ) {
            _MgfObjectNameSupport.closeObjectsOpenAtEnd(state);
        }
        while ( state.getInputs().getCurrent() != null ) {
            state.getInputs().pop();
        }
        _MgfColorEntitySupport.initColorContextTables(state);
        _MgfVertexFaceEntitySupport.initGeometryContextTables(state);
        _MgfMaterialEntitySupport.initMaterialContextTables(state);
        if ( state.getGeometry().isInSurface() ) {
            _MgfObjectNameSupport.mgfObjectSurfaceDone(state);
        }
        builderRef.endScene();
        return status;
    }
}
