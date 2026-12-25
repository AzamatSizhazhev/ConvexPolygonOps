#ifndef CONVEX_OPS_H
#define CONVEX_OPS_H

#include <vector>

namespace geometry {

struct Point {
    double x = 0;
    double y = 0;
};

std::vector<Point> convexHull(std::vector<Point> pts);
std::vector<Point> convexIntersection(const std::vector<Point> &a, const std::vector<Point> &b);

}

#endif