package vsdk.toolkit.gui.dialog.runtime;

import java.util.HashMap;
import java.util.Map;
import vsdk.toolkit.gui.widget.WidgetDialog;

/** Per-opening values and lifetime for a dialog definition. */
public final class DialogSession {
    /// BORROW: dialog definition of the caller, owned by its `Widget`; must outlive this session.
    private final WidgetDialog definitionRef;
    private final Map<String, String> drafts = new HashMap<String, String>();
    private boolean open = true;
    private boolean busy;
    private long generation;

    /// BORROW: `definitionRef`: kept in attribute `definitionRef` (see its owner).
    public DialogSession(WidgetDialog definitionRef) {
        if (definitionRef == null) throw new IllegalArgumentException("Missing dialog definition");
        this.definitionRef = definitionRef;
    }
    /// BORROW (return): attribute `definitionRef`.
    public WidgetDialog getDefinition() { return definitionRef; }
    public void setDraft(String binding, String value) { drafts.put(binding, value); }
    public String getDraft(String binding) { return drafts.get(binding); }
    public boolean isOpen() { return open; }
    public boolean isBusy() { return busy; }
    public long beginAction() {
        if (!open || busy) return -1;
        busy = true;
        return ++generation;
    }
    public boolean completeAction(long request) {
        if (!open || !busy || request != generation) return false;
        busy = false;
        return true;
    }
    public void close() { open = false; busy = false; ++generation; }
}
