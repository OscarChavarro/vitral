#ifndef __SKETCHPAD_PANEL__
#define __SKETCHPAD_PANEL__

#include "java/util/ArrayList.h"

class RGBImageUncompressed;
class SketchpadShell;

/**
The panel at both sides of the scope: the push buttons at the left; the
switches, the registers, the four knobs and the status at the right. It gives
the places of its buttons and draws them on an image of the size of the window.
*/
class SketchpadPanel {
  private:
    class Item {
      private:
        int action;
        int x;
        int y;
        int width;
        int height;

      public:
        Item() : action(-1), x(0), y(0), width(0), height(0) {}
        Item(int inAction, int inX, int inY, int inWidth, int inHeight)
            : action(inAction), x(inX), y(inY), width(inWidth), height(inHeight)
        {
        }
        int getAction() const { return action; }
        int getX() const { return x; }
        int getY() const { return y; }
        int getWidth() const { return width; }
        int getHeight() const { return height; }
        bool isInside(double px, double py) const
        {
            return px >= x && px < x + width && py >= y && py < y + height;
        }
    };

    int width;
    int height;
    java::ArrayList<Item> items;
    // Of the text of the status: under the buttons of each side
    int statusX[2];
    int statusY[2];
    int statusWidth;
    double letterHeight;

    void drawButton(RGBImageUncompressed &image, SketchpadShell &shell, const Item &item) const;
    void drawKnob(RGBImageUncompressed &image, const Item &item) const;

  public:
    SketchpadPanel() : width(0), height(0), statusX(), statusY(), statusWidth(0), letterHeight(10.0) {}

    /** The scope is the largest square in the middle; in a square window there is no panel */
    void setWindowSize(int inWidth, int inHeight);
    int getScopeSize() const { return width < height ? width : height; }
    /** @return the action at a place in pixels, y down; -1 for none */
    int find(double x, double y) const;
    /** @param image of the size of the window; the square of the scope is not drawn */
    void draw(RGBImageUncompressed &image, SketchpadShell &shell) const;
};

#endif
