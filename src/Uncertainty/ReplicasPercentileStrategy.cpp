#include <PDFxTMDLib/Common/Exception.h>
#include <PDFxTMDLib/Common/PartonUtils.h>
#include <PDFxTMDLib/Uncertainty/ReplicasPercentileStrategy.h>
#include <PDFxTMDLib/Uncertainty/ReplicasStdDevStrategy.h>
#include <algorithm>
#include <cmath>

namespace PDFxTMD
{
void ReplicasPercentileStrategy::Uncertainty(const std::vector<double> &values,
                                             const int numCoreErrMember, const double cl,
                                             PDFUncertainty &uncertainty)
{
    if (numCoreErrMember < 1 || static_cast<size_t>(numCoreErrMember) >= values.size())
        throw InvalidInputError("Expected a nominal value and a complete replica sample");
    if (!(cl >= 0.0 && cl <= 1.0))
        throw InvalidInputError("Replica confidence level must be in [0,1]");

    // LHAPDF 6.5.6 convention. Only the core replicas define the distribution.
    const auto first = values.begin() + 1;
    std::vector<double> sample(first, first + numCoreErrMember);
    std::sort(sample.begin(), sample.end());
    const size_t last = sample.size() - 1;
    const auto quantile = [&](double rank) {
        const auto lo = static_cast<size_t>(rank);
        const auto hi = std::min(lo + 1, last);
        const double fraction = rank - lo;
        return (1.0 - fraction) * sample[lo] + fraction * sample[hi];
    };
    const double tail = 0.5 * (1.0 - cl) * last;
    uncertainty.central = quantile(0.5 * last);
    uncertainty.errplus = quantile(last - tail) - uncertainty.central;
    uncertainty.errminus = uncertainty.central - quantile(tail);
    uncertainty.errsymm = 0.5 * (uncertainty.errplus + uncertainty.errminus);
}

double ReplicasPercentileStrategy::Correlation(const std::vector<double> &valuesA,
                                               const std::vector<double> &valuesB,
                                               const int numCoreErrMember)
{
    // Pearson correlation is independent of the requested uncertainty interval.
    return ReplicasStdDevStrategy().Correlation(valuesA, valuesB, numCoreErrMember);
}
} // namespace PDFxTMD
