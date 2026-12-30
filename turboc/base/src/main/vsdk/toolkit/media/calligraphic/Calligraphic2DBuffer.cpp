#include <stddef.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/media/calligraphic/Calligraphic2DBuffer.h"
Calligraphic2DBuffer::Calligraphic2DBuffer() {
}

void Calligraphic2DBuffer::init() {
    lineData.clear();
}

void Calligraphic2DBuffer::add2DLine(const Vector3Dd& p0, const Vector3Dd& p1) {
    add2DLine(p0.x(), p0.y(), p1.x(), p1.y());
}

void Calligraphic2DBuffer::add2DLine(double x0, double y0, double x1, double y1) {
    lineData.add(x0);
    lineData.add(y0);
    lineData.add(x1);
    lineData.add(y1);
    lineData.add(0.0);     // R
    lineData.add(0.0);     // G
    lineData.add(0.0);     // B
    lineData.add(1.0);     // Width
}

Vector3Dd* Calligraphic2DBuffer::get2DLinePoint0(int i) const {
    if (i < 0 || i >= getNumLines()) {
        return NULL;
    }
    return new Vector3Dd(lineData.get(8*i), lineData.get(8*i+1), 0.0);
}

Vector3Dd* Calligraphic2DBuffer::get2DLinePoint1(int i) const {
    if (i < 0 || i >= getNumLines()) {
        return NULL;
    }
    return new Vector3Dd(lineData.get(8*i+2), lineData.get(8*i+3), 0.0);
}

int Calligraphic2DBuffer::getNumLines() const {
    return (int)lineData.size() / 8;
}

const Class Calligraphic2DBuffer::CLASS = { "Calligraphic2DBuffer", &MediaEntity::CLASS };

const Class *
Calligraphic2DBuffer::getClass() const
{
    return &CLASS;
}
