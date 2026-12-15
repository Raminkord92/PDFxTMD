#include <PDFxTMDLib/Common/Exception.h>
#include <PDFxTMDLib/Common/PartonUtils.h>
#include <PDFxTMDLib/Uncertainty/ReplicasStdDevStrategy.h>
#include <cmath>
#include <limits>
#include <numeric>

namespace PDFxTMD
{
namespace
{
double replicaMean(const std::vector<double> &values, int count)
{
    if (count < 1 || static_cast<size_t>(count) >= values.size())
        throw InvalidInputError("Expected a nominal value and a complete replica sample");
    const auto first = values.begin() + 1;
    return std::accumulate(first, first + count, 0.0) / count;
}
} // namespace

void ReplicasStdDevStrategy::Uncertainty(const std::vector<double> &values,
                                         const int numCoreErrMember, const double,
                                         PDFUncertainty &uncertainty)
{
    const double mean = replicaMean(values, numCoreErrMember);
    double sum = 0.0;
    for (int i = 1; i <= numCoreErrMember; ++i)
    {
        const double diff = values[i] - mean;
        sum += diff * diff;
    }
    const double sd = numCoreErrMember > 1 ? std::sqrt(sum / (numCoreErrMember - 1)) : 0.0;
    uncertainty.central = mean;
    uncertainty.errplus = uncertainty.errminus = uncertainty.errsymm = sd;
}

double ReplicasStdDevStrategy::Correlation(const std::vector<double> &valuesA,
                                           const std::vector<double> &valuesB,
                                           const int numCoreErrMember)
{
    const double meanA = replicaMean(valuesA, numCoreErrMember);
    const double meanB = replicaMean(valuesB, numCoreErrMember);
    if (numCoreErrMember == 1)
        return 0.0;

    double aa = 0.0, bb = 0.0, ab = 0.0;
    for (int i = 1; i <= numCoreErrMember; ++i)
    {
        const double a = valuesA[i] - meanA;
        const double b = valuesB[i] - meanB;
        aa += a * a;
        bb += b * b;
        ab += a * b;
    }
    if (aa == 0.0 || bb == 0.0)
        return std::numeric_limits<double>::quiet_NaN();
    return ab / (std::sqrt(aa) * std::sqrt(bb));
}
} // namespace PDFxTMD
