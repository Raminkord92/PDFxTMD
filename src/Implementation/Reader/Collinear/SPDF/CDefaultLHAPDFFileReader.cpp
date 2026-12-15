#include "PDFxTMDLib/Common/YamlMetaInfo/PDFMetadata.h"
#include "PDFxTMDLib/Implementation/Reader/Collinear/SPDF/CDefaultLHAPDFFileReader.h"
#include "PDFxTMDLib/Common/Exception.h"
#include "PDFxTMDLib/Common/PartonUtils.h"
#include "PDFxTMDLib/Common/YamlMetaInfo/YamlStandardPDFInfo.h"
#include <fstream>
#include <string>

namespace PDFxTMD
{

std::vector<double> CDefaultLHAPDFFileReader::getValues(PhaseSpaceComponent comp) const
{
    std::vector<double> output;
    switch (comp)
    {
    case PhaseSpaceComponent::X:
        output = m_pdfShape_flat.x_vec;
        break;
    case PhaseSpaceComponent::Q2:
        output = m_pdfShape_flat.mu2_vec;
        break;
    default:
        throw NotSupportError("undefined Phase space component requested");
    }
    return output;
}

std::pair<double, double> CDefaultLHAPDFFileReader::getBoundaryValues(
    PhaseSpaceComponent comp) const
{
    switch (comp)
    {
    case PhaseSpaceComponent::X:
        return m_xMinMax;

    case PhaseSpaceComponent::Q2:
        return m_q2MinMax;

    default:
        throw NotSupportError("undefined Phase space component requested");
    }
}

void CDefaultLHAPDFFileReader::read(const std::string &pdfName, int setNumber)
{
    const detail::PDFMetadata metadata(pdfName);
    readGrid(metadata.memberPath(setNumber), metadata.standard);
}

void CDefaultLHAPDFFileReader::readGrid(
    const std::string &path, const YamlStandardTMDInfo &)
{
    // A reader instance may be reused for multiple members/sets.
    // Reset all accumulated state before starting a new parse.
    m_pdfShape.clear();
    m_pdfShape_flat = DefaultAllFlavorShape{};
    m_mu2CompTotal.clear();
    m_blockNumber = 0;
    m_blockLine = 0;
    m_xMinMax = {};
    m_q2MinMax = {};

    std::ifstream file(path);
    if (!file.is_open())
    {
        throw PDFxTMD::FileLoadException("Unable to open file: " + path);
    }

    std::string line;
    while (std::getline(file, line))
    {
        if (isComment(line) || line.empty())
            continue;

        if (isBlockSeparator(line))
        {
            m_blockNumber++;
            m_blockLine = 0;
            if (m_blockNumber > 0)
            {
                // Pre-allocate with typical sizes
                DefaultAllFlavorShape data_;
                data_.log_x_vec.reserve(100);
                data_.log_mu2_vec.reserve(50);
                data_.x_vec.reserve(100);
                data_.mu2_vec.reserve(50);
                m_pdfShape.emplace_back(data_);
            }
            continue;
        }

        if (m_blockNumber == 0)
            continue;

        processDataLine(line, m_pdfShape[m_blockNumber - 1]);
        m_blockLine++;
    }
    // Remove any shape elements that have zero flavors
    m_pdfShape.erase(
        std::remove_if(m_pdfShape.begin(), m_pdfShape.end(),
                       [](const DefaultAllFlavorShape &shape) { return shape._pids.empty(); }),
        m_pdfShape.end());

    if (m_pdfShape.empty())
    {
        throw InvalidFormatException("PDF grid contains no valid data blocks");
    }

    for (const auto &pdfData_ : m_pdfShape)
    {
        const size_t expectedValues = pdfData_.x_vec.size() * pdfData_.mu2_vec.size();
        for (int pid : pdfData_._pids)
        {
            const auto it = pdfData_.grids.find(static_cast<PartonFlavor>(pid));
            if (it == pdfData_.grids.end() || it->second.size() != expectedValues)
            {
                throw InvalidFormatException(
                    "PDF grid contains an incomplete flavor table for PID " +
                    std::to_string(pid));
            }
        }
    }

    auto &flat = m_pdfShape_flat;
    flat.x_vec = m_pdfShape.front().x_vec;
    for (const auto &block : m_pdfShape)
    {
        if (block.x_vec != flat.x_vec)
            throw InvalidFormatException("Inconsistent x knots across PDF subgrids");
        m_mu2CompTotal.insert(m_mu2CompTotal.end(), block.mu2_vec.begin(), block.mu2_vec.end());
        for (int pid : block._pids)
        {
            if (std::find(flat._pids.begin(), flat._pids.end(), pid) == flat._pids.end())
                flat._pids.push_back(pid);
        }
    }
    flat.mu2_vec = m_mu2CompTotal;
    flat.initPidLookup();
    flat.finalizeXP2();
    flat.grids_flat.assign(flat.n_xs * flat.stride_ix, 0.0);

    // Copy by position, not by Q² value. Adjacent blocks can store different
    // limits at the same threshold. Absent flavors stay zero in each block.
    size_t qOffset = 0;
    for (const auto &block : m_pdfShape)
    {
        const size_t nq = block.mu2_vec.size();
        for (size_t column = 0; column < flat.n_flavors; ++column)
        {
            const auto it = block.grids.find(static_cast<PartonFlavor>(flat._pids[column]));
            if (it == block.grids.end())
                continue;
            const auto &values = it->second;
            for (size_t ix = 0; ix < flat.n_xs; ++ix)
            {
                const size_t base = ix * flat.stride_ix + qOffset * flat.stride_iq2 + column;
                for (size_t iq = 0; iq < nq; ++iq)
                    flat.grids_flat[base + iq * flat.stride_iq2] = values[ix * nq + iq];
            }
        }
        qOffset += nq;
    }
    // After processing all data, set the boundary values once.
    // m_pdfShape was validated as non-empty above.
    const auto &x_vec_ = m_pdfShape.front().x_vec;
    if (!x_vec_.empty())
    {
        m_xMinMax = {x_vec_.front(), x_vec_.back()};
    }

    if (!m_mu2CompTotal.empty())
    {
        m_q2MinMax = {m_mu2CompTotal.front(), m_mu2CompTotal.back()};
    }
    m_mu2CompTotal.clear();
    m_pdfShape.clear();
}

DefaultAllFlavorShape CDefaultLHAPDFFileReader::getData() const
{
    return m_pdfShape_flat;
}

void CDefaultLHAPDFFileReader::readXKnots(NumParser &parser, DefaultAllFlavorShape &data)
{
    double value;
    while (parser.hasMore())
    {
        if (!(parser >> value))
            throw std::runtime_error("Invalid grid knot");
        data.x_vec.emplace_back(value);
    }

    if (data.x_vec.size() < 2)
    {
        throw std::runtime_error("At least two x knots are required in each grid block");
    }
}

void CDefaultLHAPDFFileReader::readQ2Knots(NumParser &parser, DefaultAllFlavorShape &data)
{
    double value;
    while (parser.hasMore())
    {
        if (!(parser >> value))
            throw std::runtime_error("Invalid grid knot");
        data.mu2_vec.emplace_back(value * value); // Store Q²
    }

    if (data.mu2_vec.size() < 2)
    {
        throw std::runtime_error("At least two Q² knots are required in each grid block");
    }
}

void CDefaultLHAPDFFileReader::readParticleIds(NumParser &parser, DefaultAllFlavorShape &data)
{
    int id;
    while (parser.hasMore())
    {
        if (!(parser >> id))
            throw std::runtime_error("Invalid particle ID");
        if (std::find(data._pids.begin(), data._pids.end(), id) == data._pids.end())
        {
            data._pids.emplace_back(id);
        }
    }

    if (data._pids.empty())
    {
        throw std::runtime_error("No particle IDs found in grid");
    }
    size_t gridSize = data.x_vec.size() * data.mu2_vec.size();
    for (const auto &flavor : data._pids)
    {
        data.grids[static_cast<PartonFlavor>(flavor)].reserve(
            data.grids[static_cast<PartonFlavor>(flavor)].size() + gridSize);
    }
}

void CDefaultLHAPDFFileReader::readValues(NumParser &parser, DefaultAllFlavorShape &data)
{
    double value;
    while (parser.hasMore())
    {
        for (auto flavor : data._pids)
        {
            if (!(parser >> value))
                throw std::runtime_error("Invalid or incomplete flavor row");
            data.grids[static_cast<PartonFlavor>(flavor)].push_back(value);
        }
    }
}

void CDefaultLHAPDFFileReader::processDataLine(const std::string &line, DefaultAllFlavorShape &data)
{
    NumParser parser(line);

    try
    {
        switch (m_blockLine)
        {
        case 0:
            readXKnots(parser, data);
            break;
        case 1:
            readQ2Knots(parser, data);
            break;
        case 2:
            readParticleIds(parser, data);
            break;
        default:
            readValues(parser, data);
            break;
        }
    }
    catch (const std::exception &e)
    {
        throw std::runtime_error("Error in block " + std::to_string(m_blockNumber) + ", line " +
                                 std::to_string(m_blockLine) + ": " + e.what());
    }
}

} // namespace PDFxTMD
