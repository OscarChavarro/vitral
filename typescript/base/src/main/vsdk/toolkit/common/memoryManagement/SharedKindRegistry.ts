import { IllegalArgumentException } from "../../../../java/lang/IllegalArgumentException.js";

/** A class whose instances a `SharedKindRegistry` tags */
export type SharedKindClass = abstract new (...args: any[]) => object;

/**
The kind tags of the polymorphic references of a `SharedTable` (a kind column
next to a row column): the position of the class in a list every worker
builds in the same order, as `ObjectGraphTransfer` agrees on its classes, so
a tag means the same class in every thread. It has no Java counterpart (see
`SharedTable`).
*/
export class SharedKindRegistry {
    /** The kind of a null reference */
    public static readonly NO_KIND = -1;

    private readonly classes: readonly SharedKindClass[];
    private readonly kinds: Map<SharedKindClass, number> = new Map<SharedKindClass, number>();

    /** @param classes the classes, in the order agreed by every worker */
    public constructor(classes: readonly SharedKindClass[]) {
        this.classes = [...classes];
        this.classes.forEach((c, i) => {
            if (this.kinds.has(c)) {
                throw new IllegalArgumentException("Class " + c.name + " appears twice in the registry");
            }
            this.kinds.set(c, i);
        });
    }

    /**
    @return the kind of the exact class of the object, or `NO_KIND` for null
    @throws IllegalArgumentException when the class is not registered
    */
    public kindOf(object: object | null): number {
        if (object === null) {
            return SharedKindRegistry.NO_KIND;
        }
        const kind: number | undefined = this.kinds.get(object.constructor as SharedKindClass);
        if (kind === undefined) {
            throw new IllegalArgumentException("Class " + object.constructor.name + " is not in the registry");
        }
        return kind;
    }

    /** @return the class of a kind, or null for `NO_KIND` */
    public classOf(kind: number): SharedKindClass | null {
        if (kind === SharedKindRegistry.NO_KIND) {
            return null;
        }
        const c: SharedKindClass | undefined = this.classes[kind];
        if (c === undefined) {
            throw new IllegalArgumentException("No class of kind " + kind + " in the registry");
        }
        return c;
    }

    public size(): number {
        return this.classes.length;
    }
}
