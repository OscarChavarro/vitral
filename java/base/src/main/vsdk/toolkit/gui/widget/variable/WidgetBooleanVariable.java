package vsdk.toolkit.gui.widget.variable;

import vsdk.toolkit.media.image.Image;

public class WidgetBooleanVariable extends WidgetVariable {

    /// BORROW: image of the caller, may be null; must outlive this variable.
    private Image imageForTrueStateRef;
    /// BORROW: image of the caller, may be null; must outlive this variable.
    private Image imageForFalseStateRef;
    private int style;

    public WidgetBooleanVariable() {
        this.validRange = "false, true";
        imageForTrueStateRef = null;
        imageForFalseStateRef = null;
    }

    @Override
    public String getType() {
        return "Boolean";
    }

    @Override
    public String getValidRange() {
        return validRange;
    }
    //New Oscar August 13/2014
     /// BORROW (return): attribute `imageForTrueStateRef`.
     public Image getImageForTrueState() {
        return imageForTrueStateRef;
    }

    /// BORROW (return): attribute `imageForFalseStateRef`.
    public Image getImageForFalseState() {
        return imageForFalseStateRef;
    }

    @Override
    public void setValidRange(String vr) {
        throw new UnsupportedOperationException("Not supported yet.");
    }

    //New Oscar August 13/2014
    /// BORROW: `imageForTrueStateRef`: kept in attribute `imageForTrueStateRef` (see its owner).
    public void setImageForTrueState(Image imageForTrueStateRef) {
        this.imageForTrueStateRef = imageForTrueStateRef;
    }

    /// BORROW: `imageForFalseStateRef`: kept in attribute `imageForFalseStateRef` (see its owner).
    public void setImageForFalseState(Image imageForFalseStateRef) {
        this.imageForFalseStateRef = imageForFalseStateRef;
    }

}
