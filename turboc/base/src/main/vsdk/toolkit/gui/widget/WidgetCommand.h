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
    String id;
    String name;
    String briefDescription;
    String help; // Could contain HTML tags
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
    String iconOutline;
    // Keys that execute it, as "Ctrl+Z"
    String shortcut;
    BOOLEAN active;
    String disabledReason;

    /// BORROW: `targetRef`, `maskRef`: valid during the call; never deleted here.
    static void applyTransparency(RGBAImageUncompressed* targetRef,
                                  RGBImageUncompressed* maskRef);

    WidgetCommand(const WidgetCommand& other);
    WidgetCommand& operator=(const WidgetCommand& other);

public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    WidgetCommand();
    virtual ~WidgetCommand();

    const String& getId() const;
    const String& getName() const;
    const String& getBriefDescription() const;
    const String& getHelp() const;
    // The outline, the shortcut and the reason are empty where Java has null
    const String& getIconOutline() const;
    void setIconOutline(const String& outline);
    const String& getShortcut() const;
    void setShortcut(const String& keys);

    /**
    @return whether it is the one in use, as the tool of an editor
    */
    BOOLEAN isActive() const;
    void setActive(BOOLEAN flag);
    BOOLEAN isEnabled() const;

    /**
    @return why it can not be executed now, or empty when it can
    */
    const String& getDisabledReason() const;
    void setDisabledReason(const String& reason);
    /// BORROW (return): attribute `icon`; never deleted by the caller.
    RGBAImageUncompressed* getIcon() const;
    /// BORROW (return): attribute `iconTransparency`; never deleted by the caller.
    RGBImageUncompressed* getIconTransparency() const;
    void applyTransparency();
    void applySecondTransparency();
    void setId(const String& i);
    void setName(const String& n);
    void setBrief(const String& b);
    void setHelp(const String& h);
    void appendToHelp(const String& h);
    /// OWN: `i`: ownership passes to this command; deleted when replaced or in the destructor.
    void setIcon(RGBAImageUncompressed* i);
    /// OWN: `i`: ownership passes to this command; deleted when replaced or in the destructor.
    void setIconTransparency(RGBImageUncompressed* i);
    virtual String toString() const;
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
