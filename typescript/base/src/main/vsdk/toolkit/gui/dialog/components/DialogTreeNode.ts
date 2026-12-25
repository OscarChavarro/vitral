import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { Collections } from "../../../../../java/util/Collections.js";

/** A hierarchy row with identity separate from its display label. */
export class DialogTreeNode {
    private readonly label: string;
    /// BORROW: object of the application that the row stands for, may be null; never used nor released here
    private readonly identityRef: unknown;
    private readonly children: ArrayList<DialogTreeNode> = new ArrayList<DialogTreeNode>();

    /// BORROW: `identityRef`: kept in attribute `identityRef`
    public constructor(label: string, identityRef: unknown) {
        this.label = label;
        this.identityRef = identityRef;
    }
    public getLabel(): string {
        return this.label;
    }
    /// BORROW (return): attribute `identityRef`
    public getIdentity(): unknown {
        return this.identityRef;
    }
    public getChildren(): ArrayList<DialogTreeNode> {
        return Collections.unmodifiableList(this.children);
    }
    public add(child: DialogTreeNode): void {
        this.children.add(child);
    }
    public toString(): string {
        return this.label;
    }
}
