#ifndef CONVEX_OPS_H
#define CONVEX_OPS_H

#include <vector>

namespace geometry {

struct Point {
    double x = 0;
    double y = 0;
};

using Polygon = std::vector<Point>;

std::vector<Point> convexHull(std::vector<Point> pts);
std::vector<Polygon> convexDifference(const Polygon &a, const Polygon &b);

}

#endif