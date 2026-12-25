#include "convex_ops.h"
#include <algorithm>
#include <cmath>

namespace geometry {

static double cross(const Point &o, const Point &a, const Point &b)
{
    return (a.x - o.x) * (b.y - o.y) - (a.y - o.y) * (b.x - o.x);
}

static bool eq(const Point &a, const Point &b)
{
    return std::fabs(a.x - b.x) < 1e-9 && std::fabs(a.y - b.y) < 1e-9;
}

std::vector<Point> convexHull(std::vector<Point> pts)
{
    std::sort(pts.begin(), pts.end(), [](const Point &a, const Point &b) {
        if (std::fabs(a.x - b.x) > 1e-9) return a.x < b.x;
        return a.y < b.y;
    });
    pts.erase(std::unique(pts.begin(), pts.end(), eq), pts.end());
    if (pts.size() <= 1) return pts;

    std::vector<Point> lower, upper;
    for (const Point &p : pts) {
        while (lower.size() >= 2 && cross(lower[lower.size() - 2], lower.back(), p) <= 1e-9)
            lower.pop_back();
        lower.push_back(p);
    }
    for (auto it = pts.rbegin(); it != pts.rend(); ++it) {
        const Point &p = *it;
        while (upper.size() >= 2 && cross(upper[upper.size() - 2], upper.back(), p) <= 1e-9)
            upper.pop_back();
        upper.push_back(p);
    }
    lower.pop_back();
    upper.pop_back();
    lower.insert(lower.end(), upper.begin(), upper.end());
    return lower;
}

static bool insideHalfPlane(const Point &p, const Point &a, const Point &b)
{
    return cross(a, b, p) >= -1e-9;
}

std::vector<Point> convexIntersection(const std::vector<Point> &subject, const std::vector<Point> &clip)
{
    if (subject.size() < 3 || clip.size() < 3) return {};
    std::vector<Point> output = subject;

    for (size_t i = 0; i < clip.size() && !output.empty(); ++i) {
        const Point &a = clip[i];
        const Point &b = clip[(i + 1) % clip.size()];
        std::vector<Point> input = output;
        output.clear();

        for (size_t j = 0; j < input.size(); ++j) {
            const Point &cur = input[j];
            const Point &prev = input[(j + input.size() - 1) % input.size()];
            bool curIn = insideHalfPlane(cur, a, b);
            bool prevIn = insideHalfPlane(prev, a, b);

            if (curIn) {
                if (!prevIn) {
                    double d1 = cross(a, b, prev);
                    double d2 = cross(a, b, cur);
                    double t = d1 / (d1 - d2);
                    output.push_back({prev.x + t * (cur.x - prev.x),
                                      prev.y + t * (cur.y - prev.y)});
                }
                output.push_back(cur);
            } else if (prevIn) {
                double d1 = cross(a, b, prev);
                double d2 = cross(a, b, cur);
                double t = d1 / (d1 - d2);
                output.push_back({prev.x + t * (cur.x - prev.x),
                                  prev.y + t * (cur.y - prev.y)});
            }
        }
    }
    return output;
}

}