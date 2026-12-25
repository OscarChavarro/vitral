package vsdk.toolkit.render.glsl;

import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.util.ArrayList;

/**
Reads the GLSL files from the first of its folders that has them.
*/
public class GlslFolderSourceReader implements GlslSourceReader {
    private final ArrayList<String> folders;

    /**
    A reader of `etc/glslShaders`, looked for from the usual working
    directories of the examples and applications (the folder itself, its
    parent and up to four levels above)
    */
    public GlslFolderSourceReader()
    {
        folders = new ArrayList<>();
        folders.add("../../../../etc/glslShaders/");
        folders.add("../../../etc/glslShaders/");
        folders.add("../../etc/glslShaders/");
        folders.add("../etc/glslShaders/");
        folders.add("etc/glslShaders/");
    }

    /**
    A reader of `folder` alone
    @param folder the shader root
    */
    public GlslFolderSourceReader(String folder)
    {
        folders = new ArrayList<>();
        if ( folder.endsWith("/") ) {
            folders.add(folder);
        }
        else {
            folders.add(folder + "/");
        }
    }

    /// BORROW: `outSourceRef`: valid during the call.
    @Override
    public boolean read(String name, String[] outSourceRef)
    {
        for ( int i = 0; i < folders.size(); i++ ) {
            Path path = Paths.get(folders.get(i) + name);
            if ( !Files.isRegularFile(path) ) {
                continue;
            }
            try {
                outSourceRef[0] = new String(Files.readAllBytes(path), StandardCharsets.UTF_8);
                return true;
            }
            catch ( IOException e ) {
                continue;
            }
        }
        return false;
    }
}
