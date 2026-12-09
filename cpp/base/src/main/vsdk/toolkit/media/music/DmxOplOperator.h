#ifndef __VSDK_DMX_OPL_OPERATOR__
#define __VSDK_DMX_OPL_OPERATOR__

/**
An operator of a voice of the OPL chip (a Yamaha YM3812) in an instrument of DMX: the values that DMX writes to its
registers, as the GENMIDI lump keeps them
*/
class DmxOplOperator
{
  private:
    int tremolo;
    int attack;
    int sustain;
    int waveform;
    int scale;
    int level;

  public:
    DmxOplOperator();
    DmxOplOperator(int inTremolo, int inAttack, int inSustain, int inWaveform, int inScale, int inLevel);

    int getTremolo() const;
    int getAttack() const;
    int getSustain() const;
    int getWaveform() const;
    int getScale() const;
    int getLevel() const;
};

/**
A silent operator, for the lists
*/
inline DmxOplOperator::DmxOplOperator()
    : tremolo(0), attack(0), sustain(0), waveform(0), scale(0), level(0)
{
}

inline DmxOplOperator::DmxOplOperator(int inTremolo, int inAttack, int inSustain, int inWaveform, int inScale,
                                      int inLevel)
    : tremolo(inTremolo), attack(inAttack), sustain(inSustain), waveform(inWaveform), scale(inScale), level(inLevel)
{
}

/**
The register 0x20: tremolo, vibrato, sustain, key scaling and multiplier
*/
inline int DmxOplOperator::getTremolo() const
{
    return tremolo;
}

/**
The register 0x60: attack and decay
*/
inline int DmxOplOperator::getAttack() const
{
    return attack;
}

/**
The register 0x80: sustain and release
*/
inline int DmxOplOperator::getSustain() const
{
    return sustain;
}

/**
The register 0xE0: the waveform
*/
inline int DmxOplOperator::getWaveform() const
{
    return waveform;
}

/**
The key scaling of the level, the high bits of the register 0x40
*/
inline int DmxOplOperator::getScale() const
{
    return scale;
}

/**
The output level, the low bits of the register 0x40
*/
inline int DmxOplOperator::getLevel() const
{
    return level;
}

#endif
