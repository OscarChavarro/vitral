package application.mcp;

import java.io.File;
import java.awt.Component;
import java.awt.Container;
import java.awt.Window;
import javax.swing.JButton;
import javax.swing.JFileChooser;
import javax.swing.JTextField;
import javax.swing.SwingUtilities;

import javax.swing.Timer;

import gui.awt.AwtCommandExecutor;
import gui.awt.AwtSelectorDialog;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.gui.viewport.Viewport;
import vsdk.toolkit.gui.viewport.ViewportSet;
import vsdk.toolkit.io.image.ImagePersistence;

import model.RenderTechnology;
import model.Scene;

import application.AwtJogl4ApplicationController;
import application.AwtJogl4SceneEditorApplication;

/**
Tools of the automation service of the editor that need the running Swing/GL4
application: input events injected into the drawing area, projection of
points to its pixels, images exported from it or raytraced, the GUI language
and the end of the application.
*/
class AwtJogl4MCPApplicationTools
{
    private final AwtJogl4SceneEditorApplication parent;

    /**
    @param parent application the tools work over
    */
    AwtJogl4MCPApplicationTools(AwtJogl4SceneEditorApplication parent)
    {
        this.parent = parent;
    }

    /**
    Repaints the drawing area, i.e. after a change of the model.
    */
    /**
    The scene may have changed (see `DrawingArea.markContentChanged`).
    */
    void markContentChanged()
    {
        parent.getApplicationModel().getDrawingArea().markContentChanged();
    }

    void repaint()
    {
        parent.getJogl4Controller().repaint();
    }

    /**
    Opens the same native Swing file chooser as File > Import.  This is kept
    in the application tools because it needs the editor JFrame as its owner,
    unlike model-only GUI commands.
    @return whether the command was recognized
    */
    String showImportDialog()
    {
        AwtCommandExecutor executor = parent.getAwtModel().getExecutor();

        if ( executor == null || parent.getAwtModel().getMainWindowWidget() == null ) {
            throw new IllegalStateException("The windowed editor GUI has not been created");
        }
        boolean handled = executor.executeCommand("IDC_IMPORT_OBJECTS_FROM_FILE",
            parent.getAwtModel().getMainWindowWidget());
        return "{\"ok\":" + handled + "}";
    }

    void openSelector() {
        var awt = parent.getAwtModel();
        if (awt.getSelectorDialog() == null) awt.setSelectorDialog(new AwtSelectorDialog(
            awt.getMainWindowWidget(), parent.getApplicationModel(),
            parent.getApplicationModel().getI18nContext(), this::repaint));
        awt.getSelectorDialog().rebuild();
        awt.getSelectorDialog().setVisible(true);
    }

    String selectBodyInDialog(String request) {
        AwtSelectorDialog selector = parent.getAwtModel().getSelectorDialog();
        if (selector == null || !selector.isVisible()) throw new IllegalStateException("Selector is not open");
        selector.selectBody((int)MCPJson.numberProperty(request, "index", -1));
        return "{\"ok\":true,\"selectedBody\":" +
            parent.getApplicationModel().getScene().getSelectedThings().firstSelected() + "}";
    }

    String selectorAction(String request) {
        AwtSelectorDialog selector = parent.getAwtModel().getSelectorDialog();
        if (selector == null || !selector.isVisible()) throw new IllegalStateException("Selector is not open");
        selector.performAction(MCPJson.stringProperty(request, "action", ""));
        return "{\"ok\":true}";
    }

    void openTangibleDialog() {
        SwingUtilities.invokeLater(() -> parent.getAwtModel().getExecutor().executeCommand(
            "IDC_TOOLS_TANGIBLE_INTERFACE_CLIENT", parent.getAwtModel().getMainWindowWidget()));
    }

    String dialogState() {
        StringBuilder out = new StringBuilder("{\"dialogs\":[");
        boolean first = true;
        for (Window window : Window.getWindows()) {
            if (!window.isVisible() || window.getName() == null) continue;
            if (!window.getName().equals("scene.selector") && !window.getName().equals("tangible.connect")) continue;
            if (!first) out.append(','); first = false;
            out.append("{\"id\":\"").append(window.getName()).append("\"");
            JTextField field = find(window, "serviceUrl", JTextField.class);
            if (field != null) out.append(",\"serviceUrl\":\"").append(MCPJson.escape(field.getText())).append('"');
            JButton connect = find(window, "connect", JButton.class);
            if (connect != null) out.append(",\"connectLabel\":\"").append(MCPJson.escape(connect.getText())).append('"');
            out.append('}');
        }
        out.append("]}");
        return out.toString();
    }

    String chooseImportFile(String request) {
        JFileChooser chooser = null;
        for (Window window : Window.getWindows()) if (window.isVisible()) {
            chooser = find(window, "scene.import", JFileChooser.class);
            if (chooser != null) break;
        }
        if (chooser == null) throw new IllegalStateException("Import chooser is not open");
        String path = MCPJson.stringProperty(request, "path", "");
        if (path.isBlank()) chooser.cancelSelection();
        else { chooser.setSelectedFile(new File(path)); chooser.approveSelection(); }
        return "{\"ok\":true}";
    }

    String tangibleAction(String request) {
        Window dialog = null;
        for (Window window : Window.getWindows())
            if (window.isVisible() && "tangible.connect".equals(window.getName())) { dialog = window; break; }
        if (dialog == null) throw new IllegalStateException("Tangible dialog is not open");
        String action = MCPJson.stringProperty(request, "action", "cancel");
        JTextField field = find(dialog, "serviceUrl", JTextField.class);
        JButton button = find(dialog, action, JButton.class);
        if (button == null) throw new IllegalArgumentException("Unknown dialog action: " + action);
        if ("connect".equals(action) && MCPJson.hasProperty(request, "serviceUrl"))
            field.setText(MCPJson.stringProperty(request, "serviceUrl", ""));
        button.doClick();
        return dialogState();
    }

    private static <T extends Component> T find(Component component, String name, Class<T> type) {
        if (type.isInstance(component) && name.equals(component.getName())) return type.cast(component);
        if (component instanceof Container container) for (Component child : container.getComponents()) {
            T result = find(child, name, type);
            if (result != null) return result;
        }
        return null;
    }

    private AwtJogl4ApplicationController getDrawingAreaController()
    {
        AwtJogl4ApplicationController controller = parent.getJogl4Controller();

        if ( !controller.isDrawingAreaCreated() ) {
            throw new IllegalStateException("The drawing area has not been created");
        }
        return controller;
    }

    //= Drawing area ======================================================

    /**
    Sends a mouse event to the drawing area (tool `gui.mouse`).
    @param request request with the arguments type,x,y,button
    */
    void injectMouse(String request)
    {
        AwtJogl4ApplicationController drawingArea = getDrawingAreaController();
        String type = MCPJson.stringProperty(request, "type", "move");
        int x = (int)Math.round(MCPJson.numberProperty(request, "x", 0));
        int y = (int)Math.round(MCPJson.numberProperty(request, "y", 0));
        int button = (int)MCPJson.numberProperty(request, "button", 1);

        drawingArea.injectMouseEvent(type, x, y, button);
    }

    /**
    Sends a key press to the drawing area (tool `gui.key`).
    @param request request with the arguments key,shift,ctrl
    */
    void injectKey(String request)
    {
        AwtJogl4ApplicationController drawingArea = getDrawingAreaController();
        String key = MCPJson.stringProperty(request, "key", "");
        boolean shift = Boolean.TRUE.equals(MCPJson.booleanProperty(request, "shift"));
        boolean ctrl = Boolean.TRUE.equals(MCPJson.booleanProperty(request, "ctrl"));

        drawingArea.injectKeyEvent(key, shift, ctrl);
    }

    /**
    @param request request with the argument viewport (index, default 0)
    @return the drawing area pixels of the origin of the first selected body
    and of its unit axis tips, as JSON (tool `viewport.project`)
    */
    String projectSelectedBody(String request)
    {
        AwtJogl4ApplicationController drawingArea = getDrawingAreaController();
        Scene scene = parent.getApplicationModel().getScene();
        ViewportSet set = parent.getApplicationModel().getActiveViewportSet();
        int viewportIndex = (int)MCPJson.numberProperty(request, "viewport", 0);
        int selected = scene.getSelectedThings().firstSelected();

        if ( selected < 0 ) {
            throw new IllegalStateException("No body is selected");
        }
        Viewport viewport = set.getViewport(viewportIndex);
        Vector3Dd p = scene.getScene().getSimpleBodies().get(selected).getPosition();
        String[] names = {"origin", "x", "y", "z"};
        Vector3Dd[] points = {
            p,
            p.add(new Vector3Dd(1, 0, 0)),
            p.add(new Vector3Dd(0, 1, 0)),
            p.add(new Vector3Dd(0, 0, 1))
        };
        StringBuilder sb = new StringBuilder("{\"viewport\":\"" +
            MCPJson.escape(viewport.getTitle()) + "\"");

        for ( int i = 0; i < names.length; i++ ) {
            double[] pixel = drawingArea.projectToCanvas(viewport, points[i]);

            sb.append(",\"").append(names[i]).append("\":");
            sb.append(pixel == null ? "null" : "[" + pixel[0] + "," + pixel[1] + "]");
        }
        sb.append('}');
        return sb.toString();
    }

    //= Images ============================================================

    /**
    Raytraces the scene and exports it to a PNG (tool `render.raytrace_png`).
    @param request request with the arguments path,width,height
    @return the path of the written file as JSON
    */
    String raytracePng(String request)
    {
        String path = MCPJson.stringProperty(request, "path", "./mcp-raytrace.png");
        int width = (int)MCPJson.numberProperty(request, "width", 640);
        int height = (int)MCPJson.numberProperty(request, "height", 480);
        parent.getApplicationModel().setRaytracedImageWidth(width);
        parent.getApplicationModel().setRaytracedImageHeight(height);
        parent.doRaytracingImage();
        File out = new File(path);
        ImagePersistence.exportPNG(out, parent.getApplicationModel().getRaytracedImage());
        return MCPJson.writtenFile(out.getAbsolutePath());
    }

    /**
    Exports the selected viewport, as drawn, to a JPG (tool
    `viewport.export_jpg`).
    @param request request with the argument path
    @return the path of the written file as JSON
    */
    String exportViewportJpg(String request)
    {
        String path = MCPJson.stringProperty(request, "path", "./outputSelectedViewport.jpg");
        AwtJogl4ApplicationController drawingArea = getDrawingAreaController();
        File out = new File(path);
        drawingArea.exportViewportJpg(out);
        return MCPJson.writtenFile(out.getAbsolutePath());
    }

    /**
    Exports the whole drawing area to a JPG (tool `workspace.export_jpg`).
    @param request request with the argument path
    @return the path of the written file as JSON
    */
    String exportWorkspaceJpg(String request)
    {
        String path = MCPJson.stringProperty(request, "path", "./outputViewport.jpg");
        AwtJogl4ApplicationController drawingArea = getDrawingAreaController();
        File out = new File(path);
        drawingArea.exportWorkspaceJpg(out);
        return MCPJson.writtenFile(out.getAbsolutePath());
    }

    //= Application =======================================================

    /**
    @return the languages of the GUI, marking the current one, as JSON (tool
    `gui.list_languages`)
    */
    String listLanguages()
    {
        StringBuilder sb = new StringBuilder();
        String current = parent.getCurrentGuiLanguage();
        boolean first = true;

        sb.append("{\"current\":\"").append(MCPJson.escape(current)).append("\",\"languages\":[");
        for ( String language : parent.getGuiLanguages() ) {
            if ( !first ) {
                sb.append(',');
            }
            first = false;
            sb.append("{\"id\":\"").append(MCPJson.escape(language)).append('"')
                .append(",\"current\":").append(language.equals(current)).append('}');
        }
        sb.append("]}");
        return sb.toString();
    }

    /**
    Changes the GUI language, rebuilding the GUI (tool `gui.set_language`).
    @param request request with the argument language
    @return the language set as JSON
    */
    String setLanguage(String request)
    {
        String language = MCPJson.stringProperty(request, "language", "");

        if ( !parent.setGuiLanguageById(language) ) {
            throw new IllegalArgumentException("Unknown language \"" + language +
                "\". Available languages: " + parent.getGuiLanguages());
        }
        return "{\"ok\":true,\"language\":\"" + MCPJson.escape(language) + "\"}";
    }

    /**
    Changes the technology presenting the viewport set, rebuilding the GUI
    (tool `render.set_technology`).
    @param request request with the argument technology (opengl4 or awt)
    @return the answer of the tool as JSON
    */
    String setRenderTechnology(String request)
    {
        String name = MCPJson.stringProperty(request, "technology", "");
        RenderTechnology technology;

        try {
            technology = RenderTechnology.valueOf(name.toUpperCase());
        }
        catch ( IllegalArgumentException e ) {
            throw new IllegalArgumentException("Unknown technology \"" + name +
                "\". Use opengl4 or awt");
        }
        parent.setRenderTechnology(technology);
        return "{\"ok\":true,\"technology\":\"" + technology.name().toLowerCase() + "\"}";
    }

    /**
    Closes the application shortly, so the answer of this tool can be sent
    before (tool `app.exit`).
    @return the answer of the tool as JSON
    */
    String exitApplication()
    {
        Timer timer = new Timer(300, e -> parent.closeApplication());

        timer.setRepeats(false);
        timer.start();
        return "{\"ok\":true,\"message\":\"The application is closing\"}";
    }
}
