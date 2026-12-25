import { PresentationElement } from "../PresentationElement.js";
import type { Widget } from "./Widget.js";

export abstract class WidgetElement extends PresentationElement {
    /// BORROW: widget that holds this element, may be null; it outlives the element
    protected contextRef: Widget | null = null;
}
