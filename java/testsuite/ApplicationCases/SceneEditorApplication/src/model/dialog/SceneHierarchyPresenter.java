package model.dialog;

import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Map;
import model.ApplicationModel;
import model.Scene;
import model.history.SceneSelectionOperation;
import model.selection.SceneSelectionEditor;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.light.Light;
import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.environment.scene.SimpleBodyGroup;
import vsdk.toolkit.gui.dialog.components.DialogTreeNode;
import vsdk.toolkit.gui.widget.Widget;

/** Editor-specific hierarchy, selection and history behavior; no Swing types. */
public final class SceneHierarchyPresenter {
    private enum Kind { BODY, LIGHT, CAMERA, GIZMO }
    private record Entry(Kind kind, Object element) { }
    private final ApplicationModel model;
    private final Widget messages;
    private final Runnable repaint;

    public SceneHierarchyPresenter(ApplicationModel model, Widget messages, Runnable repaint) {
        this.model = model; this.messages = messages; this.repaint = repaint;
    }
    public String text(String key, String fallback) {
        String value = messages == null ? null : messages.getMessage(key);
        return value == null || value.isBlank() ? fallback : value;
    }
    public DialogTreeNode hierarchy() {
        Scene scene = model.getScene();
        DialogTreeNode root = new DialogTreeNode("Scene", null);
        DialogTreeNode lights = new DialogTreeNode(text("IDM_SELECTOR_LIGHTS", "Lights"), null);
        DialogTreeNode cameras = new DialogTreeNode(text("IDM_SELECTOR_CAMERAS", "Cameras"), null);
        DialogTreeNode bodies = new DialogTreeNode(text("IDM_SELECTOR_OBJECTS", "Geometry objects"), null);
        root.add(lights); root.add(cameras); root.add(bodies);
        addEntries(lights, Kind.LIGHT, scene.getScene().getLights(), scene);
        addEntries(cameras, Kind.CAMERA, scene.getScene().getCameras(), scene);
        addEntries(bodies, Kind.BODY, scene.getScene().getSimpleBodies(), scene);
        return root;
    }
    private void addEntries(DialogTreeNode parent, Kind kind, ArrayList<?> elements, Scene scene) {
        Map<String, Integer> unnamed = new HashMap<String, Integer>();
        for (Object element : elements) {
            String label = labelFor(kind, element, unnamed);
            if (kind == Kind.BODY && scene.isHidden((SimpleBody)element))
                label += " (" + text("IDM_SELECTOR_HIDDEN", "hidden") + ")";
            parent.add(new DialogTreeNode(label, new Entry(kind, element)));
        }
    }
    private String labelFor(Kind kind, Object element, Map<String, Integer> unnamed) {
        String name = switch (kind) {
            case BODY -> ((SimpleBody)element).getName();
            case LIGHT -> ((Light)element).getName();
            case CAMERA -> ((Camera)element).getName();
            case GIZMO -> ((SimpleBodyGroup)element).getName();
        };
        if (name != null && !name.isBlank()) return name;
        // A CSG body (of an imported .ray scene) has no geometry: its own class names it
        Object typed = kind == Kind.BODY && ((SimpleBody)element).getGeometry() != null ?
            ((SimpleBody)element).getGeometry() : element;
        String type = typed.getClass().getSimpleName();
        return type + " " + unnamed.merge(type, 1, Integer::sum);
    }
    public boolean isSelected(DialogTreeNode node) {
        if (!(node.getIdentity() instanceof Entry entry)) return false;
        Scene scene = model.getScene();
        return switch (entry.kind) {
            case BODY -> selected(scene.getScene().getSimpleBodies(), entry.element, scene.getSelectedThings());
            case LIGHT -> selected(scene.getScene().getLights(), entry.element, scene.getSelectedLights());
            case GIZMO -> selected(scene.getDebugThingGroups(), entry.element, scene.getSelectedDebugThingGroups());
            default -> false;
        };
    }
    private boolean selected(ArrayList<?> list, Object element, model.selection.SelectionSet selection) {
        selection.sync(); return selection.isSelected(list.indexOf(element));
    }
    public void select(List<DialogTreeNode> nodes) {
        Scene scene = model.getScene();
        boolean[] beforeB = SceneSelectionOperation.capture(scene.getSelectedThings());
        boolean[] beforeL = SceneSelectionOperation.capture(scene.getSelectedLights());
        boolean[] beforeG = SceneSelectionOperation.capture(scene.getSelectedDebugThingGroups());
        scene.getSelectedThings().unselectAll(); scene.getSelectedLights().unselectAll(); scene.getSelectedDebugThingGroups().unselectAll();
        for (DialogTreeNode node : nodes) selectEntry(node, scene);
        boolean[] afterB = SceneSelectionOperation.capture(scene.getSelectedThings());
        boolean[] afterL = SceneSelectionOperation.capture(scene.getSelectedLights());
        boolean[] afterG = SceneSelectionOperation.capture(scene.getSelectedDebugThingGroups());
        if (!SceneSelectionOperation.isSame(beforeB, afterB) || !SceneSelectionOperation.isSame(beforeL, afterL)
            || !SceneSelectionOperation.isSame(beforeG, afterG))
            model.getEditHistory().getSceneHistory().getQueue().record(new SceneSelectionOperation(
                text("IDM_SELECTOR_SELECTION", "Select scene elements"), scene,
                beforeB, beforeL, beforeG, afterB, afterL, afterG));
        repaint.run();
    }
    private void selectEntry(DialogTreeNode node, Scene scene) {
        if (!(node.getIdentity() instanceof Entry entry)) return;
        switch (entry.kind) {
            case BODY -> scene.getSelectedThings().select(scene.getScene().getSimpleBodies().indexOf(entry.element));
            case LIGHT -> scene.getSelectedLights().select(scene.getScene().getLights().indexOf(entry.element));
            case GIZMO -> scene.getSelectedDebugThingGroups().select(scene.getDebugThingGroups().indexOf(entry.element));
            default -> { }
        }
    }
    public void deleteSelected() {
        Scene scene = model.getScene();
        if (scene.getSelectedThings().numberOfSelections() == 0 && scene.getSelectedLights().numberOfSelections() == 0
            && scene.getSelectedDebugThingGroups().numberOfSelections() == 0) return;
        model.getEditHistory().getSceneHistory().perform(text("IDM_SELECTOR_DELETE", "Delete selected"),
            () -> new SceneSelectionEditor(scene).deleteSelected());
        repaint.run();
    }
    public ArrayList<SimpleBody> selectedBodies(List<DialogTreeNode> nodes) {
        ArrayList<SimpleBody> result = new ArrayList<SimpleBody>();
        for (DialogTreeNode node : nodes)
            if (node.getIdentity() instanceof Entry entry && entry.kind == Kind.BODY)
                result.add((SimpleBody)entry.element);
        return result;
    }
    public boolean anyHidden(List<SimpleBody> bodies) {
        return bodies.stream().anyMatch(model.getScene()::isHidden);
    }
    public void setHidden(List<SimpleBody> bodies, boolean hidden) {
        for (SimpleBody body : bodies) model.getScene().setHidden(body, hidden);
        repaint.run();
    }
}
