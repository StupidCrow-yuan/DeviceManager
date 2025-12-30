#pragma once

#include <string>
#include <vector>
#include <memory>
#include <future>
#include <map>

namespace SlicerEngine {

// 几何预处理参数
struct GeometryPreprocessParams {
    bool fixHoles = true;              // 修复孔洞
    bool fixNonManifold = true;         // 修复非流形边
    bool fixSelfIntersection = true;    // 修复自相交
    bool normalizeNormals = true;       // 法向统一
    bool simplifyMesh = false;          // 网格简化
    double simplifyRatio = 0.5;         // 简化比例
    bool generateUV = false;            // 生成UV
    std::string uvAlgorithm = "LSCM";   // UV算法：LSCM/ABF
};

// 切片参数
struct SlicingParams {
    double layerHeight = 0.2;           // 层高（mm）
    double firstLayerHeight = 0.3;      // 首层高度（mm）
    double lineWidth = 0.4;             // 线宽（mm）
    
    // 支撑参数
    bool generateSupport = false;       // 生成支撑
    double supportAngle = 45.0;         // 支撑角度
    double supportDensity = 0.2;        // 支撑密度
    std::string supportType = "tree";   // 支撑类型：tree/linear
    
    // 填充参数
    std::string infillPattern = "grid"; // 填充模式：grid/honeycomb/spiral
    double infillDensity = 0.2;         // 填充密度
    
    // 打印参数
    double bedTemperature = 60.0;       // 热床温度
    double nozzleTemperature = 210.0;   // 喷嘴温度
    double printSpeed = 50.0;           // 打印速度（mm/s）
    double travelSpeed = 150.0;         // 移动速度（mm/s）
    
    // 高级参数
    bool variableLayerHeight = false;   // 可变层高
    std::map<int, double> layerHeights; // 特定层的层高
};

// 切片结果
struct SlicingResult {
    bool success = false;
    std::string gcodePath;              // G-code文件路径
    std::string errorMessage;           // 错误信息
    int totalLayers = 0;                // 总层数
    double estimatedTime = 0.0;        // 预计打印时间（分钟）
    double materialUsage = 0.0;         // 材料使用量（g）
    std::string previewImagePath;       // 预览图路径
};

/**
 * @brief FDM切片引擎接口
 * 
 * 此接口由FDM Slicer Engine实现，提供几何预处理和切片功能
 */
class IFDMSlicerEngine {
public:
    virtual ~IFDMSlicerEngine() = default;
    
    // ========== 几何预处理 ==========
    
    /**
     * @brief 预处理3D模型
     * @param inputPath 输入模型路径（STL/OBJ/3MF等）
     * @param outputPath 输出模型路径
     * @param params 预处理参数
     * @return 是否成功
     */
    virtual std::future<bool> preprocessGeometry(
        const std::string& inputPath,
        const std::string& outputPath,
        const GeometryPreprocessParams& params
    ) = 0;
    
    /**
     * @brief 修复网格
     * @param inputPath 输入模型路径
     * @param outputPath 输出模型路径
     * @return 是否成功
     */
    virtual std::future<bool> fixMesh(
        const std::string& inputPath,
        const std::string& outputPath
    ) = 0;
    
    /**
     * @brief 生成UV坐标
     * @param inputPath 输入模型路径
     * @param outputPath 输出模型路径
     * @param algorithm UV算法（LSCM/ABF）
     * @return 是否成功
     */
    virtual std::future<bool> generateUV(
        const std::string& inputPath,
        const std::string& outputPath,
        const std::string& algorithm = "LSCM"
    ) = 0;
    
    /**
     * @brief 布尔运算
     * @param model1Path 模型1路径
     * @param model2Path 模型2路径
     * @param outputPath 输出路径
     * @param operation 操作类型（union/difference/intersection）
     * @return 是否成功
     */
    virtual std::future<bool> booleanOperation(
        const std::string& model1Path,
        const std::string& model2Path,
        const std::string& outputPath,
        const std::string& operation
    ) = 0;
    
    // ========== 切片功能 ==========
    
    /**
     * @brief 切片3D模型生成G-code
     * @param modelPath 模型路径
     * @param outputPath G-code输出路径
     * @param params 切片参数
     * @return 切片结果
     */
    virtual std::future<SlicingResult> slice(
        const std::string& modelPath,
        const std::string& outputPath,
        const SlicingParams& params
    ) = 0;
    
    /**
     * @brief 生成支撑结构
     * @param modelPath 模型路径
     * @param outputPath 支撑模型输出路径
     * @param params 支撑参数
     * @return 是否成功
     */
    virtual std::future<bool> generateSupport(
        const std::string& modelPath,
        const std::string& outputPath,
        const SlicingParams& params
    ) = 0;
    
    /**
     * @brief 生成预览图
     * @param gcodePath G-code文件路径
     * @param outputPath 预览图输出路径
     * @return 是否成功
     */
    virtual std::future<bool> generatePreview(
        const std::string& gcodePath,
        const std::string& outputPath
    ) = 0;
    
    // ========== 工具方法 ==========
    
    /**
     * @brief 估算打印时间
     * @param gcodePath G-code文件路径
     * @return 预计时间（分钟）
     */
    virtual double estimatePrintTime(const std::string& gcodePath) = 0;
    
    /**
     * @brief 估算材料使用量
     * @param gcodePath G-code文件路径
     * @return 材料使用量（g）
     */
    virtual double estimateMaterialUsage(const std::string& gcodePath) = 0;
};

} // namespace SlicerEngine

