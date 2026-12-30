package model.selection;

import java.util.List;

import vsdk.toolkit.common.Entity;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.light.Light;
import vsdk.toolkit.environment.scene.SimpleBody;
import model.Scene;
import model.BodyPlacement;


/**
Editing operations over the selected things (bodies, lights and debug groups)
of a scene. It does not depend on any GUI or rendering technology.
*/
public class SceneSelectionEditor
{
    private final Scene scene;

    public SceneSelectionEditor(Scene scene)
    {
        this.scene = scene;
    }

    /**
    Calculates the centroid of the group of selected things (bodies and
    lights), as the mean of their positions. With a single selected thing this
    is its position.
    @return the centroid, or null if no thing is selected
    */
    public Vector3Dd computeSelectionCentroid()
    {
        Vector3Dd sum = new Vector3Dd();
        int count = 0;
        int i;

        scene.getSelectedThings().sync();
        for ( i = 0; i < scene.getSelectedThings().size(); i++ ) {
            if ( !scene.getSelectedThings().isSelected(i) ) continue;
            sum = sum.add(scene.getScene().getSimpleBodies().get(i).getPosition());
            count++;
        }
        scene.getSelectedLights().sync();
        for ( i = 0; i < scene.getSelectedLights().size(); i++ ) {
            if ( !scene.getSelectedLights().isSelected(i) ) continue;
            sum = sum.add(scene.getScene().getLights().get(i).getPosition());
            count++;
        }
        if ( count == 0 ) {
            return null;
        }
        return sum.multiply(1.0 / count);
    }

    /**
    @param position where the translation gizmo is to be placed
    @return a pure translation matrix for the translation gizmo
    */
    public static Matrix4x4d createTranslationGizmoMatrix(Vector3Dd position)
    {
        Matrix4x4d composed = new Matrix4x4d();

        composed = composed.withVal(0, 3, position.x());
        composed = composed.withVal(1, 3, position.y());
        composed = composed.withVal(2, 3, position.z());
        return composed;
    }

    /**
    @param body body the rotation gizmo is to be placed at
    @return a matrix with the orientation and position of the body, for the
    rotation gizmo
    */
    public static Matrix4x4d createRotationGizmoMatrix(SimpleBody body)
    {
        return new Matrix4x4d(BodyPlacement.editableRotation(body)).withTranslation(body.getPosition());
    }

    /**
    Moves rigidly the group of selected things (bodies and lights), so that the group centroid
    goes from oldCentroid to newCentroid. Relative positions are preserved.
    @param oldCentroid centroid of the group before the movement
    @param newCentroid centroid of the group after the movement
    */
    public void applyTranslationToSelectedObjects(Vector3Dd oldCentroid,
                                                  Vector3Dd newCentroid)
    {
        SimpleBody gi;
        Light light;
        Vector3Dd delta = newCentroid.subtract(oldCentroid);
        int i;

        for ( i = 0; i < scene.getSelectedThings().size(); i++ ) {
            if ( !scene.getSelectedThings().isSelected(i) ) continue;
            gi = scene.getScene().getSimpleBodies().get(i);

            gi.setPosition(gi.getPosition().add(delta));
        }
        for ( i = 0; i < scene.getSelectedLights().size(); i++ ) {
            if ( !scene.getSelectedLights().isSelected(i) ) continue;
            light = scene.getScene().getLights().get(i);

            light.setPosition(light.getPosition().add(delta));
        }
    }

    /**
    @return the first selected body, or null if no body is selected
    */
    public SimpleBody getFirstSelectedBody()
    {
        int firstThingSelected = scene.getSelectedThings().firstSelected();

        if ( firstThingSelected < 0 ) {
            return null;
        }
        return scene.getScene().getSimpleBodies().get(firstThingSelected);
    }

    /**
    Selects the previous body of the scene or, if there are no bodies to
    select, the previous debug group. Lights are unselected.
    */
    public void selectPrevious()
    {
        scene.getSelectedLights().unselectAll();
        if ( scene.getSelectedDebugThingGroups().numberOfSelections() < 1 ) {
            scene.getSelectedThings().selectPrevious();
        }
        if ( scene.getSelectedThings().numberOfSelections() < 1 ) {
            scene.getSelectedDebugThingGroups().selectPrevious();
        }
    }

    /**
    Selects the next body of the scene or, if there are no bodies to select,
    the next debug group. Lights are unselected.
    */
    public void selectNext()
    {
        scene.getSelectedLights().unselectAll();
        if ( scene.getSelectedDebugThingGroups().numberOfSelections() < 1 ) {
            scene.getSelectedThings().selectNext();
        }
        if ( scene.getSelectedThings().numberOfSelections() < 1 ) {
            scene.getSelectedDebugThingGroups().selectNext();
        }
    }

    /**
    Removes from the scene the selected bodies, lights and debug groups. The
    removed bodies (with their geometries) and lights are disposed, so their
    subscribers (i.e. editors) learn that they were deleted.
    */
    public void deleteSelected()
    {
        int i;

        List<Object> removedThings = scene.getSelectedThings().removeSelected();
        List<Object> removedLights = scene.getSelectedLights().removeSelected();
        for ( i = scene.getDebugThingGroups().size()-1; i >= 0; i-- ) {
            if ( scene.getSelectedDebugThingGroups().isSelected(i) ) {
                scene.getDebugThingGroups().remove(i);
            }
        }
        scene.getSelectedThings().sync();

        disposeRemoved(removedThings);
        disposeRemoved(removedLights);
    }

    private static void disposeRemoved(List<Object> removed)
    {
        for ( Object element : removed ) {
            if ( element instanceof SimpleBody body &&
                 body.getGeometry() != null ) {
                body.getGeometry().dispose();
            }
            if ( element instanceof Entity entity ) {
                entity.dispose();
            }
        }
    }

    /**
    @return a one line description of the current selection, for the user
    */
    public String describeSelection()
    {
        String msg = "";
        int n;

        //-----------------------------------------------------------------
        scene.getSelectedThings().sync();
        n = scene.getSelectedThings().numberOfSelections();
        if ( n == 0 ) {
            msg += "All things are UNSELECTED";
        }
        else if ( n == 1 ) {
            int f = scene.getSelectedThings().firstSelected();
            SimpleBody body = (SimpleBody)(scene.getScene().getSimpleBodies().get(f));
            // A CSG body (of an imported .ray scene) has no geometry
            Object described = body.getGeometry() != null ? body.getGeometry() : body;
            msg = "Thing [" + f + "] selected, which is a [" +
                described.getClass().getName() + "]";
        }
        else {
            msg += "" + n + " things selected";
        }

        //-----------------------------------------------------------------
        scene.getSelectedLights().sync();
        n = scene.getSelectedLights().numberOfSelections();
        if ( n == 1 ) {
            msg += "; Light [" + scene.getSelectedLights().firstSelected() + "] selected";
        }
        else if ( n > 1 ) {
            msg += "; " + n + " lights selected";
        }

        //-----------------------------------------------------------------
        scene.getSelectedDebugThingGroups().sync();
        n = scene.getSelectedDebugThingGroups().numberOfSelections();
        if ( n == 0 ) {
            msg += "; All visual debug groups are UNSELECTED";
        }
        else if ( n == 1 ) {
            int f = scene.getSelectedDebugThingGroups().firstSelected();
            msg += "; Debug group [" + f + "] selected.";
        }
        else {
            msg += "; " + n + " debug groups selected";
        }
        return msg;
    }
}
