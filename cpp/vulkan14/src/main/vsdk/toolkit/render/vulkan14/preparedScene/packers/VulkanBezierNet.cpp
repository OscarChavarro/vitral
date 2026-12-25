#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanBezierNet.h"

static void
splitCurve(const Vector3Dd (&p)[4], Vector3Dd (&low)[4], Vector3Dd (&high)[4])
{
    const Vector3Dd middle = p[1].midpoint(p[2]);
    low[0] = p[0];
    low[1] = p[0].midpoint(p[1]);
    low[2] = low[1].midpoint(middle);
    high[3] = p[3];
    high[2] = p[2].midpoint(p[3]);
    high[1] = middle.midpoint(high[2]);
    low[3] = low[2].midpoint(high[1]);
    high[0] = low[3];
}

const Vector3Dd &
VulkanBezierNet::getPoint(int i, int j) const
{
    return points[i][j];
}

void
VulkanBezierNet::setPoint(int i, int j, const Vector3Dd &value)
{
    points[i][j] = value;
}

void
VulkanBezierNet::splitU(VulkanBezierNet &low, VulkanBezierNet &high) const
{
    for (int j = 0; j < 4; j++) {
        const Vector3Dd column[4] = {points[0][j], points[1][j], points[2][j], points[3][j]};
        Vector3Dd first[4];
        Vector3Dd second[4];
        splitCurve(column, first, second);
        for (int i = 0; i < 4; i++) {
            low.points[i][j] = first[i];
            high.points[i][j] = second[i];
        }
    }
}

void
VulkanBezierNet::splitV(VulkanBezierNet &low, VulkanBezierNet &high) const
{
    for (int i = 0; i < 4; i++) {
        const Vector3Dd row[4] = {points[i][0], points[i][1], points[i][2], points[i][3]};
        splitCurve(row, low.points[i], high.points[i]);
    }
}
