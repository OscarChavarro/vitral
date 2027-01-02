#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/gui/widget/WidgetCatalogCategory.h"

void WidgetCatalogCategory::addItem(WidgetCommand* itemRef)
{
    items.add(itemRef);
}

void WidgetCatalogCategory::clear()
{
    items.clear();
}
