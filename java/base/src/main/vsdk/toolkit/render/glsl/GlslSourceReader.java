package vsdk.toolkit.render.glsl;

/**
Gives the text of the GLSL files that `GlslSourcePreprocessor` composes,
named by their path under the shader root (i.e. `etc/glslShaders`), such as
"illumination/sceneLights.glsl".
*/
public interface GlslSourceReader {
    /**
    @param name path of the file under the shader root
    @param outSource C++ pointer output parameter: `outSource[0]` receives
    the text of the file
    @return false when the file does not exist or cannot be read
    */
    boolean read(String name, String[] outSource);
}
