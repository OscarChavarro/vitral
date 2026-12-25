#ifndef __WIDGET_BUTTON_GROUP__
#define __WIDGET_BUTTON_GROUP__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/gui/widget/WidgetElement.h"

class WidgetCommand;

/**
Group of buttons, referencing commands owned by the `Widget` context.
*/
class WidgetButtonGroup : public WidgetElement {
private:
    /// BORROW: commands of the `Widget` context; deleted in `Widget::~Widget`; never deleted here.
    java::ArrayList<WidgetCommand*> commands;
    java::String name;

    bool showText;
    bool showIcons;
    bool showTitle;
    int direction;

public:
    static const int HORIZONTAL = 1;
    static const int VERTICAL = 2;

    /// BORROW: `parentRef`: kept in attribute `contextRef` (see its owner); never deleted here.
    explicit WidgetButtonGroup(Widget* parentRef);
    virtual ~WidgetButtonGroup() {}

    void setShowText(bool f);
    void setShowIcons(bool f);
    void setTitle(bool f);
    void setDirection(int d);
    int getDirection() const;
    bool isShowTextSet() const;
    bool isShowIconsSet() const;
    bool isShowTitleSet() const;
    java::ArrayList<WidgetCommand*>& getCommands();
    void setName(const java::String& n);
    const java::String& getName() const;
    void addCommandByName(const java::String& commandName);
    virtual java::String toString() const override;
};

#endif
