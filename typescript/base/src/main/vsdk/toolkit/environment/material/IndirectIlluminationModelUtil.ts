import { IndirectIlluminationModel } from "./IndirectIlluminationModel.js";

/**
C++ declares it in `IndirectIlluminationModel.h`. It is a namespace and not
a class because a static `name` member of a class would clash with
`Function.name` (as `TriangleMeshAccelerationMethodUtil`).
*/
export namespace IndirectIlluminationModelUtil {
    export const COUNT = 1;
    /** The bits of no scheme */
    export const NONE = 0;
    /** The bits of the default configuration: the constant ambient term */
    export const DEFAULT_MODELS = 1;

    export function fromCode(code: number): IndirectIlluminationModel {
        switch (code) {
            case 0:
                return IndirectIlluminationModel.CONSTANT_AMBIENT;
            default:
                return IndirectIlluminationModel.CONSTANT_AMBIENT;
        }
    }

    /** @return the bit of `value` in a set of schemes */
    export function bit(value: IndirectIlluminationModel): number {
        return 1 << value;
    }

    /** Short name used by command lines and GLSL modules: "constantAmbient" */
    export function name(value: IndirectIlluminationModel): string {
        switch (value) {
            case IndirectIlluminationModel.CONSTANT_AMBIENT:
                return "constantAmbient";
            default:
                return "constantAmbient";
        }
    }

    /**
    Inverse of `name`; false when the name is unknown.
    @param text name to parse
    @param outValue C++ reference output parameter: `outValue[0]` receives
    the scheme
    @return true when the name is known
    */
    export function fromName(text: string | null, outValue: IndirectIlluminationModel[]): boolean {
        if (text === null) {
            return false;
        }
        for (let i = 0; i < COUNT; i++) {
            const candidate: IndirectIlluminationModel = fromCode(i);
            if (text === name(candidate)) {
                outValue[0] = candidate;
                return true;
            }
        }
        return false;
    }
}
