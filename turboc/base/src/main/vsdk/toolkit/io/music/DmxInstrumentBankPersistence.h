#ifndef __VSDK_DMX_BANK_PERSIST__
#define __VSDK_DMX_BANK_PERSIST__

#include "java/lang/String.h"

class DmxInstrumentBank;
class DmxOplOperator;
class DmxOplVoice;
class DoomLumpBytes;
class PersistenceElement;

/**
Reads the instruments of the OPL music of DMX (the GENMIDI lump): the header "#OPL_II#", the 175 instruments
(DmxInstrumentBank), in records of INSTRUMENT_SIZE bytes with little endian numbers, then their names, in records of
NAME_SIZE characters
*/
class DmxInstrumentBankPersistence
{
  public:
    enum { HEADER_SIZE = 8 };
    enum { INSTRUMENT_SIZE = 36 };
    enum { NAME_SIZE = 32 };

  private:
    // The size of an operator and of a voice in the records
    enum { OPERATOR_SIZE = 6 };
    enum { VOICE_SIZE = 16 };

    static DmxOplOperator readOperator(const DoomLumpBytes &lump, long position);
    static DmxOplVoice readVoice(const DoomLumpBytes &lump, long position);

  public:
    /**
    The instruments of a lump, owned by the caller, or null when the lump does not start with the header. Throws
    java::IOException when the lump can not be read or is shorter than the instruments and their names.

    C++ port note: without exceptions (Turbo C++ 3.0), NULL with the
    message of the IOException of the cpp port in `outProblem`
    */
    static DmxInstrumentBank *importInstrumentBank(PersistenceElement &in, long length, String *outProblem);
};

#endif
