import { IndirectIlluminationModel } from "../../environment/material/IndirectIlluminationModel.js";
import { IndirectIlluminationModelUtil } from "../../environment/material/IndirectIlluminationModelUtil.js";
import { RendererConfiguration } from "../../environment/material/RendererConfiguration.js";
import { ConstantAmbientProvider } from "./ConstantAmbientProvider.js";
import { IndirectIlluminationComposition } from "./IndirectIlluminationComposition.js";
import { NoIndirectIlluminationProvider } from "./NoIndirectIlluminationProvider.js";

/**
Builds the providers of the indirect illumination schemes that a
`RendererConfiguration` sets, as `ShaderSelector` builds its shader.

C++'s two `select` overloads (a configuration pointer and the bits of the
schemes) are one method here, taken by the kind of its argument.
*/
export class IndirectIlluminationSelector {
    private constructor() {}

    /**
    `select(configuration)`: one provider per scheme set in
    `configurationRef`, in the order of `IndirectIlluminationModel`; a
    `NoIndirectIlluminationProvider` when no scheme is set; the constant
    ambient term when `configurationRef` is null.
    `select(models)`: the composition of the bits of `models` (see
    `IndirectIlluminationModelUtil.bit`).
    */
    /// BORROW: `configurationRef`: valid during the call
    public static select(configurationRef: RendererConfiguration | null): IndirectIlluminationComposition;
    public static select(models: number): IndirectIlluminationComposition;
    public static select(argument: RendererConfiguration | number | null): IndirectIlluminationComposition {
        if (argument === null) {
            return IndirectIlluminationSelector.select(IndirectIlluminationModelUtil.DEFAULT_MODELS);
        }
        if (argument instanceof RendererConfiguration) {
            return IndirectIlluminationSelector.select(argument.getIndirectIlluminationModels());
        }
        const models: number = argument;
        const composition: IndirectIlluminationComposition = new IndirectIlluminationComposition();
        for (let i = 0; i < IndirectIlluminationModelUtil.COUNT; i++) {
            const model: IndirectIlluminationModel = IndirectIlluminationModelUtil.fromCode(i);
            if ((models & IndirectIlluminationModelUtil.bit(model)) === 0) {
                continue;
            }
            switch (model) {
                case IndirectIlluminationModel.CONSTANT_AMBIENT:
                    composition.add(new ConstantAmbientProvider());
                    break;
            }
        }
        if (composition.size() === 0) {
            composition.add(new NoIndirectIlluminationProvider());
        }
        return composition;
    }
}
