#ifndef __DISPLAY_MODEL__
#define __DISPLAY_MODEL__

/**
The two calligraphic tube models of the program (see the README: they are
kept distinct on purpose):

- `REFRESH`: a vector CRT whose display processor repeats the display file;
  the picture lasts only while it is refreshed (phosphor decay), and it
  flickers when the file takes longer than the phosphor persistence.
- `STORAGE`: a direct view storage tube (Tektronix 4010 / 4014 class): the
  display file is written once, slowly, onto the storage target, which keeps
  it lit until a page erase.
*/
class DisplayModel {
  public:
    enum Value { REFRESH = 0, STORAGE = 1 };

    static const char *name(Value value)
    {
        return value == STORAGE ? "storage tube" : "refresh vector CRT";
    }
};

#endif
