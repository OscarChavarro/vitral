#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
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

const java::String& WidgetCatalog::getName() const
{
    return name;
}

void WidgetCatalog::setName(const java::String& newName)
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
    pageSize = java::Math::max(1, size);
    page = first/pageSize;
    fitPage();
}

const java::ArrayList<WidgetCatalogCategory*>& WidgetCatalog::getCategories() const
{
    return categories;
}

void WidgetCatalog::addCategory(WidgetCatalogCategory* category)
{
    categories.add(category);
}

WidgetCatalogCategory* WidgetCatalog::getCategoryById(const java::String& id) const
{
    int index = findCategory(id);
    if ( index < 0 ) {
        return nullptr;
    }
    return categories.get(index);
}

WidgetCatalogCategory* WidgetCatalog::getCurrentCategory() const
{
    if ( categories.isEmpty() ) {
        return nullptr;
    }
    return categories.get(categoryIndex);
}

bool WidgetCatalog::setCurrentCategory(const java::String& id)
{
    int index = findCategory(id);
    if ( index < 0 ) {
        return false;
    }
    categoryIndex = index;
    page = 0;
    return true;
}

int WidgetCatalog::getPage()
{
    fitPage();
    return page;
}

int WidgetCatalog::getPageCount() const
{
    int count = categories.isEmpty() ? 0 : (int)getCurrentCategory()->getItems().size();
    return java::Math::max(1, count/pageSize + (count % pageSize > 0 ? 1 : 0));
}

void WidgetCatalog::turnPage(int count)
{
    page += count;
    fitPage();
}

java::ArrayList<WidgetCommand*> WidgetCatalog::getPageItems()
{
    java::ArrayList<WidgetCommand*> pageItems;
    if ( !categories.isEmpty() ) {
        const java::ArrayList<WidgetCommand*>& items = getCurrentCategory()->getItems();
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
        const java::ArrayList<WidgetCommand*>& items = categories.get(i)->getItems();
        for ( long j = 0; j < items.size(); j++ ) {
            if ( items.get(j)->isActive() ) {
                return items.get(j);
            }
        }
    }
    return nullptr;
}

bool WidgetCatalog::chooseItem(const java::String& id)
{
    if ( id.isEmpty() ) {
        activateOnly(id);
        return true;
    }
    for ( int i = 0; i < categories.size(); i++ ) {
        const java::ArrayList<WidgetCommand*>& items = categories.get(i)->getItems();
        for ( int j = 0; j < items.size(); j++ ) {
            if ( id.equals(items.get(j)->getId()) ) {
                if ( !items.get(j)->isEnabled() ) {
                    return false;
                }
                activateOnly(id);
                categoryIndex = i;
                page = j/pageSize;
                return true;
            }
        }
    }
    return false;
}

int WidgetCatalog::findCategory(const java::String& id) const
{
    for ( int i = 0; i < categories.size(); i++ ) {
        if ( categories.get(i)->getId().equals(id) ) {
            return i;
        }
    }
    return -1;
}

void WidgetCatalog::activateOnly(const java::String& id)
{
    for ( long i = 0; i < categories.size(); i++ ) {
        const java::ArrayList<WidgetCommand*>& items = categories.get(i)->getItems();
        for ( long j = 0; j < items.size(); j++ ) {
            items.get(j)->setActive(!id.isEmpty() && id.equals(items.get(j)->getId()));
        }
    }
}

void WidgetCatalog::fitPage()
{
    page = java::Math::max(0, java::Math::min(page, getPageCount() - 1));
}

java::String WidgetCatalog::toString() const
{
    return java::String("Catalog \"") + name + "\" with " +
        java::String::valueOf((long)categories.size()) + " categories\n";
}
