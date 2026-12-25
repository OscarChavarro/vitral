#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/gui/framebuffer/Framebuffer.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferEvent.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferPainter.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferSidePanel.h"

// Buttons the wheel scrolls in a step.
static constexpr int WHEEL_BUTTONS = 2;

FramebufferSidePanel::FramebufferSidePanel()
    : tabs(8), surfaceRef(nullptr), theme(FramebufferTheme::monochrome()), panelX(0), panelY(0), panelWidth(0),
      panelHeight(0), pageX(0), pageY(0), pageWidth(0), pageHeight(0), contentHeight(0), barWidth(16),
      selectedTab(-1), pressed(-1), armed(false), hovered(-1), chosen(-1), tabChanged(false), dragOffset(-1) {}

FramebufferSidePanel::~FramebufferSidePanel() {
    clear();
}

void
FramebufferSidePanel::clear() {
    for (long i = 0; i < tabs.size(); i++) {
        clearPage((int)i);
        delete tabs.get(i);
    }
    tabs.clear();
    selectedTab = pressed = hovered = -1;
    armed = false;
    chosen = -1;
    dragOffset = -1;
    contentHeight = 0;
}

int
FramebufferSidePanel::addTab(const java::String &label) {
    /// OWN: handed to list `tabs`.
    Tab *tab = new Tab();
    tab->label = label;
    tabs.add(tab);
    if (selectedTab < 0) {
        selectedTab = 0;
    }
    return (int)tabs.size() - 1;
}

void
FramebufferSidePanel::clearPage(int tab) {
    if (tab < 0 || tab >= (int)tabs.size()) {
        return;
    }
    java::ArrayList<Entry *> &entries = tabs.get(tab)->entries;
    for (long i = 0; i < entries.size(); i++) {
        delete entries.get(i);
    }
    entries.clear();
    if (tab == selectedTab) {
        pressed = hovered = -1;
        armed = false;
    }
}

FramebufferSidePanel::Entry *
FramebufferSidePanel::newEntry(int tab, Kind kind, const java::String &text, long tag) {
    if (tab < 0 || tab >= (int)tabs.size()) {
        return nullptr;
    }
    /// OWN: handed to list `entries`, returned to the caller.
    Entry *entry = new Entry();
    entry->kind = kind;
    entry->text = text;
    entry->tag = tag;
    entry->expanded = true;
    entry->shown = true;
    entry->y = 0;
    entry->height = 0;
    tabs.get(tab)->entries.add(entry);
    return entry;
}

void
FramebufferSidePanel::addSection(int tab, const java::String &title, bool expanded) {
    /// BORROW: new entry owned by the page of its tab; deleted in
    /// `FramebufferSidePanel::clearPage`.
    Entry *entryRef = newEntry(tab, Kind::Section, title, -1);
    if (entryRef) {
        entryRef->expanded = expanded;
    }
}

void
FramebufferSidePanel::addButton(int tab, const java::String &label, long tag) {
    newEntry(tab, Kind::Button, label, tag);
}

void
FramebufferSidePanel::addText(int tab, const java::String &text) {
    newEntry(tab, Kind::Text, text, -1);
}

void
FramebufferSidePanel::selectTab(int tab) {
    if (tab < 0 || tab >= (int)tabs.size() || tab == selectedTab) {
        return;
    }
    selectedTab = tab;
    pressed = hovered = -1;
    armed = false;
    dragOffset = -1;
    if (surfaceRef) {
        layoutPage();
    }
}

int
FramebufferSidePanel::preferredWidth(const Framebuffer &surface, const FramebufferTheme &theme, int columns) {
    int t = theme.getShadowThickness();
    int m = t + 2;
    // The margins of the panel and of the page, the bevels, and the scroll bar.
    return columns * surface.fontWidth() + 2 * m + 2 * t + 2 * (t + 1) + surface.fontWidth() + 2 * t + 2;
}

//= Layout ================================================================

void
FramebufferSidePanel::layout(Framebuffer &target, const FramebufferTheme &style, int x, int y, int width, int height) {
    surfaceRef = &target;
    theme = style;
    panelX = x;
    panelY = y;
    panelWidth = width;
    panelHeight = height;
    pressed = hovered = -1;
    armed = false;
    dragOffset = -1;
    int t = theme.getShadowThickness();
    int m = t + 2;
    int fw = surfaceRef->fontWidth();
    int tabHeight = surfaceRef->fontHeight() + 2 * t + 6;
    barWidth = fw + 2 * t + 2;

    // The tabs flow from the left, in as many rows as they need.
    int tx = x + m;
    int ty = y + m;
    for (long i = 0; i < tabs.size(); i++) {
        /// BORROW: element of `tabs`; valid in this function; never deleted here.
        Tab *tabRef = tabs.get(i);
        int w = surfaceRef->textWidth(tabRef->label.c_str(), -1) + 2 * fw;
        if (tx + w > x + width - m && tx > x + m) {
            tx = x + m;
            ty += tabHeight;
        }
        tabRef->x = tx;
        tabRef->y = ty;
        tabRef->width = w;
        tabRef->height = tabHeight;
        tx += w;
    }
    int pageTop = tabs.size() > 0 ? ty + tabHeight + 1 : y + m;
    pageX = x + m + t;
    pageY = pageTop + t;
    pageWidth = width - 2 * m - 2 * t;
    pageHeight = y + height - m - pageTop - 2 * t;
    pageWidth = pageWidth < 0 ? 0 : pageWidth;
    pageHeight = pageHeight < 0 ? 0 : pageHeight;
    layoutPage();
}

// The vertical positions of the entries of the selected page: the entries of a collapsed section are not shown.
void
FramebufferSidePanel::layoutPage() {
    contentHeight = 0;
    /// BORROW: result of `FramebufferSidePanel::page`; valid in this function; never deleted here.
    Tab *tabRef = page();
    if (!surfaceRef || !tabRef) {
        return;
    }
    int t = theme.getShadowThickness();
    int fh = surfaceRef->fontHeight();
    int s = t + 2;
    int cy = s;
    bool open = true;
    for (long i = 0; i < tabRef->entries.size(); i++) {
        /// BORROW: element of `entries`; valid in this function; never deleted here.
        Entry *entryRef = tabRef->entries.get(i);
        entryRef->shown = entryRef->kind == Kind::Section || open;
        if (entryRef->kind == Kind::Section) {
            open = entryRef->expanded;
        }
        if (!entryRef->shown) {
            continue;
        }
        switch (entryRef->kind) {
        case Kind::Section:
            entryRef->height = fh + 8;
            break;
        case Kind::Button:
            entryRef->height = fh + 2 * t + 8;
            break;
        case Kind::Text: {
            int lines = 1;
            for (int c = 0; c < entryRef->text.length(); c++) {
                lines += entryRef->text.charAt(c) == '\n' ? 1 : 0;
            }
            entryRef->height = lines * fh + 4;
            break;
        }
        }
        entryRef->y = cy;
        cy += entryRef->height + s;
    }
    contentHeight = cy;
    setScroll(tabRef->scroll);
}

int
FramebufferSidePanel::entryWidth() const {
    int s = theme.getShadowThickness() + 2;
    int w = pageWidth - 2 * s - (hasBar() ? barWidth : 0);
    return w < 1 ? 1 : w;
}

void
FramebufferSidePanel::setScroll(int scroll) {
    /// BORROW: result of `FramebufferSidePanel::page`; valid in this function; never deleted here.
    Tab *tabRef = page();
    if (!tabRef) {
        return;
    }
    int most = contentHeight - pageHeight;
    most = most < 0 ? 0 : most;
    scroll = scroll > most ? most : scroll;
    tabRef->scroll = scroll < 0 ? 0 : scroll;
}

void
FramebufferSidePanel::sliderGeometry(int &sliderY, int &sliderHeight) const {
    /// BORROW: result of `FramebufferSidePanel::page`; valid in this function; never deleted here.
    Tab *tabRef = page();
    int trough = pageHeight;
    sliderHeight = contentHeight > 0 ? (int)((long)trough * pageHeight / contentHeight) : trough;
    sliderHeight = sliderHeight < barWidth ? barWidth : sliderHeight;
    sliderHeight = sliderHeight > trough ? trough : sliderHeight;
    int range = contentHeight - pageHeight;
    sliderY = pageY + (range > 0 && tabRef ? (int)((long)(trough - sliderHeight) * tabRef->scroll / range) : 0);
}

//= Drawing ===============================================================

// Narrows the clip to a rectangle inside another one.
static void
clipInside(Framebuffer &surface, int x, int y, int width, int height, int roomX, int roomY, int roomWidth,
           int roomHeight) {
    int left = x > roomX ? x : roomX;
    int top = y > roomY ? y : roomY;
    int right = x + width < roomX + roomWidth ? x + width : roomX + roomWidth;
    int bottom = y + height < roomY + roomHeight ? y + height : roomY + roomHeight;
    surface.setClip(left, top, right > left ? right - left : 0, bottom > top ? bottom - top : 0);
}

void
FramebufferSidePanel::draw() {
    if (!surfaceRef || panelWidth <= 0 || panelHeight <= 0) {
        return;
    }
    FramebufferPainter painter(*surfaceRef, theme);
    int t = theme.getShadowThickness();
    surfaceRef->beginDrawing();
    painter.panel(panelX, panelY, panelWidth, panelHeight, true, false);
    for (int i = 0; i < (int)tabs.size(); i++) {
        drawTab(i);
    }
    painter.bevel(pageX - t, pageY - t, pageWidth + 2 * t, pageHeight + 2 * t, false, false);
    drawPage();
    surfaceRef->endDrawing();
}

void
FramebufferSidePanel::drawTab(int index) {
    /// BORROW: element of `tabs`; valid in this function; never deleted here.
    const Tab *tabRef = tabs.get(index);
    FramebufferPainter painter(*surfaceRef, theme);
    bool current = index == selectedTab;
    surfaceRef->beginDrawing();
    surfaceRef->fillRectangle(tabRef->x, tabRef->y, tabRef->width, tabRef->height, current ? theme.getArmedFace() : theme.getFace());
    painter.bevel(tabRef->x, tabRef->y, tabRef->width, tabRef->height, !current, false);
    int textWidth = surfaceRef->textWidth(tabRef->label.c_str(), -1);
    surfaceRef->text(tabRef->x + (tabRef->width - textWidth) / 2, tabRef->y + (tabRef->height - surfaceRef->fontHeight()) / 2,
                  tabRef->label.c_str(), current ? theme.getArmedText() : theme.getText());
    surfaceRef->endDrawing();
}

void
FramebufferSidePanel::drawPage() {
    if (!surfaceRef || pageWidth <= 0 || pageHeight <= 0) {
        return;
    }
    surfaceRef->beginDrawing();
    surfaceRef->fillRectangle(pageX, pageY, pageWidth, pageHeight, theme.getFace());
    /// BORROW: result of `FramebufferSidePanel::page`; valid in this function; never deleted here.
    Tab *tabRef = page();
    if (tabRef) {
        for (int i = 0; i < (int)tabRef->entries.size(); i++) {
            drawEntry(i);
        }
    }
    drawBar();
    surfaceRef->endDrawing();
}

void
FramebufferSidePanel::drawEntry(int index) {
    /// BORROW: result of `FramebufferSidePanel::page`; valid in this function; never deleted here.
    Tab *tabRef = page();
    if (!surfaceRef || !tabRef || index < 0 || index >= (int)tabRef->entries.size()) {
        return;
    }
    /// BORROW: element of `entries`; valid in this function; never deleted here.
    const Entry *entryRef = tabRef->entries.get(index);
    int roomWidth = pageWidth - (hasBar() ? barWidth : 0);
    int ex = pageX + theme.getShadowThickness() + 2;
    int ey = pageY + entryRef->y - tabRef->scroll;
    int w = entryWidth();
    if (!entryRef->shown || ey >= pageY + pageHeight || ey + entryRef->height <= pageY) {
        return;
    }
    FramebufferPainter painter(*surfaceRef, theme);
    int t = theme.getShadowThickness();
    int fh = surfaceRef->fontHeight();
    surfaceRef->beginDrawing();
    clipInside(*surfaceRef, ex, ey, w, entryRef->height, pageX, pageY, roomWidth, pageHeight);
    switch (entryRef->kind) {
    case Kind::Button: {
        bool down = index == pressed && armed;
        painter.panel(ex, ey, w, entryRef->height, !down, false);
        clipInside(*surfaceRef, ex + t + 1, ey + t, w - 2 * t - 2, entryRef->height - 2 * t, pageX, pageY, roomWidth,
                   pageHeight);
        int textWidth = surfaceRef->textWidth(entryRef->text.c_str(), -1);
        int shift = down ? 1 : 0;
        int tx = ex + (w - textWidth) / 2;
        tx = tx < ex + t + 2 ? ex + t + 2 : tx;
        surfaceRef->text(tx + shift, ey + (entryRef->height - fh) / 2 + shift, entryRef->text.c_str(), theme.getText());
        break;
    }
    case Kind::Section: {
        surfaceRef->fillRectangle(ex, ey, w, entryRef->height, theme.getFace());
        // A triangle pointing down when the section is expanded, right when it is collapsed.
        int size = fh / 2;
        int ax = ex + 2;
        int ay = ey + (entryRef->height - size) / 2;
        int xy[6];
        if (entryRef->expanded) {
            int down[6] = {ax, ay + size / 4, ax + size, ay + size / 4, ax + size / 2, ay + size / 4 + size / 2};
            for (int i = 0; i < 6; i++) {
                xy[i] = down[i];
            }
        } else {
            int right[6] = {ax + size / 4, ay, ax + size / 4 + size / 2, ay + size / 2, ax + size / 4, ay + size};
            for (int i = 0; i < 6; i++) {
                xy[i] = right[i];
            }
        }
        surfaceRef->fillPolygon(xy, 3, theme.getText());
        surfaceRef->text(ex + size + surfaceRef->fontWidth(), ey + 3, entryRef->text.c_str(), theme.getText());
        painter.separator(ex, ey + entryRef->height - 2, w);
        break;
    }
    case Kind::Text: {
        surfaceRef->fillRectangle(ex, ey, w, entryRef->height, theme.getFace());
        int start = 0;
        int line = 0;
        for (int c = 0; c <= entryRef->text.length(); c++) {
            if (c == entryRef->text.length() || entryRef->text.charAt(c) == '\n') {
                java::String part = entryRef->text.substring(start, c);
                surfaceRef->text(ex + 2, ey + 2 + line * fh, part.c_str(), theme.getText());
                start = c + 1;
                line++;
            }
        }
        break;
    }
    }
    surfaceRef->resetClip();
    surfaceRef->endDrawing();
}

void
FramebufferSidePanel::drawBar() {
    if (!hasBar()) {
        return;
    }
    FramebufferPainter painter(*surfaceRef, theme);
    int barX = pageX + pageWidth - barWidth;
    surfaceRef->beginDrawing();
    surfaceRef->fillRectangle(barX, pageY, barWidth, pageHeight, theme.isShaded() ? theme.getShadow() : theme.getFace());
    if (!theme.isShaded()) {
        surfaceRef->rectangle(barX, pageY, barWidth, pageHeight, theme.getOutline());
    }
    int sliderY;
    int sliderHeight;
    sliderGeometry(sliderY, sliderHeight);
    painter.panel(barX, sliderY, barWidth, sliderHeight, true, false);
    surfaceRef->endDrawing();
}

//= Events ================================================================

int
FramebufferSidePanel::tabAt(int x, int y) const {
    for (int i = 0; i < (int)tabs.size(); i++) {
        /// BORROW: element of `tabs`; valid in this function; never deleted here.
        const Tab *tabRef = tabs.get(i);
        if (x >= tabRef->x && y >= tabRef->y && x < tabRef->x + tabRef->width && y < tabRef->y + tabRef->height) {
            return i;
        }
    }
    return -1;
}

int
FramebufferSidePanel::entryAt(int x, int y) const {
    /// BORROW: result of `FramebufferSidePanel::page`; valid in this function; never deleted here.
    Tab *tabRef = page();
    int roomWidth = pageWidth - (hasBar() ? barWidth : 0);
    if (!tabRef || x < pageX || y < pageY || x >= pageX + roomWidth || y >= pageY + pageHeight) {
        return -1;
    }
    int ex = pageX + theme.getShadowThickness() + 2;
    if (x < ex || x >= ex + entryWidth()) {
        return -1;
    }
    int cy = y - pageY + tabRef->scroll;
    for (int i = 0; i < (int)tabRef->entries.size(); i++) {
        /// BORROW: element of `entries`; valid in this function; never deleted here.
        const Entry *entryRef = tabRef->entries.get(i);
        if (entryRef->shown && cy >= entryRef->y && cy < entryRef->y + entryRef->height) {
            return i;
        }
    }
    return -1;
}

bool
FramebufferSidePanel::mouseEvent(const FramebufferEvent &event) {
    /// BORROW: result of `FramebufferSidePanel::page`; valid in this function; never deleted here.
    Tab *tabRef = page();
    if (!surfaceRef) {
        return false;
    }
    int px = event.getMouse().getX();
    int py = event.getMouse().getY();
    bool inside = px >= panelX && py >= panelY && px < panelX + panelWidth && py < panelY + panelHeight;
    int t = theme.getShadowThickness();
    int step = surfaceRef->fontHeight() + 2 * t + 8 + t + 2;
    switch (event.getType()) {
    case FramebufferEvent::Type::MouseWheel:
        if (!inside) {
            return false;
        }
        if (tabRef && hasBar()) {
            setScroll(tabRef->scroll + WHEEL_BUTTONS * step * event.getMouse().getClicks());
            drawPage();
        }
        return true;
    case FramebufferEvent::Type::MousePressed: {
        if (!inside) {
            return false;
        }
        if (event.getMouse().getButton() != MouseEvent::BUTTON1) {
            return true;
        }
        int clickedTab = tabAt(px, py);
        if (clickedTab >= 0) {
            if (clickedTab != selectedTab) {
                selectTab(clickedTab);
                tabChanged = true;
                draw();
            }
            return true;
        }
        if (!tabRef) {
            return true;
        }
        int barX = pageX + pageWidth - barWidth;
        if (hasBar() && px >= barX && px < pageX + pageWidth && py >= pageY && py < pageY + pageHeight) {
            int sliderY;
            int sliderHeight;
            sliderGeometry(sliderY, sliderHeight);
            if (py < sliderY) {
                setScroll(tabRef->scroll - pageHeight);
            } else if (py >= sliderY + sliderHeight) {
                setScroll(tabRef->scroll + pageHeight);
            } else {
                dragOffset = py - sliderY;
            }
            drawPage();
            return true;
        }
        int index = entryAt(px, py);
        if (index < 0) {
            return true;
        }
        /// BORROW: element of `entries`; valid in this function; never deleted here.
        Entry *entryRef = tabRef->entries.get(index);
        if (entryRef->kind == Kind::Section) {
            entryRef->expanded = !entryRef->expanded;
            layoutPage();
            drawPage();
        } else if (entryRef->kind == Kind::Button) {
            pressed = index;
            armed = true;
            drawEntry(index);
        }
        return true;
    }
    case FramebufferEvent::Type::MouseMoved: {
        if (dragOffset >= 0 && tabRef) {
            int sliderY;
            int sliderHeight;
            sliderGeometry(sliderY, sliderHeight);
            int trough = pageHeight - sliderHeight;
            int range = contentHeight - pageHeight;
            if (trough > 0) {
                setScroll((int)((long)range * (py - dragOffset - pageY) / trough));
                drawPage();
            }
            return true;
        }
        int index = inside ? entryAt(px, py) : -1;
        hovered = index >= 0 && tabRef && tabRef->entries.get(index)->kind == Kind::Button ? index : -1;
        if (pressed >= 0) {
            bool now = index == pressed;
            if (now != armed) {
                armed = now;
                drawEntry(pressed);
            }
            return true;
        }
        return inside;
    }
    case FramebufferEvent::Type::MouseReleased: {
        if (dragOffset >= 0) {
            dragOffset = -1;
            return true;
        }
        if (pressed < 0) {
            return inside;
        }
        int was = pressed;
        bool fire = armed && event.getMouse().getButton() == MouseEvent::BUTTON1;
        pressed = -1;
        armed = false;
        drawEntry(was);
        if (fire && tabRef) {
            chosen = tabRef->entries.get(was)->tag;
        }
        return true;
    }
    default:
        return inside;
    }
}

long
FramebufferSidePanel::takeChosen() {
    long tag = chosen;
    chosen = -1;
    return tag;
}

long
FramebufferSidePanel::getHovered() const {
    /// BORROW: result of `FramebufferSidePanel::page`; valid in this function; never deleted here.
    Tab *tabRef = page();
    return tabRef && hovered >= 0 && hovered < (int)tabRef->entries.size() ? tabRef->entries.get(hovered)->tag : -1;
}

bool
FramebufferSidePanel::takeTabChanged() {
    bool changed = tabChanged;
    tabChanged = false;
    return changed;
}
