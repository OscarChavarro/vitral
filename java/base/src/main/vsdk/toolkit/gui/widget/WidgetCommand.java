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
    private RGBAImageUncompressed icon;
    private RGBImageUncompressed iconTransparency;
    private RGBAImageUncompressed secondaryIcon;
    private RGBImageUncompressed secondaryIconTransparency;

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

    /**

    @return
    */
    public RGBAImageUncompressed getIcon()
    {
        return icon;
    }

    /**

    @return
    */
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

    private static void applyMask(RGBAImageUncompressed image,
                                  RGBImageUncompressed mask)
    {
        int xlimit = Math.min(image.getXSize(), mask.getXSize());
        int ylimit = Math.min(image.getYSize(), mask.getYSize());

        for ( int y = 0; y < ylimit; y++ ) {
            for ( int x = 0; x < xlimit; x++ ) {
                RGBPixel in = mask.getPixel(x, y);
                int gray = (VSDK.signedByte2unsignedInteger(in.r) +
                            VSDK.signedByte2unsignedInteger(in.g) +
                            VSDK.signedByte2unsignedInteger(in.b)) / 3;
                RGBAPixel out = image.getPixel(x, y);
                out.a = VSDK.unsigned8BitInteger2signedByte(gray);
                image.putPixel(x, y, out);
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
    public void setIcon(RGBAImageUncompressed i)
    {
        icon = i;
    }

    /**

    @param i
    */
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
    public RGBAImageUncompressed getSecondaryIcon()
    {
        return secondaryIcon;
    }

    /**
    @param secondaryIcon the secondaryIcon to set
    */
    public void setSecondaryIcon(RGBAImageUncompressed secondaryIcon)
    {
        this.secondaryIcon = secondaryIcon;
    }

    /**
    @return the secondaryIconTransparency
    */
    public RGBImageUncompressed getSecondaryIconTransparency()
    {
        return secondaryIconTransparency;
    }

    /**
    @param secondaryIconTransparency the secondaryIconTransparency to set
    */
    public void setSecondaryIconTransparency(RGBImageUncompressed secondaryIconTransparency)
    {
        this.secondaryIconTransparency = secondaryIconTransparency;
    }

}
