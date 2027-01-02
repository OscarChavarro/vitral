#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/gui/widget/WidgetCatalogCategory.h"

void WidgetCatalogCategory::addItem(WidgetCommand* itemRef)
{
    items.add(itemRef);
}

void WidgetCatalogCategory::clear()
{
    items.clear();
}
