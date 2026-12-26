#ifndef __JAVA_FIELD_POSITION__
#define __JAVA_FIELD_POSITION__

namespace java {

/**
Emulation of `java.text.FieldPosition`: asks a format for the place of one of
its fields in the text that it writes.
*/
class FieldPosition {
  private:
    int field;
    int beginIndex;
    int endIndex;

  public:
    /**
    @param field number of the field, i.e. `DecimalFormat::INTEGER_FIELD`
    */
    explicit FieldPosition(int field) : field(field), beginIndex(0), endIndex(0) {}

    int getField() const { return field; }
    int getBeginIndex() const { return beginIndex; }
    int getEndIndex() const { return endIndex; }
    void setBeginIndex(int index) { beginIndex = index; }
    void setEndIndex(int index) { endIndex = index; }
};

}

#endif
