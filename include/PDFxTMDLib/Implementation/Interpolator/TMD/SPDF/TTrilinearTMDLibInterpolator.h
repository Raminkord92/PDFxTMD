#pragma once

#include "PDFxTMDLib/Implementation/Reader/TMD/SPDF/TDefaultLHAPDF_TMDReader.h"
#include "TrilinearGrid.h"

namespace PDFxTMD
{
template <class ReaderType>
class TTrilinearTMDLibInterpolator
    : public detail::TrilinearGrid<TTrilinearTMDLibInterpolator<ReaderType>, ReaderType,
                                   detail::TMDLayout::KtXMu>
{
};
} // namespace PDFxTMD
