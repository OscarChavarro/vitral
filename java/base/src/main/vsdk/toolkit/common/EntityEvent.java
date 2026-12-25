package vsdk.toolkit.common;

/**
Event emitted by an `Entity` to its subscribers (see
`Entity.addEntityListener`) when the entity changes or is discarded.
*/
public class EntityEvent
{
    /**
    Kinds of events an entity can emit.
    */
    public enum Type
    {
        /** Some attribute of the entity changed, see `Entity.update()` */
        UPDATED,
        /** The entity was discarded, see `Entity.dispose()` */
        DELETED
    }

    /// BORROW: entity that emits the event; valid during the notification.
    private final Entity sourceRef;
    private final Type type;

    /**
    @param sourceRef entity that emits the event
    @param type kind of event
    */
    /// BORROW: `sourceRef`: kept in attribute `sourceRef` (see its owner).
    public EntityEvent(Entity sourceRef, Type type)
    {
        this.sourceRef = sourceRef;
        this.type = type;
    }

    /**
    @return the entity that emitted the event
    */
    /// BORROW (return): attribute `sourceRef`.
    public Entity getSource()
    {
        return sourceRef;
    }

    /**
    @return the kind of event
    */
    public Type getType()
    {
        return type;
    }

}
