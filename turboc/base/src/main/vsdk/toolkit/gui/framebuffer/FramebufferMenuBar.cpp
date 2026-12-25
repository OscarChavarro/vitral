#include <stddef.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/gui/MouseEvent.h"
#include "vsdk/toolkit/gui/framebuffer/Framebuffer.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferEvent.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferMenuBar.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferPainter.h"
#include "vsdk/toolkit/gui/widget/WidgetMenu.h"
#include "vsdk/toolkit/gui/widget/WidgetMenuItem.h"

enum { BAR_LEVEL = -1, NO_LEVEL = -2 };

FramebufferMenuBar::FramebufferMenuBar()
    : surfaceRef(NULL), menubarRef(NULL), barX(0), barY(0), barWidth(0),
      barHeight(0), barArmed(-1), active(FALSE), popupMode(FALSE), pressed(FALSE), chosenRef(NULL)
{
    // turboc port note: assigned here and not in the initializer list, where Turbo C++ 3.0 emits a corrupt fixup
    // for the returned structure, which is then written over unrelated memory.
    theme = FramebufferTheme::monochrome();
}

FramebufferMenuBar::~FramebufferMenuBar()
{
    long i;
    for ( i = 0; i < popups.size(); i++ ) {
        delete popups.get(i);
    }
}

void
FramebufferMenuBar::setMenu(WidgetMenu *menuRef)
{
    deactivate();
    menubarRef = menuRef;
    bar.clear();
}

FramebufferMenuBar::Entry
FramebufferMenuBar::describe(WidgetMenuElement *elementRef)
{
    Entry entry;
    entry.setElement(elementRef);
    entry.setMnemonic(0);
    entry.setSubmenu(elementRef->isMenu());
    entry.setSeparator(FALSE);
    entry.setEnabled(TRUE);
    entry.setCheckable(FALSE);
    entry.setChecked(FALSE);
    entry.setX(0);
    entry.setY(0);
    entry.setWidth(0);
    entry.setHeight(0);
    if ( entry.isSubmenu() ) {
        /// BORROW: parameter `elementRef`; valid in this function; never deleted here.
        WidgetMenu *menuRef = (WidgetMenu *)elementRef;
        entry.setLabel(menuRef->getName());
        entry.setAccelerator(menuRef->getAccelerator());
        entry.setMnemonic(menuRef->getMnemonic());
        // An empty cascade has nothing to post.
        entry.setEnabled(menuRef->getChildren().size() > 0);
    }
    else {
        /// BORROW: parameter `elementRef`; valid in this function; never deleted here.
        WidgetMenuItem *itemRef = (WidgetMenuItem *)elementRef;
        entry.setSeparator(itemRef->isSeparator());
        if ( !entry.isSeparator() ) {
            entry.setLabel(itemRef->getName());
            entry.setAccelerator(itemRef->getAccelerator());
            entry.setMnemonic(itemRef->getMnemonic());
            entry.setEnabled(!itemRef->isGrayed());
            entry.setCheckable(itemRef->isCheckable());
            entry.setChecked(itemRef->isChecked());
        }
    }
    return entry;
}

BOOLEAN
FramebufferMenuBar::selectable(const Entry &entry)
{
    return !entry.isSeparator() && entry.isEnabled();
}

int
FramebufferMenuBar::margin() const
{
    return theme.getShadowThickness() + 1;
}

int
FramebufferMenuBar::padding() const
{
    return surfaceRef->fontWidth();
}

int
FramebufferMenuBar::entryHeight() const
{
    return surfaceRef->fontHeight() + 2 * theme.getShadowThickness() + 4;
}

int
FramebufferMenuBar::separatorHeight() const
{
    return 2 * theme.getShadowThickness() + 4;
}

int
FramebufferMenuBar::layout(Framebuffer &target, const FramebufferTheme &style, int x, int y, int width)
{
    long p;
    for ( p = 0; p < popups.size(); p++ ) {
        delete popups.get(p);
    }
    popups.clear();
    active = FALSE;
    popupMode = FALSE;
    pressed = FALSE;
    barArmed = -1;
    surfaceRef = &target;
    theme = style;
    bar.clear();
    barX = x;
    barY = y;
    barWidth = width;
    barHeight = 0;
    if ( !menubarRef ) {
        return 0;
    }
    int m = margin();
    int left = x + m;
    int right = x + width - m;
    int height = surfaceRef->fontHeight() + 2 * theme.getShadowThickness() + 4;
    int column = left;
    int row = y + m;
    ArrayList<WidgetMenuElement *> &children = menubarRef->getChildren();
    int i;
    for ( i = 0; i < children.size(); i++ ) {
        Entry entry = describe(children.get(i));
        if ( entry.isSeparator() ) {
            continue;
        }
        entry.setWidth(surfaceRef->textWidth(entry.getLabel().c_str(), -1) + 2 * padding());
        entry.setHeight(height);
        if ( column + entry.getWidth() > right && column > left ) {
            column = left;
            row += height;
        }
        entry.setX(column);
        entry.setY(row);
        column += entry.getWidth();
        bar.add(entry);
    }
    // As Motif's help cascade, the last menu goes to the right end of the bar when its row has room.
    int last = (int)bar.size() - 1;
    if ( last > 0 && bar.get(last).getY() == bar.get(last - 1).getY() ) {
        bar.get(last).setX(right - bar.get(last).getWidth());
    }
    barHeight = (bar.isEmpty() ? height : bar.get(bar.size() - 1).getY() + height - y) + m;
    return barHeight;
}

void
FramebufferMenuBar::draw()
{
    if ( !surfaceRef ) {
        return;
    }
    surfaceRef->beginDrawing();
    drawBar();
    long i;
    for ( i = 0; i < popups.size(); i++ ) {
        drawPopup(*popups.get(i));
    }
    surfaceRef->endDrawing();
}

void
FramebufferMenuBar::drawBar()
{
    FramebufferPainter painter(*surfaceRef, theme);
    painter.panel(barX, barY, barWidth, barHeight, TRUE, FALSE);
    int i;
    for ( i = 0; i < (int)bar.size(); i++ ) {
        drawBarEntry(i);
    }
}

void
FramebufferMenuBar::drawBarEntry(int index)
{
    const Entry &entry = bar.get(index);
    FramebufferPainter painter(*surfaceRef, theme);
    BOOLEAN armed = index == barArmed;
    surfaceRef->beginDrawing();
    surfaceRef->fillRectangle(entry.getX(), entry.getY(), entry.getWidth(), entry.getHeight(), armed ? theme.getArmedFace() : theme.getFace());
    if ( armed && theme.isShaded() ) {
        painter.bevel(entry.getX(), entry.getY(), entry.getWidth(), entry.getHeight(), TRUE, FALSE);
    }
    painter.label(entry.getX() + padding(), entry.getY() + (entry.getHeight() - surfaceRef->fontHeight()) / 2, entry.getLabel().c_str(),
                  entry.getMnemonic(), entry.isEnabled(), armed);
    surfaceRef->endDrawing();
}

void
FramebufferMenuBar::drawPopup(const Popup &popup)
{
    FramebufferPainter painter(*surfaceRef, theme);
    surfaceRef->beginDrawing();
    painter.panel(popup.getX(), popup.getY(), popup.getWidth(), popup.getHeight(), TRUE, FALSE);
    int i;
    for ( i = 0; i < (int)popup.getEntries().size(); i++ ) {
        drawEntry(popup, i);
    }
    surfaceRef->endDrawing();
}

void
FramebufferMenuBar::drawEntry(const Popup &popup, int index)
{
    const Entry &entry = popup.getEntries().get(index);
    FramebufferPainter painter(*surfaceRef, theme);
    surfaceRef->beginDrawing();
    if ( entry.isSeparator() ) {
        surfaceRef->fillRectangle(entry.getX(), entry.getY(), entry.getWidth(), entry.getHeight(), theme.getFace());
        painter.separator(entry.getX(), entry.getY() + entry.getHeight() / 2 - 1, entry.getWidth());
        surfaceRef->endDrawing();
        return;
    }
    BOOLEAN armed = index == popup.getArmed();
    surfaceRef->fillRectangle(entry.getX(), entry.getY(), entry.getWidth(), entry.getHeight(), armed ? theme.getArmedFace() : theme.getFace());
    if ( armed && theme.isShaded() ) {
        painter.bevel(entry.getX(), entry.getY(), entry.getWidth(), entry.getHeight(), TRUE, FALSE);
    }
    int textY = entry.getY() + (entry.getHeight() - surfaceRef->fontHeight()) / 2;
    int left = entry.getX() + theme.getShadowThickness() + padding() / 2;
    BOOLEAN toggles = FALSE;
    long i;
    for ( i = 0; i < popup.getEntries().size(); i++ ) {
        toggles = toggles || popup.getEntries().get(i).isCheckable();
    }
    int box = surfaceRef->fontHeight() * 2 / 3;
    if ( entry.isCheckable() ) {
        painter.toggle(left, entry.getY() + (entry.getHeight() - box) / 2, box, entry.isChecked());
    }
    if ( toggles ) {
        left += box + padding() / 2;
    }
    painter.label(left, textY, entry.getLabel().c_str(), entry.getMnemonic(), entry.isEnabled(), armed);
    int right = entry.getX() + entry.getWidth() - theme.getShadowThickness() - padding() / 2;
    if ( entry.isSubmenu() ) {
        int size = surfaceRef->fontHeight() / 2 | 1;
        right -= size;
        painter.cascadeArrow(right, entry.getY() + (entry.getHeight() - size) / 2, size, armed);
    }
    else if ( !entry.getAccelerator().isEmpty() ) {
        int width = surfaceRef->textWidth(entry.getAccelerator().c_str(), -1);
        unsigned long color = armed ? theme.getArmedText() : entry.isEnabled() ? theme.getText() : theme.getDisabledText();
        surfaceRef->text(right - width, textY, entry.getAccelerator().c_str(), color);
    }
    surfaceRef->endDrawing();
}

FramebufferMenuBar::Popup *
FramebufferMenuBar::openPopup(WidgetMenu *menuRef, int anchorX, int anchorY, int anchorWidth, int anchorHeight,
                              BOOLEAN beside)
{
    /// OWN: handed to list `popups`, returned to the caller.
    Popup *popup = new Popup();
    if ( !popup ) {
        return NULL;
    }
    popup->setMenu(menuRef);
    popup->setArmed(-1);
    int m = margin();
    int labelWidth = 0;
    int acceleratorWidth = 0;
    BOOLEAN cascades = FALSE;
    BOOLEAN toggles = FALSE;
    ArrayList<WidgetMenuElement *> &children = menuRef->getChildren();
    int i;
    for ( i = 0; i < children.size(); i++ ) {
        Entry entry = describe(children.get(i));
        int width = surfaceRef->textWidth(entry.getLabel().c_str(), -1);
        labelWidth = width > labelWidth ? width : labelWidth;
        width = surfaceRef->textWidth(entry.getAccelerator().c_str(), -1);
        acceleratorWidth = width > acceleratorWidth ? width : acceleratorWidth;
        cascades = cascades || entry.isSubmenu();
        toggles = toggles || entry.isCheckable();
        popup->getEntries().add(entry);
    }

    // The width of a column: the shadows, the check boxes, the labels, then the accelerators and cascade arrows.
    int f = padding();
    int columnWidth = 2 * theme.getShadowThickness() + f + labelWidth;
    if ( toggles ) {
        columnWidth += surfaceRef->fontHeight() * 2 / 3 + f / 2;
    }
    if ( acceleratorWidth > 0 ) {
        columnWidth += 2 * f + acceleratorWidth;
    }
    if ( cascades ) {
        columnWidth += f + (surfaceRef->fontHeight() / 2 | 1);
    }

    // Menus taller than the screen continue in more columns.
    int limit = surfaceRef->height() - 2 * m;
    int columns = 1;
    int top = 0;
    int tallest = 0;
    for ( i = 0; i < (int)popup->getEntries().size(); i++ ) {
        Entry &entry = popup->getEntries().get(i);
        entry.setHeight(entry.isSeparator() ? separatorHeight() : entryHeight());
        if ( top + entry.getHeight() > limit && top > 0 ) {
            columns++;
            top = 0;
        }
        entry.setX((columns - 1) * columnWidth);
        entry.setY(top);
        entry.setWidth(columnWidth);
        top += entry.getHeight();
        tallest = top > tallest ? top : tallest;
    }
    popup->setWidth(columns * columnWidth + 2 * m);
    popup->setHeight(tallest + 2 * m);

    int x = beside ? anchorX + anchorWidth - theme.getShadowThickness() : anchorX;
    int y = beside ? anchorY - m : anchorY + anchorHeight;
    if ( x + popup->getWidth() > surfaceRef->width() ) {
        x = beside ? anchorX - popup->getWidth() + theme.getShadowThickness() : surfaceRef->width() - popup->getWidth();
    }
    if ( y + popup->getHeight() > surfaceRef->height() ) {
        y = surfaceRef->height() - popup->getHeight();
    }
    popup->setX(x < 0 ? 0 : x);
    popup->setY(y < 0 ? 0 : y);
    for ( i = 0; i < (int)popup->getEntries().size(); i++ ) {
        Entry &entry = popup->getEntries().get(i);
        entry.setX(entry.getX() + popup->getX() + m);
        entry.setY(entry.getY() + popup->getY() + m);
    }
    popups.add(popup);
    surfaceRef->beginDrawing();
    popup->getSaved().capture(*surfaceRef, popup->getX(), popup->getY(), popup->getWidth(), popup->getHeight());
    drawPopup(*popup);
    surfaceRef->endDrawing();
    return popup;
}

void
FramebufferMenuBar::closeFrom(int level)
{
    if ( level < 0 ) {
        level = 0;
    }
    surfaceRef->beginDrawing();
    while ( (int)popups.size() > level ) {
        /// OWN: last element of `popups`, taken out of the list and deleted here.
        Popup *popup = popups.get(popups.size() - 1);
        popups.remove(popups.size() - 1);
        popup->getSaved().restore();
        delete popup;
    }
    surfaceRef->endDrawing();
}

void
FramebufferMenuBar::deactivate()
{
    if ( surfaceRef ) {
        closeFrom(0);
    }
    pressed = FALSE;
    active = FALSE;
    popupMode = FALSE;
    armBar(-1);
}

void
FramebufferMenuBar::popup(WidgetMenu *menuRef, int x, int y)
{
    if ( !surfaceRef || !menuRef ) {
        return;
    }
    deactivate();
    active = TRUE;
    popupMode = TRUE;
    openPopup(menuRef, x, y, 0, 0, FALSE);
}

void
FramebufferMenuBar::armBar(int index)
{
    if ( index == barArmed ) {
        return;
    }
    int old = barArmed;
    barArmed = index;
    if ( !surfaceRef ) {
        return;
    }
    if ( old >= 0 && old < (int)bar.size() ) {
        drawBarEntry(old);
    }
    if ( index >= 0 ) {
        drawBarEntry(index);
    }
}

void
FramebufferMenuBar::arm(int level, int index)
{
    Popup &popup = *popups.get(level);
    if ( popup.getArmed() == index ) {
        return;
    }
    int old = popup.getArmed();
    popup.setArmed(index);
    if ( old >= 0 ) {
        drawEntry(popup, old);
    }
    if ( index >= 0 ) {
        drawEntry(popup, index);
    }
}

// Posts the menu of a cascade button of the bar, closing the menus posted before.
void
FramebufferMenuBar::post(int index, BOOLEAN armFirst)
{
    if ( index < 0 || index >= (int)bar.size() ) {
        return;
    }
    active = TRUE;
    popupMode = FALSE;
    closeFrom(0);
    armBar(index);
    const Entry &entry = bar.get(index);
    if ( !entry.isSubmenu() || !entry.isEnabled() ) {
        return;
    }
    /// BORROW: posted menu owned by `popups`; deleted in `FramebufferMenuBar::closeFrom`.
    Popup *popupRef = openPopup((WidgetMenu *)entry.getElement(), entry.getX(), entry.getY(), entry.getWidth(), entry.getHeight(), FALSE);
    if ( popupRef && armFirst ) {
        step(0, 1);
    }
}

void
FramebufferMenuBar::postSubmenu(int level, BOOLEAN armFirst)
{
    Popup &parent = *popups.get(level);
    const Entry &entry = parent.getEntries().get(parent.getArmed());
    if ( !entry.isSubmenu() || !entry.isEnabled() ) {
        return;
    }
    if ( (int)popups.size() > level + 1 && popups.get(level + 1)->getMenu() == entry.getElement() ) {
        return;
    }
    closeFrom(level + 1);
    /// BORROW: posted menu owned by `popups`; deleted in `FramebufferMenuBar::closeFrom`.
    Popup *popupRef = openPopup((WidgetMenu *)entry.getElement(), entry.getX(), entry.getY(), entry.getWidth(), entry.getHeight(), TRUE);
    if ( popupRef && armFirst ) {
        step(level + 1, 1);
    }
}

// Arms an entry under the pointer and posts it if it is a cascade.
void
FramebufferMenuBar::armAt(int level, int index)
{
    Popup &popup = *popups.get(level);
    BOOLEAN keep = index >= 0 && (int)popups.size() > level + 1 &&
                   popups.get(level + 1)->getMenu() == popup.getEntries().get(index).getElement();
    if ( !keep ) {
        closeFrom(level + 1);
    }
    arm(level, index >= 0 && selectable(popup.getEntries().get(index)) ? index : -1);
    if ( popup.getArmed() >= 0 ) {
        postSubmenu(level, FALSE);
    }
}

void
FramebufferMenuBar::step(int level, int direction)
{
    Popup &popup = *popups.get(level);
    int count = (int)popup.getEntries().size();
    int index = popup.getArmed();
    int tries;
    for ( tries = 0; tries < count; tries++ ) {
        index = index < 0 && direction < 0 ? count - 1 : ((index + direction) % count + count) % count;
        if ( selectable(popup.getEntries().get(index)) ) {
            closeFrom(level + 1);
            arm(level, index);
            return;
        }
    }
}

void
FramebufferMenuBar::choose(int level, int index)
{
    if ( index < 0 ) {
        return;
    }
    const Entry &entry = popups.get(level)->getEntries().get(index);
    if ( !selectable(entry) ) {
        return;
    }
    if ( entry.isSubmenu() ) {
        arm(level, index);
        postSubmenu(level, TRUE);
        return;
    }
    chosenRef = (WidgetMenuItem *)entry.getElement();
    deactivate();
}

BOOLEAN
FramebufferMenuBar::mnemonic(char key)
{
    if ( key >= 'A' && key <= 'Z' ) {
        key = (char)(key - 'A' + 'a');
    }
    int i;
    if ( popups.isEmpty() ) {
        for ( i = 0; i < (int)bar.size(); i++ ) {
            char c = bar.get(i).getMnemonic();
            if ( c >= 'A' && c <= 'Z' ) {
                c = (char)(c - 'A' + 'a');
            }
            if ( c && c == key ) {
                post(i, TRUE);
                return TRUE;
            }
        }
        return FALSE;
    }
    int level = (int)popups.size() - 1;
    Popup &popup = *popups.get(level);
    for ( i = 0; i < (int)popup.getEntries().size(); i++ ) {
        char c = popup.getEntries().get(i).getMnemonic();
        if ( c >= 'A' && c <= 'Z' ) {
            c = (char)(c - 'A' + 'a');
        }
        if ( c && c == key && selectable(popup.getEntries().get(i)) ) {
            arm(level, i);
            choose(level, i);
            return TRUE;
        }
    }
    return FALSE;
}

BOOLEAN
FramebufferMenuBar::keyPressed(const KeyEvent &event)
{
    if ( !surfaceRef || (bar.isEmpty() && popups.isEmpty()) ) {
        return FALSE;
    }
    int key = event.getKeycode();
    if ( !active ) {
        if ( key != KeyEvent::KEY_F10 ) {
            return FALSE;
        }
        post(0, TRUE);
        return TRUE;
    }
    int count = (int)bar.size();
    int level = (int)popups.size() - 1;
    if ( key == KeyEvent::KEY_ESC ) {
        if ( popups.size() > 1 ) {
            closeFrom(level);
        }
        else {
            deactivate();
        }
    }
    else if ( key == KeyEvent::KEY_F10 ) {
        deactivate();
    }
    else if ( key == KeyEvent::KEY_UP || key == KeyEvent::KEY_DOWN ) {
        if ( level < 0 ) {
            post(barArmed, TRUE);
        }
        else {
            step(level, key == KeyEvent::KEY_DOWN ? 1 : -1);
        }
    }
    else if ( key == KeyEvent::KEY_LEFT ) {
        if ( level > 0 ) {
            closeFrom(level);
        }
        else if ( !popupMode ) {
            post((barArmed - 1 + count) % count, TRUE);
        }
    }
    else if ( key == KeyEvent::KEY_RIGHT ) {
        /// BORROW: element of `popups`; valid in this function; never deleted here.
        Popup *deepestRef = level >= 0 ? popups.get(level) : (Popup *)NULL;
        if ( deepestRef && deepestRef->getArmed() >= 0 && deepestRef->getEntries().get(deepestRef->getArmed()).isSubmenu() &&
             deepestRef->getEntries().get(deepestRef->getArmed()).isEnabled() ) {
            postSubmenu(level, TRUE);
        }
        else if ( !popupMode ) {
            post((barArmed + 1) % count, TRUE);
        }
    }
    else if ( key == KeyEvent::KEY_ENTER || key == KeyEvent::KEY_NUMENTER || key == KeyEvent::KEY_SPACE ) {
        if ( level < 0 ) {
            post(barArmed, TRUE);
        }
        else {
            choose(level, popups.get(level)->getArmed());
        }
    }
    else if ( event.getUnicodeId() > ' ' ) {
        mnemonic(event.getUnicodeId());
    }
    return TRUE;
}

void
FramebufferMenuBar::locate(int x, int y, int &level, int &index) const
{
    int l;
    int i;
    for ( l = (int)popups.size() - 1; l >= 0; l-- ) {
        const Popup &popup = *popups.get(l);
        if ( x < popup.getX() || y < popup.getY() || x >= popup.getX() + popup.getWidth() || y >= popup.getY() + popup.getHeight() ) {
            continue;
        }
        level = l;
        index = -1;
        for ( i = 0; i < (int)popup.getEntries().size(); i++ ) {
            const Entry &entry = popup.getEntries().get(i);
            if ( x >= entry.getX() && y >= entry.getY() && x < entry.getX() + entry.getWidth() && y < entry.getY() + entry.getHeight() ) {
                index = i;
            }
        }
        return;
    }
    for ( i = 0; i < (int)bar.size(); i++ ) {
        const Entry &entry = bar.get(i);
        if ( x >= entry.getX() && y >= entry.getY() && x < entry.getX() + entry.getWidth() && y < entry.getY() + entry.getHeight() ) {
            level = BAR_LEVEL;
            index = i;
            return;
        }
    }
    level = NO_LEVEL;
    index = -1;
}

BOOLEAN
FramebufferMenuBar::mouseEvent(const FramebufferEvent &event)
{
    if ( !surfaceRef || (bar.isEmpty() && popups.isEmpty()) ) {
        return FALSE;
    }
    int level;
    int index;
    locate(event.getMouse().getX(), event.getMouse().getY(), level, index);
    switch ( event.getType() ) {
    case FramebufferEvent::MousePressed:
        if ( event.getMouse().getButton() != MouseEvent::BUTTON1 ) {
            return active;
        }
        if ( level == BAR_LEVEL ) {
            if ( active && index == barArmed && !popups.isEmpty() ) {
                deactivate();
            }
            else {
                post(index, FALSE);
                pressed = TRUE;
            }
            return TRUE;
        }
        if ( level >= 0 ) {
            armAt(level, index);
            pressed = TRUE;
            return TRUE;
        }
        if ( active ) {
            deactivate();
            return TRUE;
        }
        return FALSE;
    case FramebufferEvent::MouseMoved:
        if ( !active ) {
            return FALSE;
        }
        if ( level == BAR_LEVEL && index != barArmed && !popupMode ) {
            post(index, FALSE);
        }
        else if ( level >= 0 ) {
            armAt(level, index);
        }
        return TRUE;
    case FramebufferEvent::MouseReleased:
        if ( event.getMouse().getButton() != MouseEvent::BUTTON1 || !pressed ) {
            return active;
        }
        pressed = FALSE;
        if ( level >= 0 && index >= 0 && !popups.get(level)->getEntries().get(index).isSubmenu() ) {
            choose(level, index);
        }
        return TRUE;
    default:
        return FALSE;
    }
}

WidgetMenuItem *
FramebufferMenuBar::takeChosen()
{
    /// BORROW: `chosenRef`; valid in this function; never deleted here.
    WidgetMenuItem *itemRef = chosenRef;
    chosenRef = NULL;
    return itemRef;
}
