import { VSDK } from "../../../common/VSDK.js";
import type { ArrayList } from "../../../../../java/util/ArrayList.js";
import { MgfColor } from "./MgfColor.js";
import { MgfError } from "./MgfError.js";
import { _MgfEntity } from "./_MgfEntity.js";
import { _MgfEntityControl } from "./_MgfEntityControl.js";
import type { _MgfReaderState } from "./_MgfReaderState.js";
import { _MgfTokenValidator } from "./_MgfTokenValidator.js";

export class _MgfColorEntitySupport {
    private constructor() {}

    /**
    Handle color entity
    */
    /// BORROW: `stateRef`: valid during the call
    public static handleColorEntity(av: ArrayList<string>, stateRef: _MgfReaderState): number {
        const ac = av.size();
        const colors = stateRef.getColors();
        /// BORROW: result of `_MgfColorRegistry.find`; valid in this function
        let templateColorRef: MgfColor | null;
        switch (_MgfEntity.number(av.get(0))) {
            case _MgfEntity.COLOR:
                // Get/set color context
                if (ac > 4) {
                    return MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
                }
                if (ac === 1) {
                    // Set unnamed color context
                    colors.selectUnnamed();
                    return MgfError.MGF_OK;
                }
                if (!_MgfTokenValidator.isName(av.get(1))) {
                    return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
                }
                colors.setCurrent(colors.find(av.get(1))); // Lookup context
                if (ac === 2) {
                    // Re-establish previous context
                    if (colors.getCurrentColor() === null) {
                        return MgfError.MGF_ERROR_UNDEFINED_REFERENCE;
                    }
                    return MgfError.MGF_OK;
                }
                if (av.get(2) !== "=") {
                    return MgfError.MGF_ERROR_ARGUMENT_TYPE;
                }
                if (colors.getCurrentColor() === null) {
                    // Create new color context
                    colors.setCurrent(colors.create(av.get(1)));
                }
                if (ac === 3) {
                    // Use default template
                    colors.getCurrentColor()!.assign(MgfColor.getDefault());
                    return MgfError.MGF_OK;
                }
                templateColorRef = colors.find(av.get(3)); // Lookup template
                if (templateColorRef === null) {
                    return MgfError.MGF_ERROR_UNDEFINED_REFERENCE;
                }
                colors.getCurrentColor()!.assign(templateColorRef);
                return MgfError.MGF_OK;
            case _MgfEntity.CXY: {
                // Assign CIE XY value
                if (ac !== 3) {
                    return MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
                }
                if (!_MgfTokenValidator.isFloat(av.get(1)) || !_MgfTokenValidator.isFloat(av.get(2))) {
                    return MgfError.MGF_ERROR_ARGUMENT_TYPE;
                }
                const x = _MgfTokenValidator.parseFloat(av.get(1));
                const y = _MgfTokenValidator.parseFloat(av.get(2));
                const insideLocus = MgfColor.isInsideSpectralLocus(x, y);
                if (!insideLocus && stateRef.getConfiguration().isStrict()) {
                    return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
                }
                const status = colors.getCurrentColor()!.setChromaticity(x, y);
                if (status === MgfError.MGF_OK && !insideLocus) {
                    _MgfEntityControl.doWarning("cxy outside the spectral locus, kept as given", stateRef);
                }
                return status;
            }
            case _MgfEntity.C_SPEC:
                // Assign spectral values
                if (ac < 5) {
                    return MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
                }
                if (!_MgfTokenValidator.isFloat(av.get(1)) || !_MgfTokenValidator.isFloat(av.get(2))) {
                    return MgfError.MGF_ERROR_ARGUMENT_TYPE;
                }
                return colors
                    .getCurrentColor()!
                    .setSpectrum(
                        _MgfTokenValidator.parseFloat(av.get(1)),
                        _MgfTokenValidator.parseFloat(av.get(2)),
                        av,
                        3,
                        VSDK.EPSILON,
                    );
            case _MgfEntity.CCT:
                // Assign black body spectrum
                if (ac !== 2) {
                    return MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
                }
                if (!_MgfTokenValidator.isFloat(av.get(1))) {
                    return MgfError.MGF_ERROR_ARGUMENT_TYPE;
                }
                return colors
                    .getCurrentColor()!
                    .setBlackBodyTemperatureInKelvin(_MgfTokenValidator.parseFloat(av.get(1)));
            case _MgfEntity.C_MIX: {
                // Mix colors
                if (ac < 5 || (ac - 1) % 2 !== 0) {
                    return MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
                }
                if (!_MgfTokenValidator.isFloat(av.get(1))) {
                    return MgfError.MGF_ERROR_ARGUMENT_TYPE;
                }
                let wSum = _MgfTokenValidator.parseFloat(av.get(1));
                templateColorRef = colors.find(av.get(2));
                if (templateColorRef === null) {
                    return MgfError.MGF_ERROR_UNDEFINED_REFERENCE;
                }
                /// BORROW: result of `_MgfColorRegistry.getCurrentColor`; valid in this function
                const currentRef = colors.getCurrentColor()!;
                currentRef.assign(templateColorRef);
                for (let i = 3; i < ac; i += 2) {
                    if (!_MgfTokenValidator.isFloat(av.get(i))) {
                        return MgfError.MGF_ERROR_ARGUMENT_TYPE;
                    }
                    const w = _MgfTokenValidator.parseFloat(av.get(i));
                    /// BORROW: result of `_MgfColorRegistry.find`; valid in this function
                    const mixedColorRef = colors.find(av.get(i + 1));
                    if (mixedColorRef === null) {
                        return MgfError.MGF_ERROR_UNDEFINED_REFERENCE;
                    }
                    currentRef.mix(wSum, currentRef, w, mixedColorRef);
                    wSum += w;
                }
                if (wSum <= 0.0) {
                    return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
                }
                return MgfError.MGF_OK;
            }
            default:
                break;
        }
        return MgfError.MGF_ERROR_UNKNOWN_ENTITY;
    }

    /**
    Empty context tables
    */
    /// BORROW: `stateRef`: valid during the call
    public static initColorContextTables(stateRef: _MgfReaderState): void {
        stateRef.getColors().reset();
    }
}
