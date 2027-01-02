#ifndef __WIDGET_CATALOG_CATEGORY__
#define __WIDGET_CATALOG_CATEGORY__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"

class WidgetCommand;

/** A category of a WidgetCatalog, with its items in order */
class WidgetCatalogCategory {
private:
    java::String id;
    java::String name;
    /// BORROW: commands of the `Widget` context; deleted in `Widget::~Widget`; never deleted here.
    java::ArrayList<WidgetCommand*> items;

public:
    WidgetCatalogCategory(const java::String& id, const java::String& name) : id(id), name(name) {}

    const java::String& getId() const { return id; }
    const java::String& getName() const { return name; }
    const java::ArrayList<WidgetCommand*>& getItems() const { return items; }
    /// BORROW: `itemRef`: kept in `items`; never deleted here.
    void addItem(WidgetCommand* itemRef);
    void clear();
};

#endif
