#ifndef __PROGRAMS_VGA__
#define __PROGRAMS_VGA__

#include "programs/vga/Hud.h"
#include "programs/vga/Menu.h"
#include "programs/vga/Mouse.h"
#include "programs/vga/PaletteSet.h"

class VgaOptions;

class Vga {
  public:
    static int start(int argc, char *argv[]);

  private:
    Vga() {}
    Vga(const Vga &) = delete;
    Vga &operator=(const Vga &) = delete;

    int run(const VgaOptions &options);
    int showPicture(int mode);

    PaletteSet palettes;
    Mouse mouse;
    Hud hud;
    Menu menu;
};

#endif
