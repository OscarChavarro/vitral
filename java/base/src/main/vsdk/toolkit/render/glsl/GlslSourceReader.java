package vsdk.toolkit.render.glsl;

/**
Gives the text of the GLSL files that `GlslSourcePreprocessor` composes,
named by their path under the shader root (i.e. `etc/glslShaders`), such as
"illumination/sceneLights.glsl".
*/
public interface GlslSourceReader {
    /**
    @param name path of the file under the shader root
    @param outSourceRef C++ pointer output parameter: `outSourceRef[0]` receives
    the text of the file
    @return false when the file does not exist or cannot be read
    */
    /// BORROW: `outSourceRef`: valid during the call.
    boolean read(String name, String[] outSourceRef);
}
