#pragma once

#include "PDFxTMDLib/Implementation/Reader/TMD/SPDF/TDefaultLHAPDF_TMDReader.h"
#include "TrilinearGrid.h"

namespace PDFxTMD
{
template <class ReaderType>
class TTrilinearInterpolator
    : public detail::TrilinearGrid<TTrilinearInterpolator<ReaderType>, ReaderType,
                                   detail::TMDLayout::XKtMu>
{
};
} // namespace PDFxTMD
