#include "CLHAPDFBilinearInterpolator.h"
#include <cmath>

namespace PDFxTMD
{
namespace detail
{
struct BilinearCell
{
    size_t ix, iq;
    double tx, tq;

    BilinearCell(const DefaultAllFlavorShape &grid, double x, double q2)
        : ix(indexbelow(x, grid.x_vec)), iq(indexbelow(q2, grid.mu2_vec)),
          tx((std::log(x) - grid.log_x_vec[ix]) / (grid.log_x_vec[ix + 1] - grid.log_x_vec[ix])),
          tq((std::log(q2) - grid.log_mu2_vec[iq]) /
             (grid.log_mu2_vec[iq + 1] - grid.log_mu2_vec[iq]))
    {
    }

    double evaluate(const DefaultAllFlavorShape &grid, PartonFlavor flavor) const
    {
        const int column = grid.get_pid(flavor);
        if (column < 0)
            return 0.0;
        const double a = grid.xf(ix, iq, column);
        const double b = grid.xf(ix, iq + 1, column);
        const double lo = a + tx * (grid.xf(ix + 1, iq, column) - a);
        const double hi = b + tx * (grid.xf(ix + 1, iq + 1, column) - b);
        return lo + tq * (hi - lo);
    }
};
} // namespace detail

template <class ReaderType>
void CLHAPDFBilinearInterpolator<ReaderType>::initialize(const IReader<ReaderType> *reader)
{
    m_reader = reader;
    m_Shape = reader->getData();
}

template <class ReaderType>
const IReader<ReaderType> *CLHAPDFBilinearInterpolator<ReaderType>::getReader() const
{
    return m_reader;
}

template <class ReaderType>
void CLHAPDFBilinearInterpolator<ReaderType>::interpolate(
    double x, double mu2, std::array<double, DEFAULT_TOTAL_PDFS> &output) const
{
    const detail::BilinearCell cell(m_Shape, x, mu2);
    for (size_t i = 0; i < output.size(); ++i)
        output[i] = cell.evaluate(m_Shape, standardPartonFlavors[i]);
}

template <class ReaderType>
double CLHAPDFBilinearInterpolator<ReaderType>::interpolate(PartonFlavor flavor, double x,
                                                            double mu2) const
{
    return detail::BilinearCell(m_Shape, x, mu2).evaluate(m_Shape, flavor);
}
} // namespace PDFxTMD
