package vsdk.toolkit.render.jogl;

import java.util.List;

import com.jogamp.opengl.GL4;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.environment.light.Light;

/**
Sets the uniforms of the lights of a scene in the lit GLSL programs (the
files that include `illumination/sceneLights.glsl` and declare the
`indirectIllumination` slot), with the semantics of the CPU shaders: the
direct lights are sampled by the program, and the ambient lights are the
data of the constant ambient module (`ambientLightsEmission`), never point
lights.
*/
public final class Jogl4IlluminationUniforms {
    /** Size of the light arrays of `illumination/sceneLights.glsl` */
    public static final int MAX_LIGHTS = 8;

    private Jogl4IlluminationUniforms()
    {
    }

    /**
    Sets `numberOfLights`, `lightPositionsGlobal` and `lightColorsGlobal`
    with the first `MAX_LIGHTS` direct lights of `lights`, and
    `ambientLightsEmission` with the sum of the emissions of its ambient
    lights. PRE: `programId` is the current program.
    @param gl the OpenGL 4 context
    @param programId the program
    @param lights the lights, or null for none
    @return the number of direct lights of `lights`, which may be more than
    the ones the program receives
    */
    public static int setSceneLights(GL4 gl, int programId, List<Light> lights)
    {
        int directLights = 0;
        double ambientR = 0.0;
        double ambientG = 0.0;
        double ambientB = 0.0;
        for ( int i = 0; lights != null && i < lights.size(); i++ ) {
            Light light = lights.get(i);
            if ( light == null ) {
                continue;
            }
            if ( light.isAmbient() ) {
                ColorRgb emission = light.getEmission();
                ambientR += emission.r();
                ambientG += emission.g();
                ambientB += emission.b();
                continue;
            }
            if ( directLights < MAX_LIGHTS ) {
                Jogl4ShaderUniforms.setVector3(gl, programId,
                    "lightPositionsGlobal[" + directLights + "]", light.getPosition());
                Jogl4ShaderUniforms.setVector3(gl, programId,
                    "lightColorsGlobal[" + directLights + "]", light.getEmission());
            }
            directLights++;
        }
        Jogl4ShaderUniforms.setInt(gl, programId, "numberOfLights",
            directLights < MAX_LIGHTS ? directLights : MAX_LIGHTS);
        Jogl4ShaderUniforms.setVector3(gl, programId, "ambientLightsEmission",
            new ColorRgb(ambientR, ambientG, ambientB));
        return directLights;
    }
}
