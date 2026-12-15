#include "PDFxTMDLib/Common/YamlMetaInfo/PDFMetadata.h"
#include <PDFxTMDLib/Common/Logger.h>
#include <PDFxTMDLib/Common/YamlMetaInfo/YamlStandardPDFInfo.h>
#include <iostream>

namespace PDFxTMD
{
std::pair<std::optional<YamlStandardTMDInfo>, ErrorType> YamlStandardPDFInfoReader(
    const std::string &yamlInfoPath)
{
    ConfigWrapper config;
    if (!config.loadFromFile(yamlInfoPath, ConfigWrapper::Format::YAML))
        return {std::nullopt, ErrorType::FILE_NOT_FOUND};
    return detail::parseStandard(config);
}

std::pair<std::optional<YamlStandardTMDInfo>, ErrorType> detail::parseStandard(
    const ConfigWrapper &config)
{
    ErrorType errTot = ErrorType::None;
    YamlStandardTMDInfo output;
    //////OrderQCD
    auto [orderQCD, errorOrderQCD] = config.get<int>("OrderQCD");
    if (errorOrderQCD != ErrorType::None)
    {
        PDFxTMDLOG << "[PDFxTMD][YamlInfoReader] OrderQCD not "
                      "found in yaml file"
                   << std::endl;
        return {std::nullopt, errorOrderQCD};
    }
    output.orderQCD = static_cast<OrderQCD>(*orderQCD);
    //////OrderQCD
    auto [SetDesc, errorSetDesc] = config.get<std::string>("SetDesc");
    if (errorSetDesc != ErrorType::None)
    {
        std::cout << "[PDFxTMD][YamlStandardPDFInfoReader] Format is not "
                     "found in yaml config file"
                  << std::endl;
        return {std::nullopt, errorSetDesc};
    }
    output.SetDesc = *SetDesc;
    //////OrderQCD
    auto [format, errorFormat] = config.get<std::string>("Format");
    if (errorFormat != ErrorType::None)
    {
        std::cout << "[PDFxTMD][YamlStandardPDFInfoReader] Format is not "
                     "found in yaml config file"
                  << std::endl;
        return {std::nullopt, errorFormat};
    }
    output.Format = *format;
    //////NumMembers
    auto [NumMembers, errorNumMembers] = config.get<int>("NumMembers");
    if (errorNumMembers != ErrorType::None)
    {
        PDFxTMDLOG << "[PDFxTMD][YamlInfoReader] NumMembers is not "
                      "found in yaml config file"
                   << std::endl;
        return {std::nullopt, errorNumMembers};
    }
    output.NumMembers = *NumMembers;
    //////flavors
    auto [Flavors, errorFlavors] = config.get<std::vector<int>>("Flavors");
    if (errorFlavors != ErrorType::None)
    {
        PDFxTMDLOG << "[PDFxTMD][YamlInfoReader] Flavors is not "
                      "found in yaml config file"
                   << std::endl;
        return {std::nullopt, errorFlavors};
    }
    output.Flavors = *Flavors;
    //////xMin
    auto [XMin, errorXMin] = config.get<double>("XMin");
    if (errorXMin != ErrorType::None)
    {
        PDFxTMDLOG << "[PDFxTMD][YamlInfoReader] XMin is not found "
                      "in yaml config file"
                   << std::endl;
        return {std::nullopt, errorXMin};
    }
    output.XMin = *XMin;
    //////XMax
    auto [XMax, errorXMax] = config.get<double>("XMax");
    if (errorXMax != ErrorType::None)
    {
        PDFxTMDLOG << "[PDFxTMD][YamlInfoReader] XMax is not found "
                      "in yaml config file"
                   << std::endl;
        return {std::nullopt, errorXMax};
    }
    output.XMax = *XMax;

    //////QMin
    auto [QMin, errorQMin] = config.get<double>("QMin");
    if (errorQMin != ErrorType::None)
    {
        PDFxTMDLOG << "[PDFxTMD][YamlInfoReader] QMin is not found "
                      "in yaml config file"
                   << std::endl;
        return {std::nullopt, errorQMin};
    }
    output.QMin = *QMin;
    //////QMax
    auto [QMax, errorQMax] = config.get<double>("QMax");
    if (errorQMax != ErrorType::None)
    {
        PDFxTMDLOG << "[PDFxTMD][YamlInfoReader] QMax is not found "
                      "in yaml config file"
                   << std::endl;
        return {std::nullopt, errorQMax};
    }
    output.QMax = *QMax;
    auto [TMDScheme, errorTMDScheme] = config.get<std::string>("TMDScheme");
    if (errorTMDScheme != ErrorType::None)
    {
        output.TMDScheme.clear();
    }
    else
        output.TMDScheme = *TMDScheme;
    //////KtMin
    auto [KtMin, errorKtMin] = config.get<double>("KtMin");
    if (errorKtMin != ErrorType::None)
    {
        output.KtMin = -1;
    }
    else
        output.KtMin = *KtMin;
    //////KtMax
    auto [KtMax, errorKtMax] = config.get<double>("KtMax");
    if (errorKtMax != ErrorType::None)
    {
        output.KtMax = -1;
    }
    else
        output.KtMax = *KtMax;

    //////SetIndex
    auto [SetIndex, errorSetIndex] = config.get<int>("SetIndex");
    if (errorSetIndex == ErrorType::None)
    {
        output.lhapdfID = *SetIndex;
    }
    auto [HybridCacheCapacity, errorHybridCacheCapacity] =
        config.get<unsigned long long>("HybridCacheCapacity");
    if (errorHybridCacheCapacity == ErrorType::None)
    {
        output.HybridCacheCapacity = static_cast<std::size_t>(*HybridCacheCapacity);
    }
    auto [HybridThreads, errorHybridThreads] = config.get<int>("HybridThreads");
    if (errorHybridThreads == ErrorType::None)
    {
        output.HybridThreads = *HybridThreads;
    }
    return {output, errTot};
}
} // namespace PDFxTMD
