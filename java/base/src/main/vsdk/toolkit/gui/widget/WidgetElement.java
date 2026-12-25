package vsdk.toolkit.gui.widget;

import vsdk.toolkit.gui.PresentationElement;

public abstract class WidgetElement extends PresentationElement {
        /// BORROW: widget that holds this element, may be null; it outlives the element.
        protected Widget contextRef;
}
