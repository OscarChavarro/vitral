package vsdk.toolkit.gui.dialog.components;

import java.util.ArrayList;
import java.util.Collections;
import java.util.List;

/** A hierarchy row with identity separate from its display label. */
public final class DialogTreeNode {
    private final String label;
    /// BORROW: object of the application that the row stands for, may be null; never used nor
    /// released here.
    private final Object identityRef;
    private final ArrayList<DialogTreeNode> children = new ArrayList<DialogTreeNode>();

    /// BORROW: `identityRef`: kept in attribute `identityRef` (see its owner).
    public DialogTreeNode(String label, Object identityRef) {
        this.label = label;
        this.identityRef = identityRef;
    }
    public String getLabel() { return label; }
    /// BORROW (return): attribute `identityRef`.
    public Object getIdentity() { return identityRef; }
    public List<DialogTreeNode> getChildren() { return Collections.unmodifiableList(children); }
    public void add(DialogTreeNode child) { children.add(child); }
    @Override public String toString() { return label; }
}
