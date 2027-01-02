#ifndef __WIDGET_CATALOG_CATEGORY__
#define __WIDGET_CATALOG_CATEGORY__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"

class WidgetCommand;

/** A category of a WidgetCatalog, with its items in order */
class WidgetCatalogCategory {
private:
    String id;
    String name;
    /// BORROW: commands of the `Widget` context; deleted in `Widget::~Widget`; never deleted here.
    ArrayList<WidgetCommand*> items;

public:
    WidgetCatalogCategory(const String& id, const String& name) : id(id), name(name) {}

    const String& getId() const { return id; }
    const String& getName() const { return name; }
    const ArrayList<WidgetCommand*>& getItems() const { return items; }
    /// BORROW: `itemRef`: kept in `items`; never deleted here.
    void addItem(WidgetCommand* itemRef);
    void clear();
};

#endif
