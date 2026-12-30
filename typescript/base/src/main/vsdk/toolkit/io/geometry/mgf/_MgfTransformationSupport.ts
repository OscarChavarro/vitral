import { Matrix4x4d } from "../../../mathCore/linealAlgebra/Matrix4x4d.js";
import type { Vector3Dd } from "../../../mathCore/linealAlgebra/Vector3Dd.js";
import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { MgfError } from "./MgfError.js";
import { _MgfEntity } from "./_MgfEntity.js";
import { _MgfEntityControl } from "./_MgfEntityControl.js";
import type { _MgfReaderState } from "./_MgfReaderState.js";
import { _MgfTokenValidator } from "./_MgfTokenValidator.js";
import { _MgfTransform } from "./_MgfTransform.js";
import { _MgfTransformArray } from "./_MgfTransformArray.js";
import { _MgfTransformContext } from "./_MgfTransformContext.js";
import { _MgfTransformStack } from "./_MgfTransformStack.js";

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
export class _MgfTransformationSupport {
    // prettier-ignore
    private static readonly SHIFT_TABLE: readonly number[] = [
        15, 5, 11, 5, 6, 3, 9, 15,
        13, 2, 13, 5, 2, 12, 14, 11,
        11, 12, 12, 3, 2, 11, 8, 12,
        1, 12, 5, 4, 15, 9, 14, 5,
        13, 14, 2, 10, 10, 14, 12, 3,
        5, 5, 14, 6, 12, 11, 13, 9,
        12, 8, 1, 6, 5, 12, 7, 13,
        15, 8, 9, 2, 6, 11, 9, 11,
    ];

    private constructor() {}

    /**
    Compute unique ID from matrix: its 16 doubles, row after row, as 64
    little endian 16 bit words (the memory of the C++ reader's matrix).
    Each word shifted is below 2^31, so is the identifier.
    */
    private static computeUniqueId(xfm: Matrix4x4d): number {
        const bits = new DataView(new ArrayBuffer(8));
        let xid = 0;
        let i = 0;
        for (let row = 0; row < 4; row++) {
            for (let col = 0; col < 4; col++) {
                bits.setFloat64(0, xfm.get(row, col), true);
                for (let word = 0; word < 4; word++) {
                    const value = bits.getUint16(2 * word, true);
                    xid ^= value << _MgfTransformationSupport.SHIFT_TABLE[i & 63]!;
                    i++;
                }
            }
        }
        return xid;
    }

    private static d2r(a: number): number {
        return (Math.PI / 180.0) * a;
    }

    // The character at index, '\0' past the end, as in a C string
    private static at(text: string, index: number): string {
        return index < text.length ? text.charAt(index) : "\0";
    }

    /**
    Check argument list against format string
    */
    private static checkForBadArguments(av: ArrayList<string>, first: number, fl: string | null): number {
        // The arguments av[first], av[first + 1], ... against the format string
        const ac = av.size() - first;
        if (fl === null) {
            // No arguments?
            fl = "";
        }
        for (let formatIndex = 0; formatIndex < fl.length; formatIndex++) {
            const argumentIndex = formatIndex + 1;
            if (argumentIndex > ac) {
                return -1;
            }
            const argument = av.get(first + formatIndex);
            switch (fl.charAt(formatIndex)) {
                case "i": // Integer
                    if (!_MgfTokenValidator.isIntDelimited(argument, " \t\r\n")) {
                        return argumentIndex;
                    }
                    break;
                case "f": // Float
                    if (!_MgfTokenValidator.isFloatDelimited(argument, " \t\r\n")) {
                        return argumentIndex;
                    }
                    break;
                default: // Bad call!
                    return -1;
            }
        }
        return 0; // All's well
    }

    private static checkArgument(a: number, l: string, av: ArrayList<string>, i: number): boolean {
        if (
            _MgfTransformationSupport.at(av.get(i), a) !== "\0" ||
            _MgfTransformationSupport.checkForBadArguments(av, i + 1, l) !== 0
        ) {
            return false;
        }
        return true;
    }

    /**
    Put out name for this instance
    */
    /// BORROW: `apRef`, `stateRef`: valid during the call
    private static transformName(apRef: _MgfTransformArray | null, stateRef: _MgfReaderState): number {
        // Entity "o" (end of the instance) or "o aI.J." (start of instance I, J)
        const objectEntity = new ArrayList<string>();
        objectEntity.add(_MgfEntity.name(_MgfEntity.OBJECT));
        if (apRef !== null) {
            let name = "a";
            for (let i = 0; i < apRef.getNumberOfDimensions(); i++) {
                name += apRef.getDimension(i).getCounterText();
                name += ".";
            }
            objectEntity.add(name);
        }
        return _MgfEntityControl.mgfHandle(objectEntity, stateRef);
    }

    /**
    Number of arrays "-a n" in the arguments of an "xf" entity, or -1 when an
    array has no size
    */
    private static arrayDimensions(av: ArrayList<string>): number {
        let nDim = 0;
        for (let i = 1; i < av.size(); i++) {
            if (av.get(i) === "-a") {
                if (i + 1 >= av.size()) {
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
    /// BORROW: `stateRef`: valid during the call
    /// OWN (return): new context, or null for too many dimensions; the caller gives it to the transform stack
    private static newTransform(av: ArrayList<string>, stateRef: _MgfReaderState): _MgfTransformContext | null {
        const nDim = _MgfTransformationSupport.arrayDimensions(av);
        if (nDim > _MgfTransformArray.TRANSFORM_MAXIMUM_DIMENSIONS) {
            return null;
        }
        const arguments_ = new ArrayList<string>(av.size() - 1);
        for (let i = 1; i < av.size(); i++) {
            arguments_.add(av.get(i));
        }
        /// OWN: handed to the new `_MgfTransformContext`
        let array: _MgfTransformArray | null = null;
        if (nDim !== 0) {
            /// BORROW: result of `_MgfInputStack.getCurrent`; valid in this function
            const inputRef = stateRef.getInputs().getCurrent()!;
            array = new _MgfTransformArray(inputRef.getId(), inputRef.getLineNumber());
            inputRef.beginArray();
            for (let i = 0; i < arguments_.size(); i++) {
                if (arguments_.get(i) === "-a") {
                    i++;
                    array.addDimension(_MgfTokenValidator.toShort(_MgfTokenValidator.parseInt(arguments_.get(i))));
                }
            }
        }
        const argumentCount =
            ((arguments_.size() + _MgfTransformStack.argumentCountFor(stateRef.getTransforms().getCurrent())) << 16) >>
            16;
        return new _MgfTransformContext(arguments_, array, argumentCount);
    }

    /**
    The arguments of an "xf" entity as they are applied: each array "-a n"
    becomes the iteration "-i counter", with the current counter of the array
    */
    /// BORROW: `specRef`: valid during the call
    private static appliedArguments(specRef: _MgfTransformContext): ArrayList<string> {
        const arguments_ = specRef.getArguments();
        const applied = new ArrayList<string>(arguments_.size());
        let dimension = 0;
        for (let i = 0; i < arguments_.size(); i++) {
            if (arguments_.get(i) === "-a") {
                applied.add("-i");
                applied.add(specRef.getArray()!.getDimension(dimension++).getCounterText());
                i++;
            } else {
                applied.add(arguments_.get(i));
            }
        }
        return applied;
    }

    /**
    Transform a point by the current matrix
    */
    /// BORROW: `stateRef`: valid during the call
    public static mgfTransformPoint(v2: Vector3Dd, stateRef: _MgfReaderState): Vector3Dd {
        /// BORROW: result of `_MgfTransformStack.getCurrent`; valid in this function
        const currentRef = stateRef.getTransforms().getCurrent();
        if (currentRef === null) {
            return v2;
        }
        return currentRef.getTransform().getTransformMatrix().transformPoint(v2);
    }

    /**
    Transform a vector using current matrix
    */
    /// BORROW: `stateRef`: valid during the call
    public static mgfTransformVector(v2: Vector3Dd, stateRef: _MgfReaderState): Vector3Dd {
        /// BORROW: result of `_MgfTransformStack.getCurrent`; valid in this function
        const currentRef = stateRef.getTransforms().getCurrent();
        if (currentRef === null) {
            return v2;
        }
        return currentRef.getTransform().getTransformMatrix().transformDirection(v2);
    }

    /// BORROW: `retRef`: valid during the call
    private static finish(
        count: number,
        retRef: _MgfTransform,
        transformMatrix: Matrix4x4d,
        scaTransform: number,
    ): void {
        while (count-- > 0) {
            retRef.append(transformMatrix, scaTransform);
        }
    }

    /**
    Get transform specification
    @param retRef receives the transform, from the identity
    */
    /// BORROW: `retRef`: valid during the call
    private static xf(retRef: _MgfTransform, av: ArrayList<string>): number {
        const ac = av.size();
        let counter = 1;
        let transformMatrix = Matrix4x4d.identityMatrix();
        let scaTransform = 1.0;
        let i: number;
        let tmp: number;
        const at = _MgfTransformationSupport.at;
        const checkArgument = _MgfTransformationSupport.checkArgument;
        const finish = _MgfTransformationSupport.finish;
        for (i = 0; i < ac && av.get(i).charAt(0) === "-"; i++) {
            const m4: number[][] = [
                [1.0, 0.0, 0.0, 0.0],
                [0.0, 1.0, 0.0, 0.0],
                [0.0, 0.0, 1.0, 0.0],
                [0.0, 0.0, 0.0, 1.0],
            ];
            const r0 = m4[0]!;
            const r1 = m4[1]!;
            const r2 = m4[2]!;
            const r3 = m4[3]!;
            switch (at(av.get(i), 1)) {
                case "t":
                    // Translate
                    if (!checkArgument(2, "fff", av, i)) {
                        finish(counter, retRef, transformMatrix, scaTransform);
                        return i;
                    }
                    r3[0] = _MgfTokenValidator.parseFloat(av.get(++i));
                    r3[1] = _MgfTokenValidator.parseFloat(av.get(++i));
                    r3[2] = _MgfTokenValidator.parseFloat(av.get(++i));
                    break;
                case "r":
                    // Rotate
                    switch (at(av.get(i), 2)) {
                        case "x":
                            if (!checkArgument(3, "f", av, i)) {
                                finish(counter, retRef, transformMatrix, scaTransform);
                                return i;
                            }
                            tmp = _MgfTransformationSupport.d2r(_MgfTokenValidator.parseFloat(av.get(++i)));
                            r1[1] = r2[2] = Math.cos(tmp);
                            r2[1] = -(r1[2] = Math.sin(tmp));
                            break;
                        case "y":
                            if (!checkArgument(3, "f", av, i)) {
                                finish(counter, retRef, transformMatrix, scaTransform);
                                return i;
                            }
                            tmp = _MgfTransformationSupport.d2r(_MgfTokenValidator.parseFloat(av.get(++i)));
                            r0[0] = r2[2] = Math.cos(tmp);
                            r0[2] = -(r2[0] = Math.sin(tmp));
                            break;
                        case "z":
                            if (!checkArgument(3, "f", av, i)) {
                                finish(counter, retRef, transformMatrix, scaTransform);
                                return i;
                            }
                            tmp = _MgfTransformationSupport.d2r(_MgfTokenValidator.parseFloat(av.get(++i)));
                            r0[0] = r1[1] = Math.cos(tmp);
                            r1[0] = -(r0[1] = Math.sin(tmp));
                            break;
                        default:
                            finish(counter, retRef, transformMatrix, scaTransform);
                            return i;
                    }
                    break;
                case "s":
                    // Scale
                    if (!checkArgument(2, "f", av, i)) {
                        finish(counter, retRef, transformMatrix, scaTransform);
                        return i;
                    }
                    tmp = _MgfTokenValidator.parseFloat(av.get(i + 1));
                    if (tmp === 0.0) {
                        finish(counter, retRef, transformMatrix, scaTransform);
                        return i;
                    }
                    scaTransform *= r0[0] = r1[1] = r2[2] = tmp;
                    i++;
                    break;
                case "m":
                    // Mirror
                    switch (at(av.get(i), 2)) {
                        case "x":
                            if (!checkArgument(3, "", av, i)) {
                                finish(counter, retRef, transformMatrix, scaTransform);
                                return i;
                            }
                            scaTransform *= r0[0] = -1.0;
                            break;
                        case "y":
                            if (!checkArgument(3, "", av, i)) {
                                finish(counter, retRef, transformMatrix, scaTransform);
                                return i;
                            }
                            scaTransform *= r1[1] = -1.0;
                            break;
                        case "z":
                            if (!checkArgument(3, "", av, i)) {
                                finish(counter, retRef, transformMatrix, scaTransform);
                                return i;
                            }
                            scaTransform *= r2[2] = -1.0;
                            break;
                        default:
                            finish(counter, retRef, transformMatrix, scaTransform);
                            return i;
                    }
                    break;
                case "i":
                    // Iterate
                    if (!checkArgument(2, "i", av, i)) {
                        finish(counter, retRef, transformMatrix, scaTransform);
                        return i;
                    }
                    while (counter-- > 0) {
                        retRef.append(transformMatrix, scaTransform);
                    }
                    counter = _MgfTokenValidator.toInt(_MgfTokenValidator.parseInt(av.get(++i)));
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
    /// BORROW: `stateRef`: valid during the call
    public static handleTransformationEntity(av: ArrayList<string>, stateRef: _MgfReaderState): number {
        const ac = av.size();
        const stack = stateRef.getTransforms();
        /// ARENA: context of the transform stack; released by the stack when popped
        let specRef: _MgfTransformContext | null;
        let n: number;
        if (ac === 1) {
            // Something with existing transform
            specRef = stateRef.getTransforms().getCurrent();
            if (specRef === null) {
                return MgfError.MGF_ERROR_UNMATCHED_CONTEXT_CLOSE;
            }
            n = -1;
            /// BORROW: result of `_MgfTransformContext.getArray`; valid in this function
            const apRef = specRef.getArray();
            if (apRef !== null) {
                // check for iteration
                _MgfTransformationSupport.transformName(null, stateRef);
                n = apRef.getNumberOfDimensions();
                while (n-- !== 0) {
                    if (apRef.getDimension(n).advance()) {
                        break;
                    }
                    apRef.getDimension(n).restart();
                }
                if (n >= 0) {
                    if (apRef.getStartingInputId() !== stateRef.getInputs().getCurrent()!.getId()) {
                        return MgfError.MGF_ERROR_FILE_SEEK_ERROR;
                    }
                    const rv = stateRef.getInputs().getCurrent()!.rewindTo(apRef.getStartingLineNumber());
                    if (rv !== MgfError.MGF_OK) {
                        return rv;
                    }
                    apRef.getDimension(n).updateCounterText();
                    _MgfTransformationSupport.transformName(apRef, stateRef);
                }
            }
            if (n < 0) {
                // Pop transform
                if (apRef !== null && apRef.getStartingInputId() === stateRef.getInputs().getCurrent()!.getId()) {
                    stateRef.getInputs().getCurrent()!.endArray();
                }
                stack.pop();
                return MgfError.MGF_OK;
            }
        } else {
            // Allocate transform
            if (_MgfTransformationSupport.arrayDimensions(av) < 0) {
                return MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
            }
            specRef = _MgfTransformationSupport.newTransform(av, stateRef);
            if (specRef === null) {
                return MgfError.MGF_ERROR_OUT_OF_MEMORY;
            }
            if (specRef.getArray() !== null) {
                _MgfTransformationSupport.transformName(specRef.getArray(), stateRef);
            }
            stack.push(specRef);
        }
        // Translate new specification
        /// BORROW: result of `_MgfTransformContext.getPrevious`; valid in this function
        const previousRef = specRef.getPrevious();
        n = _MgfTransformStack.argumentCountFor(specRef);
        n -= _MgfTransformStack.argumentCountFor(previousRef); // Incremental comp. is more eff.
        const transform = new _MgfTransform();
        if (_MgfTransformationSupport.xf(transform, _MgfTransformationSupport.appliedArguments(specRef)) !== n) {
            return MgfError.MGF_ERROR_ARGUMENT_TYPE;
        }
        // Check for vertex reversal
        let reversed = transform.removeMirror();
        // Compute total transformation
        if (previousRef !== null) {
            transform.append(
                previousRef.getTransform().getTransformMatrix(),
                previousRef.getTransform().getScaleFactor(),
            );
            reversed = reversed !== previousRef.isReversed();
        }
        specRef.setTransform(
            transform,
            reversed,
            _MgfTransformationSupport.computeUniqueId(transform.getTransformMatrix()),
        ); // Compute unique ID
        return MgfError.MGF_OK;
    }
}
