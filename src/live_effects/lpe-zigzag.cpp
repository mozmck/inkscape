#include "lpe-zigzag.h"

#include <glibmm/i18n.h>
#include "helper/geom.h"  // For Geom::Point operations
#include "display/curve.h"
#include "2geom/path.h"
#include "2geom/bezier-utils.h"
#include "2geom/pathvector.h"
#include "2geom/point.h"


namespace Inkscape {
namespace LivePathEffect {

LPEZigZag::LPEZigZag(LivePathEffectObject *lpeobject)
    : Effect(lpeobject),
      subdivisions("subdivisions", _("Subdivisions"), 2, 1, 100, 1, 10),
      offset("offset", _("Offset"), 1.0, 0.0, 100.0, 0.1, 1.0),
      is_absolute("is_absolute", _("Absolute offset"), true)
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
        if (path.empty()) continue;
        total += path.length();
    }
    return total;
}

Geom::Point LPEZigZag::computeNormal(const std::vector<Geom::Point> &nodes, size_t i) const
{
    if (nodes.size() < 2 || i >= nodes.size()) 
        return Geom::Point(0, 0);

    Geom::Point dir;
    if (i == 0) {
        dir = nodes[1] - nodes[0];
    } else if (i == nodes.size() - 1) {
        dir = nodes[i] - nodes[i-1];
    } else {
        const Geom::Point prev_dir = nodes[i] - nodes[i-1];
        const Geom::Point next_dir = nodes[i+1] - nodes[i];
        dir = (prev_dir + next_dir) / 2;
    }

    return dir.isZero() ? Geom::Point(0,0) : dir.normalized().rot90();
}

void LPEZigZag::doEffect(SPCurve *curve)
{
    Geom::PathVector const original_pathv = curve->get_pathvector();
    if (original_pathv.empty()) return;

    Geom::PathVector result_pathv;
    const double total_length = getTotalLength(original_pathv);
    const double effective_offset = is_absolute.get_value() ? 
        offset.get_value() : 
        offset.get_value() * total_length;

    for (const auto &path : original_pathv) {
        if (path.empty()) continue;

        std::vector<Geom::Point> nodes;
        Geom::Path::const_iterator cit = path.begin();

        while (cit != path.end()) {
            const Geom::Curve &c = *cit;
            const int subdiv = subdivisions.get_value();
            std::vector<double> ts = {0.0};
            
            for (int i = 1; i <= subdiv; ++i) {
                ts.push_back(static_cast<double>(i) / (subdiv + 1));
            }
            ts.push_back(1.0);

            auto subdivided = c.subdivide(ts);
            for (const auto &segment : subdivided) {
                nodes.push_back(segment.initialPoint());
            }
            nodes.push_back(subdivided.back().finalPoint());

            ++cit;
        }

        if (path.closed() && !nodes.empty() && nodes.back() == path.initialPoint()) {
            nodes.pop_back();
        }

        std::vector<Geom::Point> modified_nodes;
        for (size_t i = 0; i < nodes.size(); ++i) {
            Geom::Point node = nodes[i];
            if (i % 2 == 1) { // Offset every other node
                const Geom::Point normal = computeNormal(nodes, i);
                if (!normal.isZero()) {
                    const double sign = ((i / 2) % 2 == 0) ? 1.0 : -1.0;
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
            if (path.closed()) {
                builder.closePath();
            }
            builder.flush();
        }
    }

    curve->set_pathvector(result_pathv);
}

// Register effect
LPEEffectRegister<LPEZigZag> zig_zag_effect("Zig-Zag", _("Zig-Zag"), "ZigZag");

} // namespace LivePathEffect
} // namespace Inkscape