#pragma once
#include "PDFxTMDLib/Common/DPD/UnequalScaleGrid.h"
#include "PDFxTMDLib/Common/NumParser.h"
#include "PDFxTMDLib/Interface/IReader.h"
#include <map>

namespace PDFxTMD
{
struct YamlStandardTMDInfo;

class CDefaultDPDReader : public IReader<CDefaultDPDReader>
{
  public:
    void read(const std::string &pdfName, int setNumber);
    void readGrid(const std::string &path, const YamlStandardTMDInfo &info);
    UnEqualScaleGridData getData() const;
    std::vector<double> getValues(PhaseSpaceComponent comp) const;
    std::pair<double, double> getBoundaryValues(PhaseSpaceComponent comp) const;

  private:
    UnEqualScaleGridData m_gridData;
    std::pair<double, double> m_xMinMax;
    std::pair<double, double> m_q2MinMax;
};

} // namespace PDFxTMD