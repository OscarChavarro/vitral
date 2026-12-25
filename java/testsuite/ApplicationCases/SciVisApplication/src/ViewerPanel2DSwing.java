import java.awt.Graphics;
import javax.swing.JPanel;

import vsdk.toolkit.media.image.Image;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.render.awt.AwtRGBImageUncompressedRenderer;

// Application classes
import scivis.Study;
import scivis.TimeTake;

public class ViewerPanel2DSwing extends ViewerPanel
{
    private Image image;
    private int pendingCycles = -1;

    public ViewerPanel2DSwing(SciVisApplication parent, PanelManager container)
    {
        super(parent, container);
        image = null;
        this.parent = parent;
    }

    private void cycleSlices(Graphics dc)
    {
        if ( parent.getStudy() == null ) {
            return;
        }
        parent.setCurrentSlice(0);
        parent.setCurrentTimeTake(0);

        //-----------------------------------------------------------------
        Image img = null;
        int i;
        TimeTake timeTake = parent.getStudy().getTimeTake(0);

        img = parent.getStudy().getSliceImageAt(parent.getCurrentTimeTake(), pendingCycles);
        AwtRGBImageUncompressedRenderer.draw(dc, (RGBImageUncompressed)img, 10, 10);
    }

    public void setCyclePending(boolean flag)
    {
        if ( flag == true ) {
            TimeTake timeTake = parent.getStudy().getTimeTake(0);
            pendingCycles = timeTake.getNumSlices() - 1;
        }
        else {
            pendingCycles = -1;
        }
    }

    public void setImage(Image img)
    {
        image = img;
    }

    public void paint(Graphics dc)
    {
        super.paint(dc);

        if ( pendingCycles >= 0 ) {
            cycleSlices(dc);
            pendingCycles--;
            repaint();
        }
        else {
            if ( image != null ) {
                AwtRGBImageUncompressedRenderer.draw(dc, (RGBImageUncompressed)image, 10, 10);
            }
        }
    }
}
