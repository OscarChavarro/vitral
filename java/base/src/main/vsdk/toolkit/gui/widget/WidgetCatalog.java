package vsdk.toolkit.gui.widget;

import java.util.ArrayList;
import java.util.Collections;
import java.util.List;

/**
Items to choose from, by categories and with pages. It has the state (the
category, the page and the item that is chosen) and its rules, without drawing.

Each item is a WidgetCommand: its name, its description and its image are the
ones of the catalog, and the chosen one is the active one.
*/
public class WidgetCatalog extends WidgetElement {
    private static final int DEFAULT_PAGE_SIZE = 8;

    private String name;
    /// OWN: part of this object.
    private final ArrayList<WidgetCatalogCategory> categories;
    private int pageSize;
    private int categoryIndex;
    private int page;

    /// BORROW: `parentRef`: kept in attribute `contextRef`.
    public WidgetCatalog(Widget parentRef)
    {
        contextRef = parentRef;
        categories = new ArrayList<WidgetCatalogCategory>();
        pageSize = DEFAULT_PAGE_SIZE;
    }

    public String getName()
    {
        return name;
    }

    public void setName(String newName)
    {
        name = newName;
    }

    public int getPageSize()
    {
        return pageSize;
    }

    /**
    Changes how many items a page has, and goes to the page where the first one
    of before is
    @param size 1 or more; another value is taken as 1
    */
    public void setPageSize(int size)
    {
        int first = page*pageSize;
        pageSize = Math.max(1, size);
        page = first/pageSize;
        fitPage();
    }

    public List<WidgetCatalogCategory> getCategories()
    {
        return Collections.unmodifiableList(categories);
    }

    /// OWN: `category`: ownership passes to this catalog.
    public void addCategory(WidgetCatalogCategory category)
    {
        categories.add(category);
    }

    /// BORROW (return): element of `categories`, or null.
    public WidgetCatalogCategory getCategoryById(String id)
    {
        int index = findCategory(id);
        return index < 0 ? null : categories.get(index);
    }

    /// BORROW (return): element of `categories`, or null when there is none.
    public WidgetCatalogCategory getCurrentCategory()
    {
        return categories.isEmpty() ? null : categories.get(categoryIndex);
    }

    /**
    Shows the first page of a category
    @return false, and no change, when there is no such category
    */
    public boolean setCurrentCategory(String id)
    {
        int index = findCategory(id);
        if ( index < 0 ) {
            return false;
        }
        categoryIndex = index;
        page = 0;
        return true;
    }

    /**
    @return the page that is shown, from 0
    */
    public int getPage()
    {
        fitPage();
        return page;
    }

    /**
    @return pages of the current category, 1 at least
    */
    public int getPageCount()
    {
        int count = categories.isEmpty() ? 0 : getCurrentCategory().getItems().size();
        return Math.max(1, count/pageSize + (count % pageSize > 0 ? 1 : 0));
    }

    /**
    Goes some pages forward, or back with a negative number, until the first or
    the last one
    */
    public void turnPage(int count)
    {
        page += count;
        fitPage();
    }

    public List<WidgetCommand> getPageItems()
    {
        ArrayList<WidgetCommand> pageItems = new ArrayList<WidgetCommand>();
        if ( !categories.isEmpty() ) {
            List<WidgetCommand> items = getCurrentCategory().getItems();
            int first = getPage()*pageSize;
            for ( int i = first; i < items.size() && i - first < pageSize; i++ ) {
                pageItems.add(items.get(i));
            }
        }
        return pageItems;
    }

    /// BORROW (return): the chosen item, in any category, or null.
    public WidgetCommand getChosenItem()
    {
        for ( WidgetCatalogCategory category : categories ) {
            for ( WidgetCommand item : category.getItems() ) {
                if ( item.isActive() ) {
                    return item;
                }
            }
        }
        return null;
    }

    /**
    Chooses an item and shows its page
    @param id the one of the item, or null for none
    @return false, and no change, when there is no such item or it is disabled
    */
    public boolean chooseItem(String id)
    {
        if ( id == null ) {
            activateOnly(null);
            return true;
        }
        for ( int i = 0; i < categories.size(); i++ ) {
            List<WidgetCommand> items = categories.get(i).getItems();
            for ( int j = 0; j < items.size(); j++ ) {
                if ( id.equals(items.get(j).getId()) ) {
                    if ( !items.get(j).isEnabled() ) {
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

    private int findCategory(String id)
    {
        for ( int i = 0; i < categories.size(); i++ ) {
            if ( categories.get(i).getId().equals(id) ) {
                return i;
            }
        }
        return -1;
    }

    private void activateOnly(String id)
    {
        for ( WidgetCatalogCategory category : categories ) {
            for ( WidgetCommand item : category.getItems() ) {
                item.setActive(id != null && id.equals(item.getId()));
            }
        }
    }

    private void fitPage()
    {
        page = Math.max(0, Math.min(page, getPageCount() - 1));
    }
}
