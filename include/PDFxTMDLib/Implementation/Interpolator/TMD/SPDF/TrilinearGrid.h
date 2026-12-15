#pragma once

#include "PDFxTMDLib/Common/SPDF/AllFlavorsShape.h"
#include "PDFxTMDLib/Interface/SPDF/ITMDInterpolator.h"
#include <limits>
#include <stdexcept>

namespace PDFxTMD::detail
{
// A cell is local to one query. All flavors use the same eight corners.
struct TrilinearCell
{
    struct Axis
    {
        size_t index;
        double lowerWeight;

        static Axis locate(const std::vector<double> &knots, double value)
        {
            if (knots.size() == 1 || value <= knots.front())
                return {0, 1.0};
            if (value >= knots.back())
                return {knots.size() - 2, 0.0};
            const size_t i = indexbelow(value, knots);
            return {i, (knots[i + 1] - value) / (knots[i + 1] - knots[i])};
        }
    };

    size_t offsets[8];
    double weights[8];
    size_t count = 0;

    TrilinearCell(const std::vector<double> &first, double a,
                  const std::vector<double> &second, double b,
                  const std::vector<double> &third, double c)
    {
        const auto i = Axis::locate(first, a);
        const auto j = Axis::locate(second, b);
        const auto k = Axis::locate(third, c);
        // Keep mlinterp's corner order and cutoff, including singleton axes.
        for (unsigned mask = 0; mask < 8; ++mask)
        {
            const double weight = ((mask & 1) ? i.lowerWeight : 1 - i.lowerWeight) *
                                  ((mask & 2) ? j.lowerWeight : 1 - j.lowerWeight) *
                                  ((mask & 4) ? k.lowerWeight : 1 - k.lowerWeight);
            if (weight > std::numeric_limits<double>::epsilon())
            {
                const size_t row = (i.index + !(mask & 1)) * second.size() + j.index + !(mask & 2);
                offsets[count] = row * third.size() + k.index + !(mask & 4);
                weights[count++] = weight;
            }
        }
    }

    double evaluate(const std::vector<double> &values, double kt2) const
    {
        double result = 0;
        for (size_t corner = 0; corner < count; ++corner)
            result += weights[corner] * values[offsets[corner]];
        return result < 0 ? 0 : result / kt2;
    }
};

enum class TMDLayout { XKtMu, KtXMu };

template <class Derived, class Reader, TMDLayout Layout>
class TrilinearGrid : public ITMDInterpolator<Derived, Reader>
{
  public:
    void initialize(const IReader<Reader> *reader)
    {
        m_reader = reader;
        m_shape = reader->getData();
        const size_t size = m_shape.log_x_vec.size() * m_shape.log_kt2_vec.size() *
                            m_shape.log_mu2_vec.size();
        if (!size)
            throw std::runtime_error("Empty TMD grid");
        for (const auto &entry : m_shape.grids)
            if (entry.second.size() != size)
                throw std::runtime_error("Invalid TMD flavor table size");
    }

    double interpolate(PartonFlavor flavor, double x, double kt2, double mu2) const
    {
        return evaluate(cell(x, kt2, mu2), flavor, kt2);
    }

    void interpolate(double x, double kt2, double mu2,
                     std::array<double, DEFAULT_TOTAL_PDFS> &output) const
    {
        const auto query = cell(x, kt2, mu2);
        for (size_t i = 0; i < output.size(); ++i)
            output[i] = evaluate(query, standardPartonFlavors[i], kt2);
    }

    const IReader<Reader> *getReader() const { return m_reader; }

  private:
    TrilinearCell cell(double x, double kt2, double mu2) const
    {
        if constexpr (Layout == TMDLayout::KtXMu)
            return {m_shape.log_kt2_vec, std::log(kt2), m_shape.log_x_vec, std::log(x),
                    m_shape.log_mu2_vec, std::log(mu2)};
        else
            return {m_shape.log_x_vec, std::log(x), m_shape.log_kt2_vec, std::log(kt2),
                    m_shape.log_mu2_vec, std::log(mu2)};
    }

    double evaluate(const TrilinearCell &query, PartonFlavor flavor, double kt2) const
    {
        const auto &grids = m_shape.grids;
        auto it = grids.find(flavor);
        if (it == grids.end() && (flavor == PartonFlavor::gNS || flavor == PartonFlavor::g))
            it = grids.find(flavor == PartonFlavor::gNS ? PartonFlavor::g : PartonFlavor::gNS);
        return it == grids.end() ? 0.0 : query.evaluate(it->second, kt2);
    }

    const IReader<Reader> *m_reader = nullptr;
    DefaultAllFlavorTMDShape m_shape;
};
} // namespace PDFxTMD::detail
