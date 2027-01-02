#include <stddef.h>
#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/gui/widget/WidgetCatalog.h"
#include "vsdk/toolkit/gui/widget/WidgetCatalogCategory.h"
#include "vsdk/toolkit/gui/widget/WidgetCommand.h"

WidgetCatalog::WidgetCatalog(Widget* parentRef)
    : name(""), pageSize(DEFAULT_PAGE_SIZE), categoryIndex(0), page(0)
{
    contextRef = parentRef;
}

WidgetCatalog::~WidgetCatalog()
{
    for ( long i = 0; i < categories.size(); i++ ) {
        delete categories.get(i);
    }
}

const String& WidgetCatalog::getName() const
{
    return name;
}

void WidgetCatalog::setName(const String& newName)
{
    name = newName;
}

int WidgetCatalog::getPageSize() const
{
    return pageSize;
}

void WidgetCatalog::setPageSize(int size)
{
    int first = page*pageSize;
    pageSize = Math::max(1, size);
    page = first/pageSize;
    fitPage();
}

const ArrayList<WidgetCatalogCategory*>& WidgetCatalog::getCategories() const
{
    return categories;
}

void WidgetCatalog::addCategory(WidgetCatalogCategory* category)
{
    categories.add(category);
}

WidgetCatalogCategory* WidgetCatalog::getCategoryById(const String& id) const
{
    int index = findCategory(id);
    if ( index < 0 ) {
        return NULL;
    }
    return categories.get(index);
}

WidgetCatalogCategory* WidgetCatalog::getCurrentCategory() const
{
    if ( categories.isEmpty() ) {
        return NULL;
    }
    return categories.get(categoryIndex);
}

BOOLEAN WidgetCatalog::setCurrentCategory(const String& id)
{
    int index = findCategory(id);
    if ( index < 0 ) {
        return FALSE;
    }
    categoryIndex = index;
    page = 0;
    return TRUE;
}

int WidgetCatalog::getPage()
{
    fitPage();
    return page;
}

int WidgetCatalog::getPageCount() const
{
    int count = categories.isEmpty() ? 0 : (int)getCurrentCategory()->getItems().size();
    return Math::max(1, count/pageSize + (count % pageSize > 0 ? 1 : 0));
}

void WidgetCatalog::turnPage(int count)
{
    page += count;
    fitPage();
}

ArrayList<WidgetCommand*> WidgetCatalog::getPageItems()
{
    ArrayList<WidgetCommand*> pageItems;
    if ( !categories.isEmpty() ) {
        const ArrayList<WidgetCommand*>& items = getCurrentCategory()->getItems();
        int first = getPage()*pageSize;
        for ( int i = first; i < items.size() && i - first < pageSize; i++ ) {
            pageItems.add(items.get(i));
        }
    }
    return pageItems;
}

WidgetCommand* WidgetCatalog::getChosenItem() const
{
    for ( long i = 0; i < categories.size(); i++ ) {
        const ArrayList<WidgetCommand*>& items = categories.get(i)->getItems();
        for ( long j = 0; j < items.size(); j++ ) {
            if ( items.get(j)->isActive() ) {
                return items.get(j);
            }
        }
    }
    return NULL;
}

BOOLEAN WidgetCatalog::chooseItem(const String& id)
{
    if ( id.isEmpty() ) {
        activateOnly(id);
        return TRUE;
    }
    for ( int i = 0; i < categories.size(); i++ ) {
        const ArrayList<WidgetCommand*>& items = categories.get(i)->getItems();
        for ( int j = 0; j < items.size(); j++ ) {
            if ( id.equals(items.get(j)->getId()) ) {
                if ( !items.get(j)->isEnabled() ) {
                    return FALSE;
                }
                activateOnly(id);
                categoryIndex = i;
                page = j/pageSize;
                return TRUE;
            }
        }
    }
    return FALSE;
}

int WidgetCatalog::findCategory(const String& id) const
{
    for ( int i = 0; i < categories.size(); i++ ) {
        if ( categories.get(i)->getId().equals(id) ) {
            return i;
        }
    }
    return -1;
}

void WidgetCatalog::activateOnly(const String& id)
{
    for ( long i = 0; i < categories.size(); i++ ) {
        const ArrayList<WidgetCommand*>& items = categories.get(i)->getItems();
        for ( long j = 0; j < items.size(); j++ ) {
            items.get(j)->setActive(!id.isEmpty() && id.equals(items.get(j)->getId()));
        }
    }
}

void WidgetCatalog::fitPage()
{
    page = Math::max(0, Math::min(page, getPageCount() - 1));
}

String WidgetCatalog::toString() const
{
    return String("Catalog \"") + name + "\" with " +
        String::valueOf((long)categories.size()) + " categories\n";
}

const Class WidgetCatalog::CLASS = { "WidgetCatalog", &WidgetElement::CLASS };

const Class *
WidgetCatalog::getClass() const
{
    return &CLASS;
}
