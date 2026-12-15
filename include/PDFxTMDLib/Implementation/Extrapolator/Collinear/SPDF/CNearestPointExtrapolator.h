// This file is based on the LHAPDF code
#pragma once

#include "PDFxTMDLib/Common/PDFUtils.h"
#include "PDFxTMDLib/Interface/SPDF/IcPDFExtrapolator.h"
#include <algorithm>
#include <utility>

namespace PDFxTMD
{
template <typename Interpolator>
class CNearestPointExtrapolator
    : public IcAdvancedPDFExtrapolator<CNearestPointExtrapolator<Interpolator>>
{
  public:
    void setInterpolator(const Interpolator *interpolator)
    {
        m_interpolator = interpolator;
    }

    double extrapolate(PartonFlavor flavor, double x, double mu2) const
    {
        const auto [cx, cq] = closestPoint(x, mu2);
        return m_interpolator->interpolate(flavor, cx, cq);
    }

    void extrapolate(double x, double mu2, std::array<double, DEFAULT_TOTAL_PDFS> &output) const
    {
        const auto [cx, cq] = closestPoint(x, mu2);
        m_interpolator->interpolate(cx, cq, output);
    }

  private:
    // Only out-of-range coordinates need replacing. Their nearest knots
    // are always endpoints, so no search or copy of either axis is needed.
    std::pair<double, double> closestPoint(double x, double mu2) const
    {
        const auto *reader = m_interpolator->getReader();
        const auto [xmin, xmax] = reader->getBoundaryValues(PhaseSpaceComponent::X);
        const auto [qmin, qmax] = reader->getBoundaryValues(PhaseSpaceComponent::Q2);
        return {std::clamp(x, xmin, xmax), std::clamp(mu2, qmin, qmax)};
    }

    const Interpolator *m_interpolator = nullptr;
};
} // namespace PDFxTMD
