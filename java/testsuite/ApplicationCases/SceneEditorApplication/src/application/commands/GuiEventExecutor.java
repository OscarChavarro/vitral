package application.commands;

// Java basic classes
import java.io.File;
import java.io.FileOutputStream;
import java.io.FileReader;
import java.io.IOException;
import java.util.ArrayList;

// VSDK classes
import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.environment.light.Light;
import vsdk.toolkit.gui.CommandListener;
import vsdk.toolkit.environment.geometry.surface.Md2Mesh;
import vsdk.toolkit.environment.geometry.surface.TriangleMesh;
import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.io.geometry.EnvironmentPersistence;
import vsdk.toolkit.io.geometry.Md2Persistence;
import vsdk.toolkit.io.image.RGBColorPalettePersistence;

// Application classes
import model.ApplicationModel;
import model.InteractionMode;
import model.Scene;
import model.history.SceneHistory;
import io.FileSuffixFilter;

/**
Executes the commands of the GUI of the editor (identified by the `IDC_*`
names of the I18N GUI definition) that only work over the application model:
creation of objects and lights, capture requests, interaction modes, viewport
and debugging toggles. It also offers the persistence operations whose files
are chosen by the GUI. It does not depend on any GUI or rendering technology:
each GUI technology executes here what it does not present itself (file
dialogs, windows, look and feel...), and presents the status messages
requested through its `Presenter`. The creation of geometries is delegated
to `GeometryCreationCommandsExecutor`.

What the commands change in the scene (i.e. objects and lights created,
objects imported) is recorded in the scene history of the model, so it can be
undone.
*/
public class GuiEventExecutor extends CommandListener
{
    private final ApplicationModel model;
    private final Presenter presenter;
    private final GeometryCreationCommandsExecutor geometryCreationCommands;

    /**
    @param model application model the commands work over
    @param presenter presents the status messages of the commands
    */
    public GuiEventExecutor(ApplicationModel model, Presenter presenter)
    {
        this.model = model;
        this.presenter = presenter;
        this.geometryCreationCommands =
            new GeometryCreationCommandsExecutor(model, presenter);
    }

    private Scene scene() {
        return model.getScene();
    }

    /**
    @param label identifier of the command (`IDC_*`)
    @return true if the command was executed
    */
    @Override
    public boolean executeCommand(String label)
    {
        return execute(label) == CommandResult.DONE;
    }

    /**
    @param label identifier of the command (`IDC_*`)
    @return whether the command was executed, failed, or is not one of the
    commands of this class
    */
    public CommandResult execute(String label)
    {
        SceneHistory history = model.getEditHistory().getSceneHistory();
        CommandResult result;

        history.begin();
        try {
            result = executeModelCommand(label);
        }
        finally {
            history.end(label, false);
        }
        return result;
    }

    private CommandResult executeModelCommand(String label)
    {
        Light light;
        CommandResult result;

        //- CREATE --------------------------------------------------------
        result = geometryCreationCommands.execute(label);
        if ( result != CommandResult.NOT_HANDLED ) {
            return result;
        }

        if ( label.equals("IDC_CREATE_PROJECTED_VIEWS") ) {
            model.getDrawingArea().setProjectedViewsDebugRequested(true);
        }
        else if ( label.equals("IDC_CREATE_OMNILIGHT") ) {
            light = model.addNewLight();
            if ( light == null ) {
                Logger.reportMessage(this, VSDK.WARNING, "execute", "No visible viewport where to create the light");
                return CommandResult.FAILED;
            }
        }
        //- RENDERING -----------------------------------------------------
        else if ( label.equals("IDC_RENDERING_OBTAINZBUFFERIMAGE") ) {
            presenter.showStatusMessage(model.getI18nContext().getMessage("IDM_PENDING_ZBUFFER_COLOR_IMAGE"));
            model.getDrawingArea().setColorCaptureRequested(true);
        }
        else if ( label.equals("IDC_RENDERING_OBTAINZBUFFERDEPTHMAP") ) {
            presenter.showStatusMessage(model.getI18nContext().getMessage("IDM_PENDING_ZBUFFER_DEPTH"));
            model.getDrawingArea().setDepthCaptureRequested(true);
        }
        else if ( label.equals("IDC_RENDERING_OBTAINCONTOURNS") ) {
            presenter.showStatusMessage(model.getI18nContext().getMessage("IDM_PENDING_CONTOURNS"));
            model.getDrawingArea().setDepthCaptureRequested(true);
            model.getDrawingArea().setContoursRequested(true);
        }
        //-----------------------------------------------------------------
        else if ( label.equals("IDC_OTHERS_CYCLE_BACKGROUND") ) {
            scene().rotateBackground();
        }
        else if ( label.equals("IDC_OTHERS_TOGGLE_TEST_CORRIDOR") ) {
            if ( scene().isShowCorridor() == true ) {
                scene().setShowCorridor(false);
            }
            else {
                scene().setShowCorridor(true);
            }
        }
        else if ( label.equals("IDC_OTHERS_TOGGLE_GRID") ) {
            model.getDrawingArea().toggleSelectedViewportGrid();
        }
        else if ( label.equals("IDC_OTHERS_PRINT_SCENE_ON_CONSOLE") ) {
            scene().print();
        }
        //-----------------------------------------------------------------
        else if ( label.equals("IDC_TOOLS_CAMERA") ) {
            presenter.showStatusMessage(model.getI18nContext().getMessage("IDM_CAMERA_MODE"));
            model.getDrawingArea().setInteractionMode(InteractionMode.CAMERA);
        }
        else if ( label.equals("IDC_TOOLS_SELECT") ) {
            presenter.showStatusMessage(model.getI18nContext().getMessage("IDM_SELECTION_MODE"));
            model.getDrawingArea().setInteractionMode(InteractionMode.SELECT);
        }
        else if ( label.equals("IDC_TOOLS_TRANSLATE") ) {
            presenter.showStatusMessage(model.getI18nContext().getMessage("IDM_TRANSLATION_MODE"));
            model.getDrawingArea().setInteractionMode(InteractionMode.TRANSLATE);
        }
        else if ( label.equals("IDC_TOOLS_ROTATE") ) {
            presenter.showStatusMessage(model.getI18nContext().getMessage("IDM_ROTATION_MODE"));
            model.getDrawingArea().setInteractionMode(InteractionMode.ROTATE);
        }
        else if ( label.equals("IDC_TOOLS_SCALE") ) {
            presenter.showStatusMessage(model.getI18nContext().getMessage("IDM_SCALE_MODE"));
            model.getDrawingArea().setInteractionMode(InteractionMode.SCALE);
        }
        else if ( label.equals("IDC_TOOLS_RAY") ) {
            model.setWithVisualDebugRay(
                !model.isWithVisualDebugRay());
        }
        else if ( label.equals("IDC_NEW_VIEW") ) {
            model.getDrawingArea().addViewport();
        }
        else if ( label.equals("IDC_DEL_VIEW") ) {
            model.getDrawingArea().removeLastViewport();
        }
        else {
            return CommandResult.NOT_HANDLED;
        }
        return CommandResult.DONE;
    }

    /**
    Adds the objects of a file to the scene, or replaces it with a complete
    MIT raytracing scene for `.ray` files. Of a MD2 animated model, the first
    key frame is added, as a triangle mesh. The status bar then tells how it
    went: the number of warnings and the first one, or the error. A file with
    an error leaves the scene as it was.
    @param file 3ds, vtk, gts, obj, ply, md2, VRML 97 (`.wrl`, `.wrl.gz`) or
    MIT .ray file
    @param messages when not null, receives the warnings, or the error,
    one per text (VRML: each with its line)
    @return false if the file can not be read or has an error
    @throws Exception on a failure that is not a reading error of the file
    */
    public boolean importObjects(File file, ArrayList<String> messages)
        throws Exception
    {
        if ( !file.canRead() ) {
            if ( messages != null ) {
                messages.add(file.getName() + " can not be read");
            }
            return false;
        }
        if ( "ray".equals(FileSuffixFilter.getSuffix(file.getName())) ) {
            importMitScene(file);
            return true;
        }

        SceneHistory history = model.getEditHistory().getSceneHistory();
        ArrayList<String> warnings = new ArrayList<String>();
        boolean withCamera = false;

        history.begin();
        try {
            if ( "md2".equals(FileSuffixFilter.getSuffix(file.getName())) ) {
                importMd2FirstFrame(file);
            }
            else {
                withCamera = scene().importEnvironment(file, warnings);
            }
        }
        catch ( IOException e ) {
            // The scene is as it was: nothing to record
            history.end("Import of " + file.getName(), false);
            presenter.showStatusMessage(e.getMessage());
            if ( messages != null ) {
                messages.add(e.getMessage());
            }
            return false;
        }
        catch ( Exception e ) {
            history.end("Import of " + file.getName(), false);
            throw e;
        }
        history.end("Import of " + file.getName(), false);
        if ( withCamera ) {
            model.useImportedSceneCameraInViewports();
        }
        for ( int i = 0; i < warnings.size(); i++ ) {
            Logger.reportMessage(this, VSDK.WARNING, "importObjects", warnings.get(i));
            if ( messages != null ) {
                messages.add(warnings.get(i));
            }
        }
        presenter.showStatusMessage(importSummary(file, warnings));
        return true;
    }

    /**
    As `importObjects(file, messages)`, without the messages
    */
    public boolean importObjects(File file) throws Exception
    {
        return importObjects(file, null);
    }

    /**
    @return the status bar text after reading a file: that it was read, or
    how many warnings it gave and the first one
    */
    public static String importSummary(File file, ArrayList<String> warnings)
    {
        if ( warnings.isEmpty() ) {
            return file.getName() + " imported";
        }
        // The warnings start with the name of the file
        return "Imported with " + warnings.size() +
            (warnings.size() == 1 ? " warning: " : " warnings, the first: ") +
            warnings.get(0);
    }

    private void importMd2FirstFrame(File file) throws Exception
    {
        Md2Mesh model = new Md2Mesh();
        if ( !new Md2Persistence().read(file.getAbsolutePath(), null, model) ) {
            throw new Exception("Not a MD2 version 8 file: " + file.getName());
        }
        TriangleMesh mesh = model.exportToTriangleMesh(0);
        if ( mesh == null ) {
            throw new Exception("MD2 file without frames: " + file.getName());
        }
        SimpleBody body = new SimpleBody();
        body.setName(file.getName());
        body.setGeometry(mesh);
        scene().getScene().getSimpleBodies().add(body);
    }

    private void importMitScene(File file) throws Exception
    {
        scene().importMitScene(file);
        // A complete scene replaces cameras, backgrounds and every scene
        // element, which are not all representable by the incremental undo
        // records used for ordinary mesh imports.
        model.getEditHistory().getSceneHistory().clear();
        model.useImportedSceneCameraInViewports();
        model.setWithVisualDebugRay(false);
    }

    /**
    Writes the objects of the scene to a file.
    @param file destination file
    @param format format of the file
    @throws Exception if the file can not be written
    */
    public void exportObjects(File file, ExportFormat format) throws Exception
    {
        FileOutputStream fos;
        fos = new FileOutputStream(file);

        switch ( format ) {
          case OBJ:
            EnvironmentPersistence.exportEnvironmentObj(fos, scene().getScene());
            break;
          case GTS:
            EnvironmentPersistence.exportEnvironmentGts(fos, scene().getScene());
            break;
          default:
            EnvironmentPersistence.exportEnvironmentVtk(fos, scene().getScene());
            break;
        }

        fos.close();
    }

    /**
    Replaces the palette used to present depth maps.
    @param file Gimp palette (gpl) file
    @throws Exception if the file can not be read
    */
    public void loadPalette(File file) throws Exception
    {
        model.setPalette(
            RGBColorPalettePersistence.importGimpPalette(
                new FileReader(file.getAbsolutePath())));
    }
}
