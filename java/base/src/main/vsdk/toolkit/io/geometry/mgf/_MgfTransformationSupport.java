package vsdk.toolkit.io.geometry.mgf;

import java.util.ArrayList;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/**
The transformation handler should do most of the work that needs
doing. Just pass it any xf entities, then use the associated
functions to transform and translate positions, transform vectors
(without translation), rotate vectors (without scaling) and scale
values appropriately.
The routines mgfTransformPoint and mgfTransformVector take a 3-D vector
and give it transformed.
Routines for 4x4 homogeneous, rigid-body transformations
*/
public class _MgfTransformationSupport {
    private static final int[] SHIFT_TABLE = {
        15, 5, 11, 5, 6, 3, 9, 15,
        13, 2, 13, 5, 2, 12, 14, 11,
        11, 12, 12, 3, 2, 11, 8, 12,
        1, 12, 5, 4, 15, 9, 14, 5,
        13, 14, 2, 10, 10, 14, 12, 3,
        5, 5, 14, 6, 12, 11, 13, 9,
        12, 8, 1, 6, 5, 12, 7, 13,
        15, 8, 9, 2, 6, 11, 9, 11
    };

    /**
    Compute unique ID from matrix: its 16 doubles, row after row, as 64
    little endian 16 bit words (the memory of the C++ reader's matrix)
    */
    /// BORROW: `xfmRef`: valid during the call.
    private static long computeUniqueId(Matrix4x4d xfmRef)
    {
        long xid = 0;
        int i = 0;
        for ( int row = 0; row < 4; row++ ) {
            for ( int col = 0; col < 4; col++ ) {
                long bits = Double.doubleToRawLongBits(xfmRef.get(row, col));
                for ( int word = 0; word < 4; word++ ) {
                    int value = (int)((bits >>> (16 * word)) & 0xFFFF);
                    xid ^= (long)(value << SHIFT_TABLE[i & 63]);
                    i++;
                }
            }
        }
        return xid;
    }

    private static double d2r(double a)
    {
        return (Math.PI / 180.0) * a;
    }

    // The character at index, '\0' past the end, as in a C string
    private static char at(String text, int index)
    {
        return index < text.length() ? text.charAt(index) : '\0';
    }

    /**
    Check argument list against format string
    */
    private static int checkForBadArguments(ArrayList<String> av, int first, String fl)
    {
        // The arguments av[first], av[first + 1], ... against the format string
        int ac = av.size() - first;
        if ( fl == null ) {
            // No arguments?
            fl = "";
        }
        for ( int formatIndex = 0; formatIndex < fl.length(); formatIndex++ ) {
            int argumentIndex = formatIndex + 1;
            if ( argumentIndex > ac ) {
                return -1;
            }
            String argument = av.get(first + formatIndex);
            switch ( fl.charAt(formatIndex) ) {
                case 'i': // Integer
                    if ( !_MgfTokenValidator.isIntDelimited(argument, " \t\r\n") ) {
                        return argumentIndex;
                    }
                    break;
                case 'f': // Float
                    if ( !_MgfTokenValidator.isFloatDelimited(argument, " \t\r\n") ) {
                        return argumentIndex;
                    }
                    break;
                default: // Bad call!
                    return -1;
            }
        }
        return 0; // All's well
    }

    private static boolean checkArgument(int a, String l, ArrayList<String> av, int i)
    {
        if ( at(av.get(i), a) != '\0' || checkForBadArguments(av, i + 1, l) != 0 ) {
            return false;
        }
        return true;
    }

    /**
    Put out name for this instance
    */
    /// BORROW: `apRef`, `stateRef`: valid during the call.
    private static int transformName(_MgfTransformArray apRef, _MgfReaderState stateRef)
    {
        // Entity "o" (end of the instance) or "o aI.J." (start of instance I, J)
        ArrayList<String> objectEntity = new ArrayList<String>();
        objectEntity.add(_MgfEntity.name(_MgfEntity.OBJECT));
        if ( apRef != null ) {
            StringBuilder name = new StringBuilder();
            name.append('a');
            for ( int i = 0; i < apRef.getNumberOfDimensions(); i++ ) {
                name.append(apRef.getDimension(i).getCounterText());
                name.append('.');
            }
            objectEntity.add(name.toString());
        }
        return _MgfEntityControl.mgfHandle(objectEntity, stateRef);
    }

    /**
    Number of arrays "-a n" in the arguments of an "xf" entity, or -1 when an
    array has no size
    */
    private static int arrayDimensions(ArrayList<String> av)
    {
        int nDim = 0;
        for ( int i = 1; i < av.size(); i++ ) {
            if ( av.get(i).equals("-a") ) {
                if ( i + 1 >= av.size() ) {
                    return -1;
                }
                nDim++;
                i++;
            }
        }
        return nDim;
    }

    /**
    Allocate new transform structure for the "xf" entity av
    */
    /// BORROW: `stateRef`: valid during the call.
    /// OWN (return): new context, or null for too many dimensions; the caller gives it to the
    /// transform stack.
    private static _MgfTransformContext newTransform(ArrayList<String> av, _MgfReaderState stateRef)
    {
        int nDim = arrayDimensions(av);
        if ( nDim > _MgfTransformArray.TRANSFORM_MAXIMUM_DIMENSIONS ) {
            return null;
        }
        ArrayList<String> arguments = new ArrayList<String>(av.size() - 1);
        for ( int i = 1; i < av.size(); i++ ) {
            arguments.add(av.get(i));
        }
        /// OWN: handed to `array`.
        _MgfTransformArray array = null;
        if ( nDim != 0 ) {
            /// BORROW: result of `_MgfInputStack.getCurrent`; valid in this method.
            _MgfInput inputRef = stateRef.getInputs().getCurrent();
            array = new _MgfTransformArray(inputRef.getId(), inputRef.getLineNumber());
            inputRef.beginArray();
            for ( int i = 0; i < arguments.size(); i++ ) {
                if ( arguments.get(i).equals("-a") ) {
                    i++;
                    array.addDimension((short)_MgfTokenValidator.parseInt(arguments.get(i)));
                }
            }
        }
        short argumentCount = (short)(arguments.size() + _MgfTransformStack.argumentCountFor(stateRef.getTransforms().getCurrent()));
        return new _MgfTransformContext(arguments, array, argumentCount);
    }

    /**
    The arguments of an "xf" entity as they are applied: each array "-a n"
    becomes the iteration "-i counter", with the current counter of the array
    */
    /// BORROW: `specRef`: valid during the call.
    private static ArrayList<String> appliedArguments(_MgfTransformContext specRef)
    {
        ArrayList<String> arguments = specRef.getArguments();
        ArrayList<String> applied = new ArrayList<String>(arguments.size());
        int dimension = 0;
        for ( int i = 0; i < arguments.size(); i++ ) {
            if ( arguments.get(i).equals("-a") ) {
                applied.add("-i");
                applied.add(specRef.getArray().getDimension(dimension++).getCounterText());
                i++;
            }
            else {
                applied.add(arguments.get(i));
            }
        }
        return applied;
    }

    /**
    Transform a point by the current matrix
    */
    /// BORROW: `v2Ref`, `stateRef`: valid during the call.
    public static Vector3Dd mgfTransformPoint(Vector3Dd v2Ref, _MgfReaderState stateRef)
    {
        if ( stateRef.getTransforms().getCurrent() == null ) {
            return v2Ref;
        }
        return stateRef.getTransforms().getCurrent().getTransform().getTransformMatrix().transformPoint(v2Ref);
    }

    /**
    Transform a vector using current matrix
    */
    /// BORROW: `v2Ref`, `stateRef`: valid during the call.
    public static Vector3Dd mgfTransformVector(Vector3Dd v2Ref, _MgfReaderState stateRef)
    {
        if ( stateRef.getTransforms().getCurrent() == null ) {
            return v2Ref;
        }
        return stateRef.getTransforms().getCurrent().getTransform().getTransformMatrix().transformDirection(v2Ref);
    }

    /// BORROW: `retRef`, `transformMatrixRef`: valid during the call.
    private static void finish(int count, _MgfTransform retRef, Matrix4x4d transformMatrixRef, double scaTransform)
    {
        while ( count-- > 0 ) {
            retRef.append(transformMatrixRef, scaTransform);
        }
    }

    /**
    Get transform specification
    @param retRef receives the transform, from the identity
    */
    /// BORROW: `retRef`: valid during the call.
    private static int xf(_MgfTransform retRef, ArrayList<String> av)
    {
        int ac = av.size();
        int counter = 1;
        Matrix4x4d transformMatrix = Matrix4x4d.identityMatrix();
        double scaTransform = 1.0;
        int i;
        double tmp;
        for ( i = 0; i < ac && av.get(i).charAt(0) == '-'; i++ ) {
            double[][] m4 = {
                {1.0, 0.0, 0.0, 0.0},
                {0.0, 1.0, 0.0, 0.0},
                {0.0, 0.0, 1.0, 0.0},
                {0.0, 0.0, 0.0, 1.0}
            };
            switch ( at(av.get(i), 1) ) {
                case 't':
                    // Translate
                    if ( !checkArgument(2, "fff", av, i) ) {
                        finish(counter, retRef, transformMatrix, scaTransform);
                        return i;
                    }
                    m4[3][0] = _MgfTokenValidator.parseFloat(av.get(++i));
                    m4[3][1] = _MgfTokenValidator.parseFloat(av.get(++i));
                    m4[3][2] = _MgfTokenValidator.parseFloat(av.get(++i));
                    break;
                case 'r':
                    // Rotate
                    switch ( at(av.get(i), 2) ) {
                        case 'x':
                            if ( !checkArgument(3, "f", av, i) ) {
                                finish(counter, retRef, transformMatrix, scaTransform);
                                return i;
                            }
                            tmp = d2r(_MgfTokenValidator.parseFloat(av.get(++i)));
                            m4[1][1] = m4[2][2] = Math.cos(tmp);
                            m4[2][1] = -(m4[1][2] = Math.sin(tmp));
                            break;
                        case 'y':
                            if ( !checkArgument(3, "f", av, i) ) {
                                finish(counter, retRef, transformMatrix, scaTransform);
                                return i;
                            }
                            tmp = d2r(_MgfTokenValidator.parseFloat(av.get(++i)));
                            m4[0][0] = m4[2][2] = Math.cos(tmp);
                            m4[0][2] = -(m4[2][0] = Math.sin(tmp));
                            break;
                        case 'z':
                            if ( !checkArgument(3, "f", av, i) ) {
                                finish(counter, retRef, transformMatrix, scaTransform);
                                return i;
                            }
                            tmp = d2r(_MgfTokenValidator.parseFloat(av.get(++i)));
                            m4[0][0] = m4[1][1] = Math.cos(tmp);
                            m4[1][0] = -(m4[0][1] = Math.sin(tmp));
                            break;
                        default:
                            finish(counter, retRef, transformMatrix, scaTransform);
                            return i;
                    }
                    break;
                case 's':
                    // Scale
                    if ( !checkArgument(2, "f", av, i) ) {
                        finish(counter, retRef, transformMatrix, scaTransform);
                        return i;
                    }
                    tmp = _MgfTokenValidator.parseFloat(av.get(i + 1));
                    if ( tmp == 0.0 ) {
                        finish(counter, retRef, transformMatrix, scaTransform);
                        return i;
                    }
                    scaTransform *=
                    m4[0][0] =
                    m4[1][1] =
                    m4[2][2] = tmp;
                    i++;
                    break;
                case 'm':
                    // Mirror
                    switch ( at(av.get(i), 2) ) {
                        case 'x':
                            if ( !checkArgument(3, "", av, i) ) {
                                finish(counter, retRef, transformMatrix, scaTransform);
                                return i;
                            }
                            scaTransform *=
                            m4[0][0] = -1.0;
                            break;
                        case 'y':
                            if ( !checkArgument(3, "", av, i) ) {
                                finish(counter, retRef, transformMatrix, scaTransform);
                                return i;
                            }
                            scaTransform *=
                            m4[1][1] = -1.0;
                            break;
                        case 'z':
                            if ( !checkArgument(3, "", av, i) ) {
                                finish(counter, retRef, transformMatrix, scaTransform);
                                return i;
                            }
                            scaTransform *=
                            m4[2][2] = -1.0;
                            break;
                        default:
                            finish(counter, retRef, transformMatrix, scaTransform);
                            return i;
                    }
                    break;
                case 'i':
                    // Iterate
                    if ( !checkArgument(2, "i", av, i) ) {
                        finish(counter, retRef, transformMatrix, scaTransform);
                        return i;
                    }
                    while ( counter-- > 0 ) {
                        retRef.append(transformMatrix, scaTransform);
                    }
                    counter = (int)_MgfTokenValidator.parseInt(av.get(++i));
                    transformMatrix = Matrix4x4d.identityMatrix();
                    scaTransform = 1.0;
                    continue;
                default:
                    finish(counter, retRef, transformMatrix, scaTransform);
                    return i;
            }
            transformMatrix = transformMatrix.multiply(new Matrix4x4d(m4));
        }
        finish(counter, retRef, transformMatrix, scaTransform);
        return i;
    }

    /**
    Handle xf entity
    */
    /// BORROW: `stateRef`: valid during the call.
    public static int handleTransformationEntity(ArrayList<String> av, _MgfReaderState stateRef)
    {
        int ac = av.size();
        _MgfTransformStack stack = stateRef.getTransforms();
        /// ARENA: context of the transform stack; released by the stack when popped.
        _MgfTransformContext specRef;
        int n;
        if ( ac == 1 ) {
            // Something with existing transform
            specRef = stateRef.getTransforms().getCurrent();
            if ( specRef == null ) {
                return MgfError.MGF_ERROR_UNMATCHED_CONTEXT_CLOSE;
            }
            n = -1;
            /// BORROW: result of `_MgfTransformContext.getArray`; valid in this method.
            _MgfTransformArray apRef = specRef.getArray();
            if ( apRef != null ) {
                // check for iteration
                transformName(null, stateRef);
                n = apRef.getNumberOfDimensions();
                while ( n-- != 0 ) {
                    if ( apRef.getDimension(n).advance() ) {
                        break;
                    }
                    apRef.getDimension(n).restart();
                }
                if ( n >= 0 ) {
                    if ( apRef.getStartingInputId() != stateRef.getInputs().getCurrent().getId() ) {
                        return MgfError.MGF_ERROR_FILE_SEEK_ERROR;
                    }
                    int rv = stateRef.getInputs().getCurrent().rewindTo(apRef.getStartingLineNumber());
                    if ( rv != MgfError.MGF_OK ) {
                        return rv;
                    }
                    apRef.getDimension(n).updateCounterText();
                    transformName(apRef, stateRef);
                }
            }
            if ( n < 0 ) {
                // Pop transform
                if ( apRef != null && apRef.getStartingInputId() == stateRef.getInputs().getCurrent().getId() ) {
                    stateRef.getInputs().getCurrent().endArray();
                }
                stack.pop();
                return MgfError.MGF_OK;
            }
        }
        else {
            // Allocate transform
            if ( arrayDimensions(av) < 0 ) {
                return MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
            }
            specRef = newTransform(av, stateRef);
            if ( specRef == null ) {
                return MgfError.MGF_ERROR_OUT_OF_MEMORY;
            }
            if ( specRef.getArray() != null ) {
                transformName(specRef.getArray(), stateRef);
            }
            stack.push(specRef);
        }
        // Translate new specification
        /// BORROW: result of `_MgfTransformContext.getPrevious`; valid in this method.
        _MgfTransformContext previousRef = specRef.getPrevious();
        n = _MgfTransformStack.argumentCountFor(specRef);
        n -= _MgfTransformStack.argumentCountFor(previousRef); // Incremental comp. is more eff.
        _MgfTransform transform = new _MgfTransform();
        if ( xf(transform, appliedArguments(specRef)) != n ) {
            return MgfError.MGF_ERROR_ARGUMENT_TYPE;
        }
        // Check for vertex reversal
        boolean reversed = transform.removeMirror();
        // Compute total transformation
        if ( previousRef != null ) {
            transform.append(previousRef.getTransform().getTransformMatrix(), previousRef.getTransform().getScaleFactor());
            reversed = reversed != previousRef.isReversed();
        }
        specRef.setTransform(transform, reversed, computeUniqueId(transform.getTransformMatrix())); // Compute unique ID
        return MgfError.MGF_OK;
    }
}
