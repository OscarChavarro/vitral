package vsdk.toolkit.io.geometry;

// Java basic classes
import java.io.ByteArrayOutputStream;
import java.io.EOFException;
import java.io.File;
import java.io.IOException;
import java.io.OutputStream;
import java.util.ArrayList;

// VSDK Classes
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.environment.scene.SimpleScene;
import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.io.GzipPersistenceElement;
import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.io.geometry.vrml.PersistenceWrl;
import vsdk.toolkit.io.geometry.vrml.WrlDiagnostic;
import vsdk.toolkit.io.geometry.vrml.WrlExportConfiguration;
import vsdk.toolkit.io.geometry.gts.ReaderGts;
import vsdk.toolkit.io.geometry.gts.WriterGts;
import vsdk.toolkit.io.geometry.max3ds.Reader3ds;
import vsdk.toolkit.io.geometry.obj.ReaderObj;
import vsdk.toolkit.io.geometry.obj.WriterObj;
import vsdk.toolkit.io.geometry.ply.ReaderPly;
import vsdk.toolkit.io.geometry.vrml.WrlFileResourceProvider;
import vsdk.toolkit.io.geometry.vtk.ReaderVtk;
import vsdk.toolkit.io.geometry.vtk.WriterVtk;

public class EnvironmentPersistence extends FilePersistenceElement {

    /**
    Sends a warning to `messages`, or to the log when there is no list.
    */
    private static void reportWarning(ArrayList<String> messages, String text)
    {
        if ( messages != null ) {
            messages.add(text);
            return;
        }
        Logger.reportMessage("EnvironmentPersistence", Logger.WARNING,
            "importEnvironment", text);
    }

    /**
    @return the element of a VRML file to read: the file, or the bytes it
    inflates to when it is gzip-compressed
    @throws IOException when it cannot be read, or is compressed and
    cannot be inflated
    */
    private static PersistenceElement openWrl(String path) throws IOException
    {
        FilePersistenceElement file;
        try {
            file = new FilePersistenceElement(new File(path),
                FilePersistenceElement.Mode.READ);
        }
        catch ( IOException e ) {
            throw new IOException("VRML file \"" + path + "\" cannot be read");
        }
        if ( !GzipPersistenceElement.startsWithGzipMagic(file) ) {
            return file;
        }
        // Inflated whole before reading, so a corrupt stream is found before
        // anything is added to the scene
        GzipPersistenceElement gzip = GzipPersistenceElement.of(file);
        ByteArrayOutputStream inflated = new ByteArrayOutputStream();
        try {
            while ( true ) {
                inflated.write(gzip.readUInt8());
            }
        }
        catch ( EOFException e ) {
            // The end of the inflated bytes
        }
        String problem = gzip.getProblem();
        gzip.close();
        if ( !problem.isEmpty() ) {
            throw new IOException(path + ": " + problem);
        }
        return FilePersistenceElement.ofBytes(inflated.toByteArray());
    }

    /**
    Reads a VRML 97 file (plain or gzip-compressed), with the files and
    images it names from the local file system.
    @throws IOException when it cannot be read or has an error, with the
    first error and its line; nothing is added to the scene then
    */
    private static void importWrl(File sceneFile, SimpleScene scene,
        ArrayList<String> messages) throws IOException
    {
        String path = sceneFile.getAbsolutePath();
        PersistenceElement source = openWrl(path);
        WrlFileResourceProvider provider = new WrlFileResourceProvider();
        ArrayList<WrlDiagnostic> diagnostics = new ArrayList<WrlDiagnostic>();
        boolean read;
        try {
            read = PersistenceWrl.importEnvironment(source, path, provider,
                scene, diagnostics);
        }
        finally {
            source.close();
        }
        for ( int i = 0; i < diagnostics.size(); i++ ) {
            WrlDiagnostic diagnostic = diagnostics.get(i);
            if ( !read && diagnostic.isError() ) {
                throw new IOException(sceneFile.getName() + ": " +
                    diagnostic.toString());
            }
        }
        for ( int i = 0; i < diagnostics.size(); i++ ) {
            reportWarning(messages, sceneFile.getName() + ": " +
                diagnostics.get(i).toString());
        }
    }

    /**
    As the overload with messages, with the warnings sent to the log
    */
    public static void
    importEnvironment(File inSceneFileFd, SimpleScene inoutScene)
        throws Exception
    {
        importEnvironment(inSceneFileFd, inoutScene, null);
    }

    /**
    Adds the contents of a scene file to `inoutScene`, by its extension:
    obj, 3ds, gts, ply, ase, vtk, bin, and VRML 97 (`.wrl`, and `.wrl.gz`
    or `.wrz` compressed with gzip; a `.wrl` compressed with gzip is read
    too).
    @param messages when not null, receives the warnings of the reading,
    one per text (VRML: each with its line); when null, they go to the log
    @throws IOException when a VRML file can not be read or has an error;
    the scene is then left as it was
    */
    public static void
    importEnvironment(File inSceneFileFd, SimpleScene inoutScene,
        ArrayList<String> messages)
        throws Exception
    {
        String type = extractExtensionFromFile(inSceneFileFd).toLowerCase();

        if ( type.equals("obj") ) {
            ReaderObj.importEnvironment(inSceneFileFd, inoutScene);
        }
        else if ( type.equals("3ds") ) {
            String pathname = inSceneFileFd.getParentFile().getAbsolutePath();
            String sourcename = inSceneFileFd.getName();
            try ( FilePersistenceElement source =
                new FilePersistenceElement(inSceneFileFd) ) {
                Reader3ds.importEnvironment(source, pathname, sourcename,
                    inoutScene);
            }
        }
        else if ( type.equals("gts") ) {
            ReaderGts.importEnvironment(inSceneFileFd, inoutScene);
        }
        else if ( type.equals("ply") ) {
            ReaderPly.importEnvironment(inSceneFileFd, inoutScene);
        }
        else if ( type.equals("ase") ) {
            ReaderAse.importEnvironment(inSceneFileFd, inoutScene);
        }
        else if ( type.equals("wrl") || type.equals("wrz") ||
                  (type.equals("gz") &&
                   inSceneFileFd.getName().toLowerCase().endsWith(".wrl.gz")) ) {
            importWrl(inSceneFileFd, inoutScene, messages);
        }
        else if ( type.equals("vtk") ) {
            ReaderVtk.importEnvironment(inSceneFileFd, inoutScene);
        }
        else if ( type.equals("bin") ) {
            ReaderBinNeedForSpeed.importEnvironment(inSceneFileFd, inoutScene);
        }
        else {
            reportWarning(messages, inSceneFileFd.getName() +
                ": unsupported scene extension");
        }
    }

    public static void
    exportEnvironmentObj(OutputStream inOutputStream, SimpleScene inScene)
        throws Exception
    {
        WriterObj.exportEnvironment(inOutputStream, inScene);
    }

    public static void
    exportEnvironmentGts(OutputStream inOutputStream, SimpleScene inScene)
        throws Exception
    {
        WriterGts.exportEnvironment(inOutputStream, inScene);
    }

    /**
    The scene as VRML 97, with the default `WrlExportConfiguration`; losses
    go to the log
    */
    public static void
    exportEnvironmentWrl(OutputStream inOutputStream, SimpleScene inScene)
        throws Exception
    {
        FilePersistenceElement destination =
            new FilePersistenceElement(inOutputStream);
        ArrayList<WrlDiagnostic> diagnostics = new ArrayList<WrlDiagnostic>();
        PersistenceWrl.exportEnvironment(destination, inScene,
            new WrlExportConfiguration(), diagnostics);
        destination.flush();
        for ( int i = 0; i < diagnostics.size(); i++ ) {
            Logger.reportMessage("EnvironmentPersistence", Logger.WARNING,
                "exportEnvironmentWrl", diagnostics.get(i).toString());
        }
    }

    public static void
    exportEnvironmentVtk(OutputStream inOutputStream, SimpleScene inScene)
        throws Exception
    {
        WriterVtk.exportEnvironment(inOutputStream, inScene);
    }
}
