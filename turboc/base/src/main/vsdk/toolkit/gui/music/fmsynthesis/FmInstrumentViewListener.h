#ifndef __VSDK_FM_INSTR_VIEW_LISTENER__
#define __VSDK_FM_INSTR_VIEW_LISTENER__

#include "vsdk/toolkit/common/VSDK.h"

class FmInstrumentPart;

/**
Who wants to know what the user chooses in an `FmInstrumentView`

C++ port of Java's `vsdk.toolkit.gui.music.fmsynthesis.FmInstrumentViewListener`.
*/
class FmInstrumentViewListener
{
  public:
    virtual ~FmInstrumentViewListener()
    {
    }

    /**
    The user chose an instrument or a part of it
    @param instrument its index in the bank, the programs first and then the percussion
    */
    virtual void instrumentPartPicked(int instrument, const FmInstrumentPart &part) = 0;
};

#endif
