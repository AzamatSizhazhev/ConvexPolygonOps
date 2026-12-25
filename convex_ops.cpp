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

static double orient(const Point &a, const Point &b, const Point &c)
{
    return cross(a, b, c);
}

static double segIntersectParam(const Point &a, const Point &b, const Point &c, const Point &d, Point &out)
{
    Point r{b.x - a.x, b.y - a.y};
    Point s{d.x - c.x, d.y - c.y};
    double rxs = r.x * s.y - r.y * s.x;
    if (std::fabs(rxs) < 1e-12) return -1.0;

    Point qp{c.x - a.x, c.y - a.y};
    double t = (qp.x * s.y - qp.y * s.x) / rxs;
    double u = (qp.x * r.y - qp.y * r.x) / rxs;
    if (t >= -1e-9 && t <= 1.0 + 1e-9 && u >= -1e-9 && u <= 1.0 + 1e-9) {
        out = {a.x + t * r.x, a.y + t * r.y};
        return t;
    }
    return -1.0;
}

static void splitEdges(Polygon &poly, const Polygon &other)
{
    Polygon result;
    for (size_t i = 0; i < poly.size(); ++i) {
        Point a = poly[i];
        Point b = poly[(i + 1) % poly.size()];
        std::vector<std::pair<double, Point>> cuts;
        cuts.push_back({0.0, a});

        for (size_t j = 0; j < other.size(); ++j) {
            Point c = other[j];
            Point d = other[(j + 1) % other.size()];
            Point ip;
            double t = segIntersectParam(a, b, c, d, ip);
            if (t > 1e-9 && t < 1.0 - 1e-9)
                cuts.push_back({t, ip});
        }

        std::sort(cuts.begin(), cuts.end(), [](auto &p, auto &q) { return p.first < q.first; });
        for (const auto &c : cuts) result.push_back(c.second);
    }
    poly = result;
}

static Point midpoint(const Point &a, const Point &b)
{
    return {(a.x + b.x) * 0.5, (a.y + b.y) * 0.5};
}

static bool pointInPolygon(const Point &p, const Polygon &poly)
{
    bool inside = false;
    for (size_t i = 0, j = poly.size() - 1; i < poly.size(); j = i++) {
        const Point &a = poly[i];
        const Point &b = poly[j];
        bool intersect = ((a.y > p.y) != (b.y > p.y)) &&
                         (p.x < (b.x - a.x) * (p.y - a.y) / (b.y - a.y + 1e-30) + a.x);
        if (intersect) inside = !inside;
    }
    return inside;
}

static bool pointOnSegment(const Point &p, const Point &a, const Point &b)
{
    double c = cross(a, b, p);
    if (std::fabs(c) > 1e-7) return false;
    double minX = std::min(a.x, b.x) - 1e-7, maxX = std::max(a.x, b.x) + 1e-7;
    double minY = std::min(a.y, b.y) - 1e-7, maxY = std::max(a.y, b.y) + 1e-7;
    return p.x >= minX && p.x <= maxX && p.y >= minY && p.y <= maxY;
}

struct Edge {
    Point a, b;
};

static Polygon buildUnionBoundary(const Polygon &a, const Polygon &b)
{
    Polygon pa = a, pb = b;
    splitEdges(pa, b);
    splitEdges(pb, a);

    std::vector<Edge> allEdges;
    for (size_t i = 0; i < pa.size(); ++i)
        allEdges.push_back({pa[i], pa[(i + 1) % pa.size()]});
    for (size_t i = 0; i < pb.size(); ++i)
        allEdges.push_back({pb[i], pb[(i + 1) % pb.size()]});

    std::vector<Edge> keep;
    for (const Edge &e : allEdges) {
        Point mid = midpoint(e.a, e.b);

        bool inA = pointInPolygon(mid, a);
        bool inB = pointInPolygon(mid, b);

        bool onBoundaryA = false;
        for (size_t i = 0; i < a.size(); ++i)
            if (pointOnSegment(mid, a[i], a[(i + 1) % a.size()])) onBoundaryA = true;
        bool onBoundaryB = false;
        for (size_t i = 0; i < b.size(); ++i)
            if (pointOnSegment(mid, b[i], b[(i + 1) % b.size()])) onBoundaryB = true;

        // Ребро остаётся, если середина не внутри другого многоугольника
        // (внутри и не на границе).
        bool insideA = inA && !onBoundaryA;
        bool insideB = inB && !onBoundaryB;

        if (!insideA && !insideB)
            keep.push_back(e);
    }

    if (keep.empty()) return {};

    // Собираем рёбра в один или несколько контуров; для выпуклых многоугольников
    // объединение даёт один контур.
    Polygon loop;
    Edge cur = keep[0];
    loop.push_back(cur.a);
    loop.push_back(cur.b);
    keep.erase(keep.begin());

    bool progress = true;
    while (!keep.empty() && progress) {
        progress = false;
        for (size_t i = 0; i < keep.size(); ++i) {
            if (eq(loop.back(), keep[i].a)) {
                loop.push_back(keep[i].b);
                keep.erase(keep.begin() + i);
                progress = true;
                break;
            }
            if (eq(loop.back(), keep[i].b)) {
                loop.push_back(keep[i].a);
                keep.erase(keep.begin() + i);
                progress = true;
                break;
            }
        }
    }

    if (loop.size() > 1 && eq(loop.front(), loop.back()))
        loop.pop_back();

    return loop;
}

Polygon convexUnion(const Polygon &a, const Polygon &b)
{
    if (a.empty()) return b;
    if (b.empty()) return a;
    return buildUnionBoundary(a, b);
}

}