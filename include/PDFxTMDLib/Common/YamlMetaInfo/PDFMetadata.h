#pragma once

#include "PDFxTMDLib/Common/YamlMetaInfo/YamlCouplingInfo.h"
#include "PDFxTMDLib/Common/YamlMetaInfo/YamlErrorInfo.h"
#include "PDFxTMDLib/Common/YamlMetaInfo/YamlImpelemntationInfo.h"
#include "PDFxTMDLib/Common/YamlMetaInfo/YamlStandardPDFInfo.h"

namespace PDFxTMD::detail
{
// The public path-based readers delegate to these same in-memory parsers.
std::pair<std::optional<YamlStandardTMDInfo>, ErrorType> parseStandard(const ConfigWrapper &config);
std::pair<std::optional<YamlImpelemntationInfo>, ErrorType> parseImplementation(
    const ConfigWrapper &config);
std::pair<std::optional<YamlErrorInfo>, ErrorType> parseError(const ConfigWrapper &config);
std::pair<std::optional<YamlCouplingInfo>, ErrorType> parseCoupling(const ConfigWrapper &config);

// One snapshot per construction. All members of a PDFSet use the same search
// path and parsed YAML. Independent loads see changes to files and directories.
struct PDFMetadata
{
    PDFMetadata() = default;
    explicit PDFMetadata(const std::string &setName);
    std::string memberPath(int member) const;

    std::string name;
    ConfigWrapper config;
    YamlStandardTMDInfo standard{};
    YamlImpelemntationInfo implementation;

  private:
    std::vector<std::string> paths;
};
} // namespace PDFxTMD::detail
