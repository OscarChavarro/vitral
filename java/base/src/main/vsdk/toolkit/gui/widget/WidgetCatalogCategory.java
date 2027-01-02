package vsdk.toolkit.gui.widget;

import java.util.ArrayList;
import java.util.Collections;
import java.util.List;

/** A category of a WidgetCatalog, with its items in order */
public class WidgetCatalogCategory {
    private final String id;
    private final String name;
    /// BORROW: commands of the `Widget` context, which outlives this object.
    private final ArrayList<WidgetCommand> items;

    public WidgetCatalogCategory(String id, String name)
    {
        this.id = id;
        this.name = name;
        items = new ArrayList<WidgetCommand>();
    }

    public String getId()
    {
        return id;
    }

    public String getName()
    {
        return name;
    }

    public List<WidgetCommand> getItems()
    {
        return Collections.unmodifiableList(items);
    }

    /// BORROW: `itemRef`: kept in `items`.
    public void addItem(WidgetCommand itemRef)
    {
        items.add(itemRef);
    }

    public void clear()
    {
        items.clear();
    }
}
