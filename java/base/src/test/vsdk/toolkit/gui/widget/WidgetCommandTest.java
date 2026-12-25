package vsdk.toolkit.gui.widget;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.media.image.RGBAImageUncompressed;
import vsdk.toolkit.media.image.RGBImageUncompressed;

import static org.assertj.core.api.Assertions.assertThat;

class WidgetCommandTest
{
    /// An opaque icon of the size given, of a dark red
    private static RGBAImageUncompressed icon(int xSize, int ySize)
    {
        RGBAImageUncompressed image = new RGBAImageUncompressed();
        image.init(xSize, ySize);
        for ( int y = 0; y < ySize; y++ ) {
            for ( int x = 0; x < xSize; x++ ) {
                image.putPixel(x, y, (byte)100, (byte)0, (byte)0, (byte)255);
            }
        }
        return image;
    }

    /// A mask whose pixel (x, y) is (30 x, 60 y, 90)
    private static RGBImageUncompressed mask(int xSize, int ySize)
    {
        RGBImageUncompressed image = new RGBImageUncompressed();
        image.init(xSize, ySize);
        for ( int y = 0; y < ySize; y++ ) {
            for ( int x = 0; x < xSize; x++ ) {
                image.putPixel(x, y, (byte)(30 * x), (byte)(60 * y), (byte)90);
            }
        }
        return image;
    }

    private static int alpha(RGBAImageUncompressed image, int x, int y)
    {
        return image.getPixel(x, y).getA() & 0xFF;
    }

    @Test
    void given_iconsAndMasks_when_applyingTheTransparencies_then_alphaIsTheGrayOfTheMask()
    {
        // 1. Arrange
        // The masks are smaller than the icons: the rest of the icon is kept
        WidgetCommand command = new WidgetCommand();
        command.setIcon(icon(3, 2));
        command.setIconTransparency(mask(2, 2));
        command.setSecondaryIcon(icon(2, 3));
        command.setSecondaryIconTransparency(mask(2, 1));

        // Action
        command.applyTransparency();
        command.applySecondTransparency();

        // Assert
        RGBAImageUncompressed first = command.getIcon();
        assertThat(alpha(first, 0, 0)).isEqualTo(30);
        assertThat(alpha(first, 1, 0)).isEqualTo(40);
        assertThat(alpha(first, 0, 1)).isEqualTo(50);
        assertThat(alpha(first, 1, 1)).isEqualTo(60);
        assertThat(alpha(first, 2, 1)).isEqualTo(255);
        assertThat(first.getPixel(1, 1).getR() & 0xFF).isEqualTo(100);
        RGBAImageUncompressed second = command.getSecondaryIcon();
        assertThat(alpha(second, 1, 0)).isEqualTo(40);
        assertThat(alpha(second, 1, 1)).isEqualTo(255);
    }

    @Test
    void given_commandWithoutIconsOrMasks_when_applyingTheTransparencies_then_doesNothing()
    {
        // 1. Arrange
        WidgetCommand withoutMasks = new WidgetCommand();
        withoutMasks.setIcon(icon(1, 1));
        withoutMasks.setSecondaryIcon(icon(1, 1));
        WidgetCommand withoutIcons = new WidgetCommand();
        withoutIcons.setIconTransparency(mask(1, 1));
        withoutIcons.setSecondaryIconTransparency(mask(1, 1));

        // Action
        withoutMasks.applyTransparency();
        withoutMasks.applySecondTransparency();
        withoutIcons.applyTransparency();
        withoutIcons.applySecondTransparency();

        // Assert
        assertThat(alpha(withoutMasks.getIcon(), 0, 0)).isEqualTo(255);
        assertThat(alpha(withoutMasks.getSecondaryIcon(), 0, 0)).isEqualTo(255);
        assertThat(withoutIcons.getIcon()).isNull();
        assertThat(withoutIcons.getSecondaryIcon()).isNull();
    }

    @Test
    void given_texts_when_settingThem_then_areKeptAndTheHelpGrows()
    {
        // 1. Arrange
        WidgetCommand command = new WidgetCommand();

        // Action
        command.setId("IDC_OPEN");
        command.setName("Open");
        command.setBrief("Opens a scene");
        command.appendToHelp("<b>Open</b>");
        command.appendToHelp(" a file");

        // Assert
        assertThat(command.getId()).isEqualTo("IDC_OPEN");
        assertThat(command.getName()).isEqualTo("Open");
        assertThat(command.getBriefDescription()).isEqualTo("Opens a scene");
        assertThat(command.getHelp()).isEqualTo("<b>Open</b> a file");

        // Action
        command.setHelp("Replaced");

        // Assert
        assertThat(command.getHelp()).isEqualTo("Replaced");
    }

    @Test
    void given_commandsWithAndWithoutIcon_when_printingThem_then_describeTheIcon()
    {
        // 1. Arrange
        WidgetCommand command = new WidgetCommand();
        command.setId("IDC_OPEN");
        command.setName("Open");
        command.setBrief("Opens a scene");

        // Action
        String withoutIcon = command.toString();
        command.setIcon(icon(16, 8));
        String withIcon = command.toString();

        // Assert
        assertThat(withoutIcon).isEqualTo(
            "  - Command [IDC_OPEN]:\n" +
            "    . Name: Open\n" +
            "    . Brief description: Opens a scene\n" +
            "    . No icon image\n");
        assertThat(withIcon).endsWith("    . Icon image of size (16, 8)\n");
    }
}
