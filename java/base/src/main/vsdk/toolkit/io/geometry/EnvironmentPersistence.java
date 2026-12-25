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
    Sends a warning to `messagesRef`, or to the log when there is no list.
    */
    /// BORROW: `messagesRef`: valid during the call.
    private static void reportWarning(ArrayList<String> messagesRef, String text)
    {
        if ( messagesRef != null ) {
            messagesRef.add(text);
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
    /// OWN (return): new element; the caller holds it.
    private static PersistenceElement openWrl(String path) throws IOException
    {
        /// OWN: used only in this method, handed to `compressed`, returned to the caller.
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
        /// OWN: used only in this method; released at its end.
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
    /// BORROW: `sceneRef`: scene of the caller, which receives the imported elements; valid during
    /// the import.
    /// BORROW: `messagesRef`: valid during the call.
    private static void importWrl(File sceneFile, SimpleScene sceneRef,
        ArrayList<String> messagesRef) throws IOException
    {
        String path = sceneFile.getAbsolutePath();
        /// OWN: used only in this method after the import.
        PersistenceElement source = openWrl(path);
        WrlFileResourceProvider provider = new WrlFileResourceProvider();
        ArrayList<WrlDiagnostic> diagnostics = new ArrayList<WrlDiagnostic>();
        boolean read;
        try {
            read = PersistenceWrl.importEnvironment(source, path, provider,
                sceneRef, diagnostics);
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
            reportWarning(messagesRef, sceneFile.getName() + ": " +
                diagnostics.get(i).toString());
        }
    }

    /**
    As the overload with messages, with the warnings sent to the log
    */
    /// BORROW: `inoutSceneRef`: scene of the caller, which receives the imported elements; valid
    /// during the import.
    public static void
    importEnvironment(File inSceneFileFd, SimpleScene inoutSceneRef)
        throws Exception
    {
        importEnvironment(inSceneFileFd, inoutSceneRef, null);
    }

    /**
    Adds the contents of a scene file to `inoutSceneRef`, by its extension:
    obj, 3ds, gts, ply, ase, vtk, bin, and VRML 97 (`.wrl`, and `.wrl.gz`
    or `.wrz` compressed with gzip; a `.wrl` compressed with gzip is read
    too).
    @param messagesRef when not null, receives the warnings of the reading,
    one per text (VRML: each with its line); when null, they go to the log
    @throws IOException when a VRML file can not be read or has an error;
    the scene is then left as it was
    */
    /// BORROW: `inoutSceneRef`: scene of the caller, which receives the imported elements; valid
    /// during the import.
    /// BORROW: `messagesRef`: valid during the call.
    public static void
    importEnvironment(File inSceneFileFd, SimpleScene inoutSceneRef,
        ArrayList<String> messagesRef)
        throws Exception
    {
        String type = extractExtensionFromFile(inSceneFileFd).toLowerCase();

        if ( type.equals("obj") ) {
            ReaderObj.importEnvironment(inSceneFileFd, inoutSceneRef);
        }
        else if ( type.equals("3ds") ) {
            String pathname = inSceneFileFd.getParentFile().getAbsolutePath();
            String sourcename = inSceneFileFd.getName();
            /// OWN: `source`: used only in this method; released at its end.
            try ( FilePersistenceElement source =
                new FilePersistenceElement(inSceneFileFd) ) {
                Reader3ds.importEnvironment(source, pathname, sourcename,
                    inoutSceneRef);
            }
        }
        else if ( type.equals("gts") ) {
            ReaderGts.importEnvironment(inSceneFileFd, inoutSceneRef);
        }
        else if ( type.equals("ply") ) {
            ReaderPly.importEnvironment(inSceneFileFd, inoutSceneRef);
        }
        else if ( type.equals("ase") ) {
            ReaderAse.importEnvironment(inSceneFileFd, inoutSceneRef);
        }
        else if ( type.equals("wrl") || type.equals("wrz") ||
                  (type.equals("gz") &&
                   inSceneFileFd.getName().toLowerCase().endsWith(".wrl.gz")) ) {
            importWrl(inSceneFileFd, inoutSceneRef, messagesRef);
        }
        else if ( type.equals("vtk") ) {
            ReaderVtk.importEnvironment(inSceneFileFd, inoutSceneRef);
        }
        else if ( type.equals("bin") ) {
            ReaderBinNeedForSpeed.importEnvironment(inSceneFileFd, inoutSceneRef);
        }
        else {
            reportWarning(messagesRef, inSceneFileFd.getName() +
                ": unsupported scene extension");
        }
    }

    /// BORROW: `inSceneRef`: valid during the call.
    public static void
    exportEnvironmentObj(OutputStream inOutputStream, SimpleScene inSceneRef)
        throws Exception
    {
        WriterObj.exportEnvironment(inOutputStream, inSceneRef);
    }

    /// BORROW: `inSceneRef`: valid during the call.
    public static void
    exportEnvironmentGts(OutputStream inOutputStream, SimpleScene inSceneRef)
        throws Exception
    {
        WriterGts.exportEnvironment(inOutputStream, inSceneRef);
    }

    /**
    The scene as VRML 97, with the default `WrlExportConfiguration`; losses
    go to the log
    */
    /// BORROW: `inSceneRef`: valid during the call.
    public static void
    exportEnvironmentWrl(OutputStream inOutputStream, SimpleScene inSceneRef)
        throws Exception
    {
        FilePersistenceElement destination =
            new FilePersistenceElement(inOutputStream);
        ArrayList<WrlDiagnostic> diagnostics = new ArrayList<WrlDiagnostic>();
        PersistenceWrl.exportEnvironment(destination, inSceneRef,
            new WrlExportConfiguration(), diagnostics);
        destination.flush();
        for ( int i = 0; i < diagnostics.size(); i++ ) {
            Logger.reportMessage("EnvironmentPersistence", Logger.WARNING,
                "exportEnvironmentWrl", diagnostics.get(i).toString());
        }
    }

    /// BORROW: `inSceneRef`: valid during the call.
    public static void
    exportEnvironmentVtk(OutputStream inOutputStream, SimpleScene inSceneRef)
        throws Exception
    {
        WriterVtk.exportEnvironment(inOutputStream, inSceneRef);
    }
}
