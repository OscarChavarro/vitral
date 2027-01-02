#ifndef __WIDGET_COMMAND__
#define __WIDGET_COMMAND__

#include "vsdk/toolkit/gui/widget/WidgetElement.h"

class RGBAImageUncompressed;
class RGBImageUncompressed;

/**
This class plays a role of leaf on an n-ary tree in the composite design
pattern. A command owns its icon images.
*/
class WidgetCommand : public WidgetElement {
private:
    java::String id;
    java::String name;
    java::String briefDescription;
    java::String help; // Could contain HTML tags
    /// OWN: deleted in `WidgetCommand::setIcon`, `WidgetCommand::~WidgetCommand`.
    RGBAImageUncompressed* icon;
    /// OWN: deleted in `WidgetCommand::setIconTransparency`, `WidgetCommand::~WidgetCommand`.
    RGBImageUncompressed* iconTransparency;
    /// OWN: deleted in `WidgetCommand::setSecondaryIcon`, `WidgetCommand::~WidgetCommand`.
    RGBAImageUncompressed* secondaryIcon;
    /// OWN: deleted in `WidgetCommand::setSecondaryIconTransparency`,
    /// `WidgetCommand::~WidgetCommand`.
    RGBImageUncompressed* secondaryIconTransparency;
    // Outline of a drawn icon, as the data of an SVG path in a square of 24 units
    java::String iconOutline;
    // Keys that execute it, as "Ctrl+Z"
    java::String shortcut;
    bool active;
    java::String disabledReason;

    /// BORROW: `targetRef`, `maskRef`: valid during the call; never deleted here.
    static void applyTransparency(RGBAImageUncompressed* targetRef,
                                  RGBImageUncompressed* maskRef);

    WidgetCommand(const WidgetCommand& other);
    WidgetCommand& operator=(const WidgetCommand& other);

public:
    WidgetCommand();
    virtual ~WidgetCommand();

    const java::String& getId() const;
    const java::String& getName() const;
    const java::String& getBriefDescription() const;
    const java::String& getHelp() const;
    // The outline, the shortcut and the reason are empty where Java has null
    const java::String& getIconOutline() const;
    void setIconOutline(const java::String& outline);
    const java::String& getShortcut() const;
    void setShortcut(const java::String& keys);

    /**
    @return whether it is the one in use, as the tool of an editor
    */
    bool isActive() const;
    void setActive(bool flag);
    bool isEnabled() const;

    /**
    @return why it can not be executed now, or empty when it can
    */
    const java::String& getDisabledReason() const;
    void setDisabledReason(const java::String& reason);
    /// BORROW (return): attribute `icon`; never deleted by the caller.
    RGBAImageUncompressed* getIcon() const;
    /// BORROW (return): attribute `iconTransparency`; never deleted by the caller.
    RGBImageUncompressed* getIconTransparency() const;
    void applyTransparency();
    void applySecondTransparency();
    void setId(const java::String& i);
    void setName(const java::String& n);
    void setBrief(const java::String& b);
    void setHelp(const java::String& h);
    void appendToHelp(const java::String& h);
    /// OWN: `i`: ownership passes to this command; deleted when replaced or in the destructor.
    void setIcon(RGBAImageUncompressed* i);
    /// OWN: `i`: ownership passes to this command; deleted when replaced or in the destructor.
    void setIconTransparency(RGBImageUncompressed* i);
    virtual java::String toString() const override;
    /// BORROW (return): attribute `secondaryIcon`; never deleted by the caller.
    RGBAImageUncompressed* getSecondaryIcon() const;
    /// OWN: `secondaryIcon`: ownership passes to this command; deleted when replaced or in the
    /// destructor.
    void setSecondaryIcon(RGBAImageUncompressed* secondaryIcon);
    /// BORROW (return): attribute `secondaryIconTransparency`; never deleted by the caller.
    RGBImageUncompressed* getSecondaryIconTransparency() const;
    /// OWN: `secondaryIconTransparency`: ownership passes to this command; deleted when replaced or
    /// in the destructor.
    void setSecondaryIconTransparency(
        RGBImageUncompressed* secondaryIconTransparency);
};

#endif
