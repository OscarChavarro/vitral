#ifndef __WIDGET_CATALOG__
#define __WIDGET_CATALOG__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/gui/widget/WidgetElement.h"

class WidgetCatalogCategory;
class WidgetCommand;

/**
Items to choose from, by categories and with pages. It has the state (the
category, the page and the item that is chosen) and its rules, without drawing.

Each item is a WidgetCommand: its name, its description and its image are the
ones of the catalog, and the chosen one is the active one.
*/
class WidgetCatalog : public WidgetElement {
private:
    enum { DEFAULT_PAGE_SIZE = 8 };

    String name;
    /// OWN: elements deleted in `WidgetCatalog::~WidgetCatalog`.
    ArrayList<WidgetCatalogCategory*> categories;
    int pageSize;
    int categoryIndex;
    int page;

    WidgetCatalog(const WidgetCatalog& other);
    WidgetCatalog& operator=(const WidgetCatalog& other);

    int findCategory(const String& id) const;
    void activateOnly(const String& id);
    void fitPage();

public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    /// BORROW: `parentRef`: kept in attribute `contextRef` (see its owner); never deleted here.
    explicit WidgetCatalog(Widget* parentRef);
    virtual ~WidgetCatalog();

    const String& getName() const;
    void setName(const String& newName);
    int getPageSize() const;

    /**
    Changes how many items a page has, and goes to the page where the first one
    of before is
    @param size 1 or more; another value is taken as 1
    */
    void setPageSize(int size);
    const ArrayList<WidgetCatalogCategory*>& getCategories() const;
    /// OWN: `category`: ownership passes to this catalog; deleted in the destructor.
    void addCategory(WidgetCatalogCategory* category);
    /// BORROW (return): element of `categories`, or null; never deleted by the caller.
    WidgetCatalogCategory* getCategoryById(const String& id) const;
    /// BORROW (return): element of `categories`, or null when there is none; never deleted by the
    /// caller.
    WidgetCatalogCategory* getCurrentCategory() const;

    /**
    Shows the first page of a category
    @return false, and no change, when there is no such category
    */
    BOOLEAN setCurrentCategory(const String& id);

    /**
    @return the page that is shown, from 0
    */
    int getPage();

    /**
    @return pages of the current category, 1 at least
    */
    int getPageCount() const;

    /**
    Goes some pages forward, or back with a negative number, until the first or
    the last one
    */
    void turnPage(int count);
    /// BORROW (return): commands of the `Widget` context; never deleted by the caller.
    ArrayList<WidgetCommand*> getPageItems();
    /// BORROW (return): the chosen item, in any category, or null; never deleted by the caller.
    WidgetCommand* getChosenItem() const;

    /**
    Chooses an item and shows its page
    @param id the one of the item, or empty (null in Java) for none
    @return false, and no change, when there is no such item or it is disabled
    */
    BOOLEAN chooseItem(const String& id);
    virtual String toString() const;
};

#endif
