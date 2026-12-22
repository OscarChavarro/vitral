package vsdk.toolkit.render.jogl;

import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.util.ArrayList;
import java.util.List;

import vsdk.toolkit.render.glsl.GlslFolderSourceReader;
import vsdk.toolkit.render.glsl.GlslSourceReader;

/**
Finds the shader root `etc/glslShaders` from the working directory of the
examples and applications.
*/
final class Jogl4ShaderLoader {
    private Jogl4ShaderLoader() {
    }

    /**
    @return a reader of the first `etc/glslShaders` folder found from the
    working directory (relative to it, then above it), or the reader of the
    usual working directories (`GlslFolderSourceReader()`) when there is none
    */
    static GlslSourceReader createSourceReader()
    {
        List<Path> candidates = new ArrayList<>();
        Path cwd = Paths.get(System.getProperty("user.dir")).toAbsolutePath().normalize();

        candidates.add(Paths.get("../../../../etc/glslShaders"));
        candidates.add(Paths.get("../../etc/glslShaders"));

        Path cursor = cwd;
        for ( int i = 0; i < 6; i++ ) {
            if ( cursor.getParent() != null ) {
                candidates.add(cursor.getParent().resolve("etc").resolve("glslShaders"));
            }
            if ( cursor.getParent() == null ) {
                break;
            }
            cursor = cursor.getParent();
        }

        for ( Path path : candidates ) {
            if ( Files.isDirectory(path) ) {
                return new GlslFolderSourceReader(path.toString());
            }
        }
        return new GlslFolderSourceReader();
    }
}
