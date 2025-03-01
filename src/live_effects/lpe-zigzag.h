#include "live_effects/effect.h"
#include "live_effects/parameter/parameter.h"  // Only needed header
#include "live_effects/parameter/bool.h"

namespace Inkscape {
namespace LivePathEffect {

class LPEZigZag : public Effect {
public:
    LPEZigZag(LivePathEffectObject *lpeobject);
    ~LPEZigZag() override;

    void doEffect(SPCurve *curve) override;
    void resetDefaults(SPItem const* item) override;

    Parameter<int> subdivisions;
    Parameter<double> offset;
    BoolParam is_absolute;

private:
    Geom::Point computeNormal(const std::vector<Geom::Point> &nodes, size_t i) const;
    double getTotalLength(const Geom::PathVector &pathv) const;

    LPEZigZag(const LPEZigZag&) = delete;
    LPEZigZag& operator=(const LPEZigZag&) = delete;
};

} // namespace LivePathEffect
} // namespace Inkscape

#endif // INKSCAPE_LPE_ZIGZAG_H