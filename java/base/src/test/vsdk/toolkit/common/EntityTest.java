package vsdk.toolkit.common;

import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.ObjectInputStream;
import java.io.ObjectOutputStream;
import java.io.Serial;
import java.util.ArrayList;
import java.util.List;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector4Dd;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;

class EntityTest
{
    /**
    Listener that keeps the events it receives and, on request, unsubscribes
    itself while it is being notified.
    */
    private static final class RecordingListener implements EntityListener
    {
        private final List<EntityEvent> events = new ArrayList<EntityEvent>();
        private final boolean leavesAfterFirstEvent;

        private RecordingListener(boolean leavesAfterFirstEvent)
        {
            this.leavesAfterFirstEvent = leavesAfterFirstEvent;
        }

        @Override
        public void notifyEntityEvent(EntityEvent event)
        {
            events.add(event);
            if ( leavesAfterFirstEvent ) {
                event.getSource().removeEntityListener(this);
            }
        }

        private List<EntityEvent.Type> types()
        {
            return events.stream().map(EntityEvent::getType).toList();
        }
    }

    /**
    Entity with a complete get / set pair for each type supported by the
    generic editors, plus near misses that are not editable variables.
    */
    private static final class EditableEntity extends Entity
    {
        @Serial private static final long serialVersionUID = 20261204L;

        public long getCount() { return 0L; }
        public void setCount(long value) { }
        public int getSides() { return 0; }
        public void setSides(int value) { }
        public float getWeight() { return 0.0f; }
        public void setWeight(float value) { }
        public double getInnerRadius() { return 0.0; }
        public void setInnerRadius(double value) { }
        public byte getMask() { return 0; }
        public void setMask(byte value) { }
        public boolean getClosed() { return false; }
        public void setClosed(boolean value) { }
        public char getLetter() { return 'a'; }
        public void setLetter(char value) { }
        public short getLevel() { return 0; }
        public void setLevel(short value) { }
        public String getName() { return ""; }
        public void setName(String value) { }
        public Vector2Dd getUv() { return null; }
        public void setUv(Vector2Dd value) { }
        public Vector3Dd getPosition() { return null; }
        public void setPosition(Vector3Dd value) { }
        public Vector4Dd getPlane() { return null; }
        public void setPlane(Vector4Dd value) { }
        public ColorRgb getDiffuse() { return null; }
        public void setDiffuse(ColorRgb value) { }
        public Matrix4x4d getRotation() { return null; }
        public void setRotation(Matrix4x4d value) { }

        public double getReadOnly() { return 0.0; }
        public void setWriteOnly(double value) { }
        public double getMismatched() { return 0.0; }
        public void setMismatched(int value) { }
        public double getIndexed(int index) { return 0.0; }
        public void setIndexed(double value) { }
        public double getChained() { return 0.0; }
        public EditableEntity setChained(double value) { return this; }
        public double getPair() { return 0.0; }
        public void setPair(double a, double b) { }
        public Object getUnsupported() { return null; }
        public void setUnsupported(Object value) { }
    }

    @Test
    void given_newEntity_when_queried_then_documentedDefaultsAreReturned()
    {
        // 1. Arrange
        final Entity entity = new Entity();

        // Action
        final int size = entity.getSizeInBytes();
        final List<String> specifications = entity.getControlSpecifications();
        specifications.add("double;Radius;(0, 1]");

        // Assert
        assertThat(size).isZero();
        assertThat(entity.getControlSpecifications())
            .isSameAs(specifications)
            .containsExactly("double;Radius;(0, 1]");
    }

    @Test
    void given_controlSpecifications_when_releasedWithNull_then_theNextAccessStartsEmpty()
    {
        // 1. Arrange
        final Entity entity = new Entity();
        final List<String> replacement = List.of("int;Sides;[3, 10]");

        // Action
        entity.setControlSpecifications(replacement);
        final List<String> replaced = entity.getControlSpecifications();
        entity.setControlSpecifications(null);
        final List<String> released = entity.getControlSpecifications();

        // Assert
        assertThat(replaced).isSameAs(replacement);
        assertThat(released).isEmpty();
    }

    @Test
    void given_listener_when_updatedAndDisposed_then_itIsNotifiedOncePerEventUntilDispose()
    {
        // 1. Arrange
        final Entity entity = new Entity();
        final RecordingListener listener = new RecordingListener(false);
        entity.addEntityListener(listener);
        entity.addEntityListener(listener);
        entity.addEntityListener(null);

        // Action
        entity.update();
        entity.dispose();
        entity.update();
        entity.dispose();

        // Assert
        assertThat(listener.types())
            .containsExactly(EntityEvent.Type.UPDATED, EntityEvent.Type.DELETED);
        assertThat(listener.events).allMatch(event -> event.getSource() == entity);
    }

    @Test
    void given_listenerThatLeavesWhileNotified_when_updated_then_theOthersAreStillNotified()
    {
        // 1. Arrange
        final Entity entity = new Entity();
        final RecordingListener leaving = new RecordingListener(true);
        final RecordingListener staying = new RecordingListener(false);
        entity.addEntityListener(leaving);
        entity.addEntityListener(staying);

        // Action
        entity.update();
        entity.update();

        // Assert
        assertThat(leaving.types()).containsExactly(EntityEvent.Type.UPDATED);
        assertThat(staying.types())
            .containsExactly(EntityEvent.Type.UPDATED, EntityEvent.Type.UPDATED);
    }

    @Test
    void given_removedOrUnknownListener_when_updated_then_nothingIsNotified()
    {
        // 1. Arrange
        final Entity entity = new Entity();
        final RecordingListener listener = new RecordingListener(false);

        // Action
        entity.removeEntityListener(listener);
        entity.addEntityListener(listener);
        entity.removeEntityListener(listener);
        entity.update();

        // Assert
        assertThat(listener.events).isEmpty();
    }

    @Test
    void given_subscribedEntity_when_serialized_then_stateIsKeptAndListenersAreNot()
        throws IOException, ClassNotFoundException
    {
        // 1. Arrange
        // The listener is not serializable, so this also proves that it is
        // left out of the stream.
        final Entity entity = new Entity();
        final RecordingListener listener = new RecordingListener(false);
        entity.getControlSpecifications().add("double;Radius;(0, 1]");
        entity.addEntityListener(listener);
        final ByteArrayOutputStream bytes = new ByteArrayOutputStream();

        // Action
        try ( ObjectOutputStream out = new ObjectOutputStream(bytes) ) {
            out.writeObject(entity);
        }
        final Entity restored;
        try ( ObjectInputStream in = new ObjectInputStream(
            new ByteArrayInputStream(bytes.toByteArray())) ) {
            restored = (Entity)in.readObject();
        }
        restored.update();

        // Assert
        assertThat(restored.getControlSpecifications())
            .containsExactly("double;Radius;(0, 1]");
        assertThat(listener.events).isEmpty();
    }

    @Test
    void given_entityWithAccessors_when_getEncapsulatedVariables_then_onlyCompletePairsOfSupportedTypes()
    {
        // 1. Arrange
        final Entity entity = new EditableEntity();

        // Action
        final ArrayList<String> variables = entity.getEncapsulatedVariables();

        // Assert
        assertThat(variables).containsExactlyInAnyOrder(
            "long:count",
            "int:sides",
            "float:weight",
            "double:innerRadius",
            "byte:mask",
            "boolean:closed",
            "char:letter",
            "short:level",
            "java.lang.String:name",
            "vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd:uv",
            "vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd:position",
            "vsdk.toolkit.mathCore.linealAlgebra.Vector4Dd:plane",
            "vsdk.toolkit.common.color.ColorRgb:diffuse",
            "vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d:rotation");
    }

    @Test
    void given_entityThatIsNotCloneable_when_cloned_then_theJavaContractExceptionIsThrown()
    {
        // 1. Arrange
        final Entity entity = new Entity();

        // Action / Assert
        assertThatThrownBy(entity::clone).isInstanceOf(CloneNotSupportedException.class);
    }

    private static final class CloneableEntity extends Entity implements Cloneable
    {
        @Serial private static final long serialVersionUID = 20261204L;
        private final int[] values = {1, 2, 3};
        private final String name = "original";
    }

    @Test
    void given_cloneableEntity_when_cloned_then_aShallowCopyIsReturned() throws Exception
    {
        // 1. Arrange
        final CloneableEntity entity = new CloneableEntity();

        // Action
        final Object copy = entity.clone();

        // Assert
        assertThat(copy).isInstanceOf(CloneableEntity.class).isNotSameAs(entity);
        assertThat(((CloneableEntity)copy).values).isSameAs(entity.values);
        assertThat(((CloneableEntity)copy).name).isEqualTo("original");
    }
}
