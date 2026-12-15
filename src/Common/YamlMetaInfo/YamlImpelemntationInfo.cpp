#include "PDFxTMDLib/Common/YamlMetaInfo/PDFMetadata.h"
#include <PDFxTMDLib/Common/ConfigWrapper.h>
#include <PDFxTMDLib/Common/YamlMetaInfo/YamlImpelemntationInfo.h>

namespace PDFxTMD
{
std::pair<std::optional<YamlImpelemntationInfo>, ErrorType> YamlImpelemntationInfoReader(
    const std::string &yamlInfoPath)
{
    ConfigWrapper config;
    if (!config.loadFromFile(yamlInfoPath, ConfigWrapper::Format::YAML))
        return {std::nullopt, ErrorType::FILE_NOT_FOUND};
    return detail::parseImplementation(config);
}

std::pair<std::optional<YamlImpelemntationInfo>, ErrorType> detail::parseImplementation(
    const ConfigWrapper &config)
{
    YamlImpelemntationInfo output;
    auto [reader, errorReader] = config.get<std::string>("Reader");
    if (errorReader == ErrorType::None)
    {
        output.reader = *reader;
    }
    auto [interpolator, errorInterpolator] = config.get<std::string>("Interpolator");
    if (errorInterpolator == ErrorType::None)
    {
        output.interpolator = *interpolator;
    }
    auto [extrapolator_, errExtrapolator] = config.get<std::string>("Extrapolator");
    if (errExtrapolator == ErrorType::None)
    {
        output.extrapolator = *extrapolator_;
    }
    return {output, ErrorType::None};
}
} // namespace PDFxTMD