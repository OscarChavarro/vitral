package vsdk.toolkit.gui.editor;

import java.util.ArrayList;
import java.util.List;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.Entity;
import vsdk.toolkit.environment.geometry.volume.Cone;
import vsdk.toolkit.environment.geometry.volume.Sphere;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertNotNull;
import static org.junit.jupiter.api.Assertions.assertNull;
import static org.junit.jupiter.api.Assertions.assertTrue;

class GenericEditorTest
{
    /** Records the presentation hooks instead of creating widgets. */
    private static class RecordingEditor extends GenericEditor
    {
        final List<String> controls = new ArrayList<String>();
        String message = null;
        String clearedMessage = null;

        @Override
        protected void beginBuild(String title)
        {
            controls.clear();
        }

        @Override
        protected void addControl(ControlSpecification specification,
            String value)
        {
            controls.add(specification.getLabel() + "=" + value);
        }

        @Override
        protected void endBuild()
        {
        }

        @Override
        protected void showValidationMessage(String message)
        {
            this.message = message;
        }

        @Override
        protected void setControlValue(ControlSpecification specification,
            String value)
        {
            for ( int i = 0; i < controls.size(); i++ ) {
                if ( controls.get(i).startsWith(specification.getLabel() + "=") ) {
                    controls.set(i, specification.getLabel() + "=" + value);
                }
            }
        }

        @Override
        protected void clearControls(String message)
        {
            controls.clear();
            clearedMessage = message;
        }

        ControlSpecification first()
        {
            return specifications.get(0);
        }
    }

    @Test
    void parsesOpenAndClosedIntervals()
    {
        // Action
        ControlSpecification open = ControlSpecification.parse(
            "double;radius;(0, INFINITE)");

        ControlSpecification closed = ControlSpecification.parse(
            "int;count;[1, 10]");

        ControlSpecification unbounded = ControlSpecification.parse(
            "double;offset");

        // Assert
        assertNotNull(open);
        assertEquals("double", open.getType());
        assertEquals("radius", open.getName());
        assertEquals("Radius", open.getLabel());
        assertFalse(open.contains(0.0));
        assertFalse(open.contains(-1.0));
        assertTrue(open.contains(1e-9));
        assertTrue(open.contains(1e300));
        assertNotNull(closed);
        assertTrue(closed.contains(1));
        assertTrue(closed.contains(10));
        assertFalse(closed.contains(0));
        assertFalse(closed.contains(11));
        assertNotNull(unbounded);
        assertTrue(unbounded.contains(-1e300));
    }

    @Test
    void rejectsMalformedSpecifications()
    {
        // Action
        ControlSpecification firstParsed = ControlSpecification.parse("double");
        ControlSpecification secondParsed = ControlSpecification.parse("double;radius;0, 1");
        ControlSpecification thirdParsed = ControlSpecification.parse("double;radius;(1, 0)");
        ControlSpecification fourthParsed = ControlSpecification.parse("double;radius;(a, 1)");

        // Assert
        assertNull(firstParsed);
        assertNull(secondParsed);
        assertNull(thirdParsed);
        assertNull(fourthParsed);
    }

    @Test
    void editsSphereRadiusThroughAccessors()
    {
        // 1. Arrange
        Sphere sphere = new Sphere(1.0);
        RecordingEditor editor = new RecordingEditor();
        List<Entity> changed = new ArrayList<Entity>();
        editor.setListener(changed::add);

        // Action
        editor.build(sphere);

        // Assert
        assertEquals(List.of("Radius=1.0"), editor.controls);

        // Action
        boolean isFirstValueUpdated = editor.updateValue(editor.first(), "2.5");

        // Assert
        assertTrue(isFirstValueUpdated);
        assertEquals(2.5, sphere.getRadius());
        assertEquals(6.25, sphere.getRadiusSquared());
        assertEquals(1, changed.size());
        assertNull(editor.message);

        // Action
        boolean isSecondValueUpdated = editor.updateValue(editor.first(), "0");
        boolean isThirdValueUpdated = editor.updateValue(editor.first(), "-3");
        boolean isFourthValueUpdated = editor.updateValue(editor.first(), "abc");

        // Assert
        assertFalse(isSecondValueUpdated);
        assertFalse(isThirdValueUpdated);
        assertFalse(isFourthValueUpdated);
        assertEquals(2.5, sphere.getRadius());
        assertEquals(1, changed.size());
        assertNotNull(editor.message);
    }

    @Test
    void editsConeAttributesThroughAccessors()
    {
        // 1. Arrange
        Cone cone = new Cone(1.0, 0.0, 2.0);
        RecordingEditor editor = new RecordingEditor();

        // Action
        editor.build(cone);

        // Assert
        assertEquals(List.of("BottomRadius=1.0", "TopRadius=0.0", "Height=2.0"),
            editor.controls);

        // Action
        ControlSpecification bottom = editor.specifications.get(0);
        ControlSpecification top = editor.specifications.get(1);
        ControlSpecification height = editor.specifications.get(2);
        boolean isFirstValueUpdated = editor.updateValue(bottom, "0");
        boolean isSecondValueUpdated = editor.updateValue(top, "0");
        boolean isThirdValueUpdated = editor.updateValue(top, "0.5");
        boolean isFourthValueUpdated = editor.updateValue(height, "0");
        boolean isFifthValueUpdated = editor.updateValue(height, "3");

        // Assert
        assertFalse(isFirstValueUpdated);
        assertTrue(isSecondValueUpdated);
        assertTrue(isThirdValueUpdated);
        assertFalse(isFourthValueUpdated);
        assertTrue(isFifthValueUpdated);
        assertEquals(1.0, cone.getBottomRadius());
        assertEquals(0.5, cone.getTopRadius());
        assertEquals(3.0, cone.getHeight());
    }

    @Test
    void refreshesControlsWhenEntityIsUpdated()
    {
        // 1. Arrange
        Sphere sphere = new Sphere(1.0);
        RecordingEditor editor = new RecordingEditor();

        // Action
        editor.build(sphere);

        // A change made by another tool, announced with update()
        sphere.setRadius(4.0);
        sphere.update();

        // Assert
        assertEquals(List.of("Radius=4.0"), editor.controls);
    }

    @Test
    void clearsControlsWhenEntityIsDisposed()
    {
        // 1. Arrange
        Sphere sphere = new Sphere(1.0);
        RecordingEditor editor = new RecordingEditor();

        // Action
        editor.build(sphere);

        sphere.dispose();

        // Assert
        assertTrue(editor.isEntityDeleted());
        assertNull(editor.getEntity());
        assertTrue(editor.controls.isEmpty());
        assertEquals("Entity deleted (Sphere).", editor.clearedMessage);

        // Action
        boolean isValueUpdated = editor.updateValue(ControlSpecification.parse(
            "double;radius;(0, INFINITE)"), "2");

        // Assert
        assertFalse(isValueUpdated);
    }

    @Test
    void stopsListeningToPreviousEntity()
    {
        // 1. Arrange
        Sphere first = new Sphere(1.0);
        Sphere second = new Sphere(2.0);
        RecordingEditor editor = new RecordingEditor();

        // Action
        editor.build(first);
        editor.build(second);

        first.dispose();

        // Assert
        assertFalse(editor.isEntityDeleted());
        assertEquals(List.of("Radius=2.0"), editor.controls);
    }

    @Test
    void reportsEntitiesWithoutSpecifications()
    {
        // 1. Arrange
        RecordingEditor editor = new RecordingEditor();

        // Action
        editor.build(new Entity());

        // Assert
        assertTrue(editor.controls.isEmpty());
        assertNotNull(editor.message);
    }
}
