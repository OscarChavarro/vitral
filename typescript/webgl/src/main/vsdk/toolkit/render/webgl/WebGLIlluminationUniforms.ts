import { ColorRgb, type Light } from "@vitral/base";
import { WebGLShaderUniforms } from "./WebGLShaderUniforms.js";

/**
Port of C++'s `OpenGL4IlluminationUniforms`.

Sets the uniforms of the lights of a scene in the lit GLSL programs (the
files that include `illumination/sceneLights.glsl` and declare the
`indirectIllumination` slot), with the semantics of the CPU shaders: the
direct lights are sampled by the program, and the ambient lights are the
data of the constant ambient module (`ambientLightsEmission`), never point
lights.
*/
export class WebGLIlluminationUniforms {
    /** Size of the light arrays of `illumination/sceneLights.glsl` */
    public static readonly MAX_LIGHTS = 8;

    private constructor() {}

    /**
    Sets `numberOfLights`, `lightPositionsGlobal` and `lightColorsGlobal`
    with the first `MAX_LIGHTS` direct lights of `lights`, and
    `ambientLightsEmission` with the sum of the emissions of its ambient
    lights. PRE: `program` is the current program.
    @param lights the lights, or null for none
    @return the number of direct lights of `lights`, which may be more than
    the ones the program receives
    */
    public static setSceneLights(
        gl: WebGL2RenderingContext,
        program: WebGLProgram,
        lights: readonly (Light | null)[] | null,
    ): number {
        let directLights = 0;
        let ambientR = 0.0;
        let ambientG = 0.0;
        let ambientB = 0.0;
        for (let i = 0; lights !== null && i < lights.length; i++) {
            const light: Light | null = lights[i]!;
            if (light === null) {
                continue;
            }
            if (light.isAmbient()) {
                const emission: ColorRgb = light.getEmission();
                ambientR += emission.r();
                ambientG += emission.g();
                ambientB += emission.b();
                continue;
            }
            if (directLights < WebGLIlluminationUniforms.MAX_LIGHTS) {
                WebGLShaderUniforms.setVector3(
                    gl,
                    program,
                    "lightPositionsGlobal[" + directLights + "]",
                    light.getPosition(),
                );
                WebGLShaderUniforms.setVector3(
                    gl,
                    program,
                    "lightColorsGlobal[" + directLights + "]",
                    light.getEmission(),
                );
            }
            directLights++;
        }
        WebGLShaderUniforms.setInt(
            gl,
            program,
            "numberOfLights",
            directLights < WebGLIlluminationUniforms.MAX_LIGHTS ? directLights : WebGLIlluminationUniforms.MAX_LIGHTS,
        );
        WebGLShaderUniforms.setVector3(
            gl,
            program,
            "ambientLightsEmission",
            new ColorRgb(ambientR, ambientG, ambientB),
        );
        return directLights;
    }
}
