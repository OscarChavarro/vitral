package vsdk.toolkit.gui.widget;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.media.image.RGBAImageUncompressed;
import vsdk.toolkit.media.image.RGBPixel;
import vsdk.toolkit.media.image.RGBAPixel;

/**
This class plays a role of leaf on an n-ary tree in the composite design
pattern.
*/
public class WidgetCommand extends WidgetElement {
    private String id;
    private String name;
    private String briefDescription;
    private String help; // Could contain HTML tags
    /// OWN: part of this object; released with it, or in `WidgetCommand.setIcon`.
    private RGBAImageUncompressed icon;
    /// OWN: part of this object; released with it, or in `WidgetCommand.setIconTransparency`.
    private RGBImageUncompressed iconTransparency;
    /// OWN: part of this object; released with it, or in `WidgetCommand.setSecondaryIcon`.
    private RGBAImageUncompressed secondaryIcon;
    /// OWN: part of this object; released with it, or in
    /// `WidgetCommand.setSecondaryIconTransparency`.
    private RGBImageUncompressed secondaryIconTransparency;
    // Outline of a drawn icon, as the data of an SVG path in a square of 24 units
    private String iconOutline;
    // Keys that execute it, as "Ctrl+Z"
    private String shortcut;
    private boolean active;
    private String disabledReason;

    public WidgetCommand()
    {
        id = null;
        name = null;
        briefDescription = null;
        help = null;
        icon = null;
        iconTransparency = null;
        secondaryIcon = null;
        secondaryIconTransparency = null;
        iconOutline = null;
        shortcut = null;
        active = false;
        disabledReason = null;
    }

    /**

    @return
    */
    public String getId()
    {
        return id;
    }

    /**

    @return
    */
    public String getName()
    {
        return name;
    }

    /**

    @return
    */
    public String getBriefDescription()
    {
        return briefDescription;
    }

    /**

    @return
    */
    public String getHelp()
    {
        return help;
    }

    public String getIconOutline()
    {
        return iconOutline;
    }

    public void setIconOutline(String outline)
    {
        iconOutline = outline;
    }

    public String getShortcut()
    {
        return shortcut;
    }

    public void setShortcut(String keys)
    {
        shortcut = keys;
    }

    /**
    @return whether it is the one in use, as the tool of an editor
    */
    public boolean isActive()
    {
        return active;
    }

    public void setActive(boolean flag)
    {
        active = flag;
    }

    public boolean isEnabled()
    {
        return disabledReason == null;
    }

    /**
    @return why it can not be executed now, or null when it can
    */
    public String getDisabledReason()
    {
        return disabledReason;
    }

    public void setDisabledReason(String reason)
    {
        disabledReason = reason;
    }

    /**

    @return
    */
    /// BORROW (return): attribute `icon`.
    public RGBAImageUncompressed getIcon()
    {
        return icon;
    }

    /**

    @return
    */
    /// BORROW (return): attribute `iconTransparency`.
    public RGBImageUncompressed getIconTransparency()
    {
        return iconTransparency;
    }

    /**
    Takes the alpha of the icon from the gray level of its transparency
    image, in the area of both.
    */
    public void applyTransparency()
    {
        if ( icon == null || iconTransparency == null ) {
            return;
        }
        applyMask(icon, iconTransparency);
    }

    /**
    Same as `applyTransparency`, for the secondary icon.
    */
    public void applySecondTransparency()
    {
        if ( secondaryIcon == null || secondaryIconTransparency == null ) {
            return;
        }
        applyMask(secondaryIcon, secondaryIconTransparency);
    }

    /// BORROW: `imageRef`, `maskRef`: valid during the call.
    private static void applyMask(RGBAImageUncompressed imageRef,
                                  RGBImageUncompressed maskRef)
    {
        int xlimit = Math.min(imageRef.getXSize(), maskRef.getXSize());
        int ylimit = Math.min(imageRef.getYSize(), maskRef.getYSize());

        for ( int y = 0; y < ylimit; y++ ) {
            for ( int x = 0; x < xlimit; x++ ) {
                RGBPixel in = maskRef.getPixel(x, y);
                int gray = (VSDK.signedByte2unsignedInteger(in.getR()) +
                            VSDK.signedByte2unsignedInteger(in.getG()) +
                            VSDK.signedByte2unsignedInteger(in.getB())) / 3;
                RGBAPixel out = imageRef.getPixel(x, y);
                out.setA(VSDK.unsigned8BitInteger2signedByte(gray));
                imageRef.putPixel(x, y, out);
            }
        }
    }

    /**

    @param i
    */
    public void setId(String i)
    {
        id = i;
    }

    /**

    @param n
    */
    public void setName(String n)
    {
        name = n;
    }

    /**

    @param b
    */
    public void setBrief(String b)
    {
        briefDescription = b;
    }

    /**

    @param h
    */
    public void setHelp(String h)
    {
        help = h;
    }

    /**

    @param h
    */
    public void appendToHelp(String h)
    {
        if ( help != null ) {
            help = help + h;
        }
        else {
            help = h;
        }
    }

    /**

    @param i
    */
    /// OWN: `i`: ownership passes to this command; released when it is replaced, or with it.
    public void setIcon(RGBAImageUncompressed i)
    {
        icon = i;
    }

    /**

    @param i
    */
    /// OWN: `i`: ownership passes to this command; released when it is replaced, or with it.
    public void setIconTransparency(RGBImageUncompressed i)
    {
        iconTransparency = i;
    }

    /**

    @return
    */
    @Override
    public String toString()
    {
        String msg =  "  - Command [" + id + "]:\n";
        msg = msg + "    . Name: " + name + "\n";
        msg = msg + "    . Brief description: " + briefDescription + "\n";
        if ( icon == null ) {
            msg = msg + "    . No icon image\n";
        }
        else {
            msg = msg + "    . Icon image of size (" + icon.getXSize() +
                ", " + icon.getYSize() + ")\n";
        }
        return msg;
    }

    /**
    @return the secondaryIcon
    */
    /// BORROW (return): attribute `secondaryIcon`.
    public RGBAImageUncompressed getSecondaryIcon()
    {
        return secondaryIcon;
    }

    /**
    @param secondaryIcon the secondaryIcon to set
    */
    /// OWN: `secondaryIcon`: ownership passes to this command; released when it is replaced, or
    /// with it.
    public void setSecondaryIcon(RGBAImageUncompressed secondaryIcon)
    {
        this.secondaryIcon = secondaryIcon;
    }

    /**
    @return the secondaryIconTransparency
    */
    /// BORROW (return): attribute `secondaryIconTransparency`.
    public RGBImageUncompressed getSecondaryIconTransparency()
    {
        return secondaryIconTransparency;
    }

    /**
    @param secondaryIconTransparency the secondaryIconTransparency to set
    */
    /// OWN: `secondaryIconTransparency`: ownership passes to this command; released when it is
    /// replaced, or with it.
    public void setSecondaryIconTransparency(RGBImageUncompressed secondaryIconTransparency)
    {
        this.secondaryIconTransparency = secondaryIconTransparency;
    }

}
