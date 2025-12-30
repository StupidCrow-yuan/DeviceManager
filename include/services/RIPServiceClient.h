#pragma once

#include "../rip/IUVRIPEngine.h"
#include <string>
#include <future>
#include <memory>

namespace Services {

/**
 * @brief UV RIP Engine服务客户端
 * 
 * 通过HTTP REST API调用UV RIP Engine服务
 */
class RIPServiceClient {
public:
    RIPServiceClient(const std::string& baseUrl = "http://localhost:8084");
    ~RIPServiceClient();
    
    /**
     * @brief 2D到2.5D映射
     */
    std::future<bool> map2DTo2_5D(
        const std::string& imagePath,
        const std::string& outputPath,
        const RIPEngine::Mapping2DTo2_5DParams& params
    );
    
    /**
     * @brief RGB转CMYK
     */
    std::future<bool> convertRGBToCMYK(
        const std::string& inputPath,
        const std::string& outputPath,
        const RIPEngine::ColorManagementParams& params
    );
    
    /**
     * @brief 完整RIP流程
     */
    std::future<RIPEngine::RIPResult> processImage(
        const std::string& imagePath,
        const std::string& outputPath,
        const RIPEngine::Mapping2DTo2_5DParams& mappingParams,
        const RIPEngine::ColorManagementParams& colorParams,
        const RIPEngine::RasterizationParams& rasterParams,
        const RIPEngine::QuantizationParams& quantParams,
        const RIPEngine::SeparationParams& sepParams
    );
    
    /**
     * @brief 简化接口：使用默认参数处理
     */
    std::future<RIPEngine::RIPResult> processImage(
        const std::string& imagePath,
        const std::string& outputPath
    );

private:
    std::string m_baseUrl;
    // HTTP客户端（需要实现）
    // std::shared_ptr<HttpClient> m_httpClient;
};

} // namespace Services

