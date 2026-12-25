import type { Entity } from "./Entity.js";

/** Kinds of events an entity can emit (Java `EntityEvent.Type`). */
export enum EntityEventType {
    /** Some attribute of the entity changed, see `Entity.update()` */
    UPDATED = 0,
    /** The entity was discarded, see `Entity.dispose()` */
    DELETED = 1,
}

/**
Event emitted by an `Entity` to its subscribers (see
`Entity.addEntityListener`) when the entity changes or is discarded.
*/
export class EntityEvent {
    /// BORROW: entity that emits the event; valid during the notification
    private readonly sourceRef: Entity;
    private readonly type: EntityEventType;

    /**
    @param sourceRef entity that emits the event
    @param type kind of event
    */
    /// BORROW: `sourceRef`: kept in attribute `sourceRef`
    public constructor(sourceRef: Entity, type: EntityEventType) {
        this.sourceRef = sourceRef;
        this.type = type;
    }

    /** @return the entity that emitted the event */
    /// BORROW (return): attribute `sourceRef`
    public getSource(): Entity {
        return this.sourceRef;
    }

    /** @return the kind of event */
    public getType(): EntityEventType {
        return this.type;
    }
}
