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

        std::sort(cuts.begin(), cuts.end(), [](const auto &p, const auto &q) { return p.first < q.first; });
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

static std::vector<Polygon> buildDifference(const Polygon &a, const Polygon &b)
{
    if (a.size() < 3) return {};
    if (b.size() < 3) return {a};

    Polygon pa = a, pb = b;
    splitEdges(pa, b);
    splitEdges(pb, a);

    std::vector<Edge> kept;

    for (size_t i = 0; i < pa.size(); ++i) {
        Point p1 = pa[i];
        Point p2 = pa[(i + 1) % pa.size()];
        Point mid = midpoint(p1, p2);

        bool inB = pointInPolygon(mid, b);
        bool onB = false;
        for (size_t j = 0; j < b.size(); ++j)
            if (pointOnSegment(mid, b[j], b[(j + 1) % b.size()])) { onB = true; break; }

        if (!inB && !onB)
            kept.push_back({p1, p2});
    }

    for (size_t i = 0; i < pb.size(); ++i) {
        Point p1 = pb[i];
        Point p2 = pb[(i + 1) % pb.size()];
        Point mid = midpoint(p1, p2);

        bool inA = pointInPolygon(mid, a);
        bool onA = false;
        for (size_t j = 0; j < a.size(); ++j)
            if (pointOnSegment(mid, a[j], a[(j + 1) % a.size()])) { onA = true; break; }

        if (inA && !onA)
            kept.push_back({p2, p1});
    }

    if (kept.empty()) return {};

    std::vector<Polygon> loops;
    std::vector<bool> used(kept.size(), false);

    for (size_t start = 0; start < kept.size(); ++start) {
        if (used[start]) continue;
        Polygon loop;
        loop.push_back(kept[start].a);
        loop.push_back(kept[start].b);
        used[start] = true;

        bool progress = true;
        while (progress) {
            progress = false;
            for (size_t i = 0; i < kept.size(); ++i) {
                if (used[i]) continue;
                if (eq(loop.back(), kept[i].a)) {
                    loop.push_back(kept[i].b);
                    used[i] = true;
                    progress = true;
                    break;
                }
                if (eq(loop.back(), kept[i].b)) {
                    loop.push_back(kept[i].a);
                    used[i] = true;
                    progress = true;
                    break;
                }
            }
        }

        if (loop.size() > 1 && eq(loop.front(), loop.back()))
            loop.pop_back();

        if (loop.size() >= 3)
            loops.push_back(loop);
    }

    return loops;
}

std::vector<Polygon> convexDifference(const Polygon &a, const Polygon &b)
{
    if (a.size() < 3) return {};
    if (b.size() < 3) return {a};
    return buildDifference(a, b);
}

}