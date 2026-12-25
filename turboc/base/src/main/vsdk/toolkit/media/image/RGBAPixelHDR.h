#ifndef __RGBA_PIXEL_HDR__
#define __RGBA_PIXEL_HDR__

class RGBAPixelHDR {
  private:
    unsigned short r;
    unsigned short g;
    unsigned short b;
    unsigned short a;

  public:
    RGBAPixelHDR() : r(0), g(0), b(0), a(0) {}
    RGBAPixelHDR(unsigned short r_, unsigned short g_, unsigned short b_, unsigned short a_) :
        r(r_), g(g_), b(b_), a(a_) {}

    void setR(unsigned short r_) { this->r = r_; }
    unsigned short getR() const { return r; }

    void setG(unsigned short g_) { this->g = g_; }
    unsigned short getG() const { return g; }

    void setB(unsigned short b_) { this->b = b_; }
    unsigned short getB() const { return b; }

    void setA(unsigned short a_) { this->a = a_; }
    unsigned short getA() const { return a; }
};

#endif
