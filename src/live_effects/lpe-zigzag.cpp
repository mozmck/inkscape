#include "lpe-zigzag.h"

#include "display/curve.h"
#include "2geom/path.h"
#include "2geom/bezier-utils.h"
#include "2geom/pathvector.h"
#include "2geom/point.h"

namespace Inkscape {
namespace LivePathEffect {

LPEZigZag::LPEZigZag(LivePathEffectObject *lpeobject)
    : Effect(lpeobject),
      subdivisions(2, 1, 100, "subdivisions", "Subdivisions"),
      offset(1.0, 0.0, 100.0, "offset", "Offset"),
      is_absolute(true, "is_absolute", "Absolute offset")
{
    registerParameter(&subdivisions);
    registerParameter(&offset);
    registerParameter(&is_absolute);
}

LPEZigZag::~LPEZigZag() = default;

void LPEZigZag::resetDefaults(SPItem *item)
{
    Effect::resetDefaults(item);
}

double LPEZigZag::getTotalLength(const Geom::PathVector &pathv) const
{
    double total = 0.0;
    for (const auto &path : pathv) {
        total += path.length();
    }
    return total;
}

Geom::Point LPEZigZag::computeNormal(const std::vector<Geom::Point> &nodes, size_t i) const
{
    if (nodes.size() < 2) return Geom::Point(0, 0);

    Geom::Point dir;
    if (i == 0) {
        dir = nodes[1] - nodes[0];
    } else if (i == nodes.size() - 1) {
        dir = nodes[i] - nodes[i-1];
    } else {
        Geom::Point prev_dir = nodes[i] - nodes[i-1];
        Geom::Point next_dir = nodes[i+1] - nodes[i];
        dir = (prev_dir + next_dir) / 2;
    }

    if (dir.isZero()) return Geom::Point(0, 0);

    dir = dir.normalized();
    return dir.rot90();
}

void LPEZigZag::doEffect(SPCurve *curve)
{
    Geom::PathVector const original_pathv = curve->get_pathvector();
    if (original_pathv.empty()) return;

    Geom::PathVector result_pathv;
    double total_length = getTotalLength(original_pathv);
    double effective_offset = is_absolute.get_value() ? 
        offset.get_value() : 
        offset.get_value() * total_length;

    for (const auto &path : original_pathv) {
        std::vector<Geom::Point> nodes;
        Geom::Path::const_iterator cit = path.begin();

        while (cit != path.end()) {
            Geom::Curve const &c = *cit;
            std::vector<double> ts = {0.0};
            for (int i = 1; i <= subdivisions.get_value(); ++i) {
                ts.push_back(static_cast<double>(i) / (subdivisions.get_value() + 1));
            }
            ts.push_back(1.0);

            auto subdivided = c.subdivide(ts);
            for (size_t i = 0; i < subdivided.size(); ++i) {
                nodes.push_back(subdivided[i].pointAt(0));
            }
            nodes.push_back(subdivided.back().pointAt(1));

            ++cit;
        }

        if (path.closed() && !nodes.empty() && nodes.back() == path.initialPoint()) {
            nodes.pop_back();
        }
    }

    std::vector<Geom::Point> modified_nodes;
    for (size_t i = 0; i < nodes.size(); ++i) {
        Geom::Point node = nodes[i];
        if (i % 2 == 1) { // Offset every other node
            Geom::Point normal = computeNormal(nodes, i);
            if (!normal.isZero()) {
                double sign = (i / 2) % 2 == 0 ? 1.0 : -1.0;
                node += normal * effective_offset * sign;
            }
        }
        modified_nodes.push_back(node);
    }

    if (!modified_nodes.empty()) {
        Geom::PathBuilder builder(result_pathv);
        builder.moveTo(modified_nodes[0]);
        for (size_t i = 1; i < modified_nodes.size(); ++i) {
            builder.lineTo(modified_nodes[i]);
        }
        if (original_pathv.front().closed()) {
            builder.closePath();
        }
        builder.flush();
    }

    curve->set_pathvector(result_pathv);
}

// Registration
LPEEffectRegister<LPEZigZag> zig_zag_effect("Zig-Zag", "Zig-Zag", "ZigZag");

} // namespace LivePathEffect
} // namespace Inkscape