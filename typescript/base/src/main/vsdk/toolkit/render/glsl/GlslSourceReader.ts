/**
Gives the text of the GLSL files that `GlslSourcePreprocessor` composes,
named by their path under the shader root (i.e. `etc/glslShaders`), such as
"illumination/sceneLights.glsl".

TypeScript port note: `read` is asynchronous, since the browser reaches the
shader root over `fetch` (`WebGlslSourceReader` of `@vitral/webgl`); the
file system reader of Node (`GlslFolderSourceReader` of `@vitral/fs`)
answers at once.
*/
export abstract class GlslSourceReader {
    /**
    @param name path of the file under the shader root
    @param outSourceRef C++ output parameter: `outSource[0]` receives the text
    of the file
    @return false when the file does not exist or cannot be read
    */
    /// BORROW: `outSourceRef`: valid during the call
    public abstract read(name: string, outSourceRef: string[]): Promise<boolean>;
}
