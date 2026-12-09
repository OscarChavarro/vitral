#ifndef __VSDK_DMX_INSTRUMENT_BANK_PERSISTENCE__
#define __VSDK_DMX_INSTRUMENT_BANK_PERSISTENCE__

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
    static constexpr int HEADER_SIZE = 8;
    static constexpr int INSTRUMENT_SIZE = 36;
    static constexpr int NAME_SIZE = 32;

  private:
    // The size of an operator and of a voice in the records
    static constexpr int OPERATOR_SIZE = 6;
    static constexpr int VOICE_SIZE = 16;

    static DmxOplOperator readOperator(const DoomLumpBytes &lump, int position);
    static DmxOplVoice readVoice(const DoomLumpBytes &lump, int position);

  public:
    /**
    The instruments of a lump, owned by the caller, or null when the lump does not start with the header. Throws
    java::IOException when the lump can not be read or is shorter than the instruments and their names.
    */
    static DmxInstrumentBank *importInstrumentBank(PersistenceElement &in, int length);
};

#endif
