#ifndef __VSDK_DMX_OPL_OPERATOR__
#define __VSDK_DMX_OPL_OPERATOR__

/**
An operator of a voice of the OPL chip (a Yamaha YM3812) in an instrument of DMX: the values that DMX writes to its
registers, as the GENMIDI lump keeps them
*/
class DmxOplOperator
{
  private:
    long tremolo;
    long attack;
    long sustain;
    long waveform;
    long scale;
    long level;

  public:
    DmxOplOperator();
    DmxOplOperator(long inTremolo, long inAttack, long inSustain, long inWaveform, long inScale, long inLevel);

    long getTremolo() const;
    long getAttack() const;
    long getSustain() const;
    long getWaveform() const;
    long getScale() const;
    long getLevel() const;
};

/**
A silent operator, for the lists
*/
inline DmxOplOperator::DmxOplOperator()
    : tremolo(0), attack(0), sustain(0), waveform(0), scale(0), level(0)
{
}

inline DmxOplOperator::DmxOplOperator(long inTremolo, long inAttack, long inSustain, long inWaveform, long inScale,
                                      long inLevel)
    : tremolo(inTremolo), attack(inAttack), sustain(inSustain), waveform(inWaveform), scale(inScale), level(inLevel)
{
}

/**
The register 0x20: tremolo, vibrato, sustain, key scaling and multiplier
*/
inline long DmxOplOperator::getTremolo() const
{
    return tremolo;
}

/**
The register 0x60: attack and decay
*/
inline long DmxOplOperator::getAttack() const
{
    return attack;
}

/**
The register 0x80: sustain and release
*/
inline long DmxOplOperator::getSustain() const
{
    return sustain;
}

/**
The register 0xE0: the waveform
*/
inline long DmxOplOperator::getWaveform() const
{
    return waveform;
}

/**
The key scaling of the level, the high bits of the register 0x40
*/
inline long DmxOplOperator::getScale() const
{
    return scale;
}

/**
The output level, the low bits of the register 0x40
*/
inline long DmxOplOperator::getLevel() const
{
    return level;
}

#endif
