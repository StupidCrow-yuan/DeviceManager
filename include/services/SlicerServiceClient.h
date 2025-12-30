#pragma once

#include "../slicer/IFDMSlicerEngine.h"
#include <string>
#include <future>
#include <memory>

namespace Services {

/**
 * @brief FDM Slicer Engine服务客户端
 * 
 * 通过HTTP REST API调用FDM Slicer Engine服务
 */
class SlicerServiceClient {
public:
    SlicerServiceClient(const std::string& baseUrl = "http://localhost:8083");
    ~SlicerServiceClient();
    
    /**
     * @brief 预处理3D模型
     */
    std::future<bool> preprocessGeometry(
        const std::string& inputPath,
        const std::string& outputPath,
        const SlicerEngine::GeometryPreprocessParams& params
    );
    
    /**
     * @brief 切片3D模型
     */
    std::future<SlicerEngine::SlicingResult> sliceModel(
        const std::string& modelPath,
        const std::string& outputPath,
        const SlicerEngine::SlicingParams& params
    );
    
    /**
     * @brief 生成支撑结构
     */
    std::future<bool> generateSupport(
        const std::string& modelPath,
        const std::string& outputPath,
        const SlicerEngine::SlicingParams& params
    );
    
    /**
     * @brief 生成预览图
     */
    std::future<bool> generatePreview(
        const std::string& gcodePath,
        const std::string& outputPath
    );
    
    /**
     * @brief 估算打印时间
     */
    double estimatePrintTime(const std::string& gcodePath);
    
    /**
     * @brief 估算材料使用量
     */
    double estimateMaterialUsage(const std::string& gcodePath);

private:
    std::string m_baseUrl;
    // HTTP客户端（需要实现）
    // std::shared_ptr<HttpClient> m_httpClient;
};

} // namespace Services

