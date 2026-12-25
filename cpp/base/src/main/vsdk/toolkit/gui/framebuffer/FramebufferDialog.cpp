#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/gui/framebuffer/Framebuffer.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferButton.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferDialog.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferEvent.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferInput.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferLabel.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferPainter.h"

// Stretchable controls keep room for this many text lines when the surface is small.
static constexpr int MINIMUM_STRETCHED_LINES = 3;

FramebufferDialog::FramebufferDialog(const java::String &text)
    : title(text), defaultButtonRef(nullptr), cancelButtonRef(nullptr), focusRef(nullptr), grabRef(nullptr), surfaceRef(nullptr),
      theme(FramebufferTheme::monochrome()), listenerRef(nullptr), minimumColumns(0), minimumLines(0), left(0), top(0),
      width(0), height(0), buttonsY(0), running(false), resultRef(nullptr) {}

FramebufferDialog::~FramebufferDialog() {
    for (long controlIndex = 0; controlIndex < controls.size(); controlIndex++) {
        /// OWN: element of `controls`; deleted here.
        FramebufferControl *control = controls.get(controlIndex);
        delete control;
    }
    for (long buttonIndex = 0; buttonIndex < buttons.size(); buttonIndex++) {
        /// OWN: element of `buttons`; deleted here.
        FramebufferButton *button = buttons.get(buttonIndex);
        delete button;
    }
}

FramebufferControl *
FramebufferDialog::add(FramebufferControl *control) {
    if (control) {
        controls.add(control);
    }
    return control;
}

FramebufferButton *
FramebufferDialog::addButton(FramebufferButton *button, bool isDefault, bool isCancel) {
    if (!button) {
        return nullptr;
    }
    buttons.add(button);
    if (isDefault) {
        if (defaultButtonRef) {
            defaultButtonRef->setDefault(false);
        }
        defaultButtonRef = button;
        button->setDefault(true);
    }
    if (isCancel) {
        cancelButtonRef = button;
    }
    return button;
}

void
FramebufferDialog::setFocus(FramebufferControl *controlRef) {
    /// BORROW: `focusRef`; valid in this function; never deleted here.
    FramebufferControl *oldRef = focusRef;
    focusRef = controlRef;
    if (running && oldRef != controlRef) {
        if (oldRef) {
            drawControl(oldRef);
        }
        if (controlRef) {
            drawControl(controlRef);
        }
    }
}

void
FramebufferDialog::setMinimumSize(int columns, int lines) {
    minimumColumns = columns;
    minimumLines = lines;
}

int
FramebufferDialog::margin() const {
    return surfaceRef->fontWidth();
}

int
FramebufferDialog::spacing() const {
    return surfaceRef->fontHeight() / 2;
}

bool
FramebufferDialog::isButton(const FramebufferControl *controlRef) const {
    for (long buttonIndex = 0; buttonIndex < buttons.size(); buttonIndex++) {
        /// BORROW: element of `buttons`; valid in this function; never deleted here.
        const FramebufferButton *buttonRef = buttons.get(buttonIndex);
        if (buttonRef == controlRef) {
            return true;
        }
    }
    return false;
}

void
FramebufferDialog::layout() {
    int m = margin();
    int s = spacing();
    // The decoration around the client area, as the frame lays it out.
    frame.layout(*surfaceRef, theme, 0, 0, 1000, 1000);
    int decorationLeft = frame.clientX();
    int decorationTop = frame.clientY();
    int decorationWidth = 1000 - frame.clientWidth();
    int decorationHeight = 1000 - frame.clientHeight();

    int contentWidth = minimumColumns * surfaceRef->fontWidth();
    int bodyHeight = 0;
    int stretchable = 0;
    for (long controlIndex = 0; controlIndex < controls.size(); controlIndex++) {
        /// BORROW: element of `controls`; valid in this function; never deleted here.
        FramebufferControl *controlRef = controls.get(controlIndex);
        int w = controlRef->preferredWidth(*surfaceRef);
        contentWidth = w > contentWidth ? w : contentWidth;
        bodyHeight += controlRef->preferredHeight(*surfaceRef);
        stretchable += controlRef->isStretchable() ? 1 : 0;
    }
    bodyHeight += (controls.size() == 0) ? 0 : s * ((int)controls.size() - 1);
    int buttonWidth = 0;
    int buttonHeight = 0;
    for (long buttonIndex = 0; buttonIndex < buttons.size(); buttonIndex++) {
        /// BORROW: element of `buttons`; valid in this function; never deleted here.
        FramebufferButton *buttonRef = buttons.get(buttonIndex);
        int w = buttonRef->preferredWidth(*surfaceRef);
        int h = buttonRef->preferredHeight(*surfaceRef);
        buttonWidth = w > buttonWidth ? w : buttonWidth;
        buttonHeight = h > buttonHeight ? h : buttonHeight;
    }
    int count = (int)buttons.size();
    int gap = 2 * m;
    int rowWidth = count * buttonWidth + (count > 0 ? (count - 1) * gap : 0);
    contentWidth = rowWidth > contentWidth ? rowWidth : contentWidth;
    int buttonsHeight = count > 0 ? 2 * s + 2 + buttonHeight : 0;

    int maximumWidth = surfaceRef->width() - decorationWidth - 2 * m - 2 * surfaceRef->fontWidth();
    int maximumHeight = surfaceRef->height() - decorationHeight - 2 * m - surfaceRef->fontHeight();
    contentWidth = contentWidth > maximumWidth ? maximumWidth : contentWidth;
    contentWidth = contentWidth < 1 ? 1 : contentWidth;
    if (count > 0 && rowWidth > contentWidth) {
        gap = m;
        buttonWidth = (contentWidth - (count - 1) * gap) / count;
        rowWidth = count * buttonWidth + (count - 1) * gap;
    }

    // The room the stretchable controls gain (up to the minimum size) or lose (down to the surface's height).
    int extra = 0;
    int wanted = minimumLines * surfaceRef->fontHeight() - bodyHeight - buttonsHeight;
    if (stretchable > 0 && wanted > 0) {
        extra = wanted;
    }
    int overflow = bodyHeight + extra + buttonsHeight - maximumHeight;
    if (overflow > 0) {
        extra -= overflow;
    }
    int contentHeight = bodyHeight + extra + buttonsHeight;

    width = contentWidth + 2 * m + decorationWidth;
    height = contentHeight + 2 * m + decorationHeight;
    left = (surfaceRef->width() - width) / 2;
    top = (surfaceRef->height() - height) / 2;
    left = left < 0 ? 0 : left;
    top = top < 0 ? 0 : top;
    frame.layout(*surfaceRef, theme, left, top, width, height);

    int cx = left + decorationLeft + m;
    int cy = top + decorationTop + m;
    int remaining = extra;
    int stretched = 0;
    for (long controlIndex = 0; controlIndex < controls.size(); controlIndex++) {
        /// BORROW: element of `controls`; valid in this function; never deleted here.
        FramebufferControl *controlRef = controls.get(controlIndex);
        int h = controlRef->preferredHeight(*surfaceRef);
        if (controlRef->isStretchable() && stretchable > 0) {
            stretched++;
            int share = stretched == stretchable ? remaining : extra / stretchable;
            remaining -= share;
            h += share;
            int least = MINIMUM_STRETCHED_LINES * surfaceRef->fontHeight();
            h = h < least ? least : h;
        }
        controlRef->place(cx, cy, contentWidth, h);
        cy += h + s;
    }
    buttonsY = top + decorationTop + m + contentHeight - buttonHeight;
    int bx = cx + (contentWidth - rowWidth) / 2;
    for (long buttonIndex = 0; buttonIndex < buttons.size(); buttonIndex++) {
        /// BORROW: element of `buttons`; valid in this function; never deleted here.
        FramebufferButton *buttonRef = buttons.get(buttonIndex);
        buttonRef->place(bx, buttonsY, buttonWidth, buttonHeight);
        bx += buttonWidth + gap;
    }
}

void
FramebufferDialog::drawControl(FramebufferControl *controlRef) {
    if (!surfaceRef || !controlRef) {
        return;
    }
    surfaceRef->beginDrawing();
    controlRef->draw(*surfaceRef, theme, controlRef == focusRef);
    surfaceRef->endDrawing();
}

void
FramebufferDialog::drawAll() {
    FramebufferPainter painter(*surfaceRef, theme);
    surfaceRef->beginDrawing();
    frame.draw(*surfaceRef, theme, title.c_str(), true);
    surfaceRef->fillRectangle(frame.clientX(), frame.clientY(), frame.clientWidth(), frame.clientHeight(), theme.getFace());
    if (buttons.size() > 0) {
        int m = margin();
        painter.separator(frame.clientX() + m / 2, buttonsY - spacing() - 2, frame.clientWidth() - m);
    }
    for (long controlIndex = 0; controlIndex < controls.size(); controlIndex++) {
        /// BORROW: element of `controls`; valid in this function; never deleted here.
        FramebufferControl *controlRef = controls.get(controlIndex);
        controlRef->draw(*surfaceRef, theme, controlRef == focusRef);
    }
    for (long buttonIndex = 0; buttonIndex < buttons.size(); buttonIndex++) {
        /// BORROW: element of `buttons`; valid in this function; never deleted here.
        FramebufferButton *buttonRef = buttons.get(buttonIndex);
        buttonRef->draw(*surfaceRef, theme, buttonRef == focusRef);
    }
    surfaceRef->endDrawing();
}

void
FramebufferDialog::show() {
    surfaceRef->beginDrawing();
    layout();
    saved.capture(*surfaceRef, left, top, width, height);
    drawAll();
    surfaceRef->endDrawing();
}

void
FramebufferDialog::refreshBehind() {
    if (!running) {
        return;
    }
    surfaceRef->beginDrawing();
    saved.discard();
    if (listenerRef) {
        listenerRef->redrawBehind();
    }
    show();
    surfaceRef->endDrawing();
}

void
FramebufferDialog::redraw(FramebufferControl *controlRef) {
    if (running) {
        drawControl(controlRef);
    }
}

void
FramebufferDialog::close(FramebufferButton *buttonRef) {
    resultRef = buttonRef;
    running = false;
}

void
FramebufferDialog::focusable(java::ArrayList<FramebufferControl *> &out) const {
    for (long controlIndex = 0; controlIndex < controls.size(); controlIndex++) {
        /// BORROW: element of `controls`; valid in this function; never deleted here.
        FramebufferControl *controlRef = controls.get(controlIndex);
        if (controlRef->isFocusable()) {
            out.add(controlRef);
        }
    }
    for (long buttonIndex = 0; buttonIndex < buttons.size(); buttonIndex++) {
        /// BORROW: element of `buttons`; valid in this function; never deleted here.
        FramebufferButton *buttonRef = buttons.get(buttonIndex);
        out.add(buttonRef);
    }
}

void
FramebufferDialog::moveFocus(int direction) {
    java::ArrayList<FramebufferControl *> order;
    focusable(order);
    if (order.size() == 0) {
        return;
    }
    int index = -1;
    for (int i = 0; i < (int)order.size(); i++) {
        if (order.get(i) == focusRef) {
            index = i;
        }
    }
    int count = (int)order.size();
    index = index < 0 ? 0 : ((index + direction) % count + count) % count;
    setFocus(order.get(index));
}

FramebufferControl *
FramebufferDialog::controlAt(int px, int py) const {
    for (long controlIndex = 0; controlIndex < controls.size(); controlIndex++) {
        /// BORROW: element of `controls`; valid in this function; never deleted here.
        FramebufferControl *controlRef = controls.get(controlIndex);
        if (controlRef->contains(px, py)) {
            return controlRef;
        }
    }
    for (long buttonIndex = 0; buttonIndex < buttons.size(); buttonIndex++) {
        /// BORROW: element of `buttons`; valid in this function; never deleted here.
        FramebufferButton *buttonRef = buttons.get(buttonIndex);
        if (buttonRef->contains(px, py)) {
            return buttonRef;
        }
    }
    return nullptr;
}

void
FramebufferDialog::respond(FramebufferControl *controlRef, FramebufferResponse response) {
    if (response == FramebufferResponse::Ignored || response == FramebufferResponse::Consumed) {
        return;
    }
    if (listenerRef && listenerRef->controlResponded(*this, controlRef, response)) {
        return;
    }
    if (response != FramebufferResponse::Activated) {
        return;
    }
    if (isButton(controlRef)) {
        close(static_cast<FramebufferButton *>(controlRef));
    } else if (defaultButtonRef) {
        close(defaultButtonRef);
    }
}

void
FramebufferDialog::handle(const FramebufferEvent &event) {
    switch (event.getType()) {
    case FramebufferEvent::Type::Resized:
        refreshBehind();
        return;
    case FramebufferEvent::Type::KeyPressed: {
        int key = event.getKey().getKeycode();
        if (key == KeyEvent::KEY_TAB) {
            moveFocus(event.getKey().getModifierMask() & KeyEvent::MASK_SHIFT ? -1 : 1);
            return;
        }
        if (key == KeyEvent::KEY_ESC) {
            close(cancelButtonRef);
            return;
        }
        FramebufferResponse response = focusRef ? focusRef->keyPressed(event.getKey()) : FramebufferResponse::Ignored;
        if (response != FramebufferResponse::Ignored) {
            drawControl(focusRef);
            respond(focusRef, response);
        } else if ((key == KeyEvent::KEY_ENTER || key == KeyEvent::KEY_NUMENTER) && defaultButtonRef) {
            respond(defaultButtonRef, FramebufferResponse::Activated);
        }
        return;
    }
    case FramebufferEvent::Type::MousePressed: {
        /// BORROW: result of `FramebufferDialog::controlAt`; valid in this function; never deleted
        /// here.
        FramebufferControl *controlRef = controlAt(event.getMouse().getX(), event.getMouse().getY());
        if (!controlRef) {
            return;
        }
        if (controlRef->isFocusable()) {
            setFocus(controlRef);
        }
        grabRef = controlRef;
        FramebufferResponse response = controlRef->mouseEvent(event);
        drawControl(controlRef);
        respond(controlRef, response);
        return;
    }
    case FramebufferEvent::Type::MouseMoved:
    case FramebufferEvent::Type::MouseReleased: {
        /// BORROW: `grabRef`; valid in this function; never deleted here.
        FramebufferControl *controlRef = grabRef;
        if (event.getType() == FramebufferEvent::Type::MouseReleased) {
            grabRef = nullptr;
        }
        if (!controlRef) {
            return;
        }
        FramebufferResponse response = controlRef->mouseEvent(event);
        if (response != FramebufferResponse::Ignored) {
            drawControl(controlRef);
        }
        respond(controlRef, response);
        return;
    }
    case FramebufferEvent::Type::MouseWheel: {
        /// BORROW: result of `FramebufferDialog::controlAt`; valid in this function; never deleted
        /// here.
        FramebufferControl *controlRef = controlAt(event.getMouse().getX(), event.getMouse().getY());
        if (controlRef && controlRef->mouseEvent(event) != FramebufferResponse::Ignored) {
            drawControl(controlRef);
        }
        return;
    }
    default:
        return;
    }
}

FramebufferButton *
FramebufferDialog::run(Framebuffer &target, FramebufferInput &input, const FramebufferTheme &style,
                       FramebufferDialogListener *ownerRef) {
    surfaceRef = &target;
    theme = style;
    listenerRef = ownerRef;
    resultRef = nullptr;
    grabRef = nullptr;
    if (!focusRef) {
        java::ArrayList<FramebufferControl *> order;
        focusable(order);
        focusRef = defaultButtonRef;
        for (long controlIndex = 0; controlIndex < order.size(); controlIndex++) {
            /// BORROW: element of `order`; valid in this function; never deleted here.
            FramebufferControl *controlRef = order.get(controlIndex);
            if (!isButton(controlRef)) {
                focusRef = controlRef;
                break;
            }
        }
        if (!focusRef && order.size() > 0) {
            focusRef = order.get(0);
        }
    }
    running = true;
    show();
    FramebufferEvent event;
    while (running) {
        if (!input.waitEvent(event)) {
            resultRef = nullptr;
            running = false;
            break;
        }
        handle(event);
    }
    surfaceRef->beginDrawing();
    saved.restore();
    surfaceRef->endDrawing();
    return resultRef;
}

bool
FramebufferDialog::message(Framebuffer &surface, FramebufferInput &input, const FramebufferTheme &theme,
                           FramebufferDialogListener *listenerRef, const java::String &title, const java::String &text,
                           const java::String &button) {
    FramebufferDialog dialog(title);
    dialog.setMinimumSize(30, 0);
    dialog.add(new FramebufferLabel(text));
    /// BORROW: result of `FramebufferDialog::addButton`; valid in this function; never deleted
    /// here.
    FramebufferButton *okRef = dialog.addButton(new FramebufferButton(button, java::String("ok")), true, true);
    return dialog.run(surface, input, theme, listenerRef) == okRef;
}
