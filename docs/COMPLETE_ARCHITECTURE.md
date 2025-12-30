# 完整框架设计文档

## 系统概述

本系统是一个完整的3D打印和UV打印管理系统，支持：
- FDM 3D打印
- UV打印
- 混合打印（FDM + UV）
- 创作者社区
- AI辅助设计
- 设备管理

## 整体架构

```
┌─────────────────────────────────────────────────────────────┐
│                    Qt Application (主应用)                   │
│  ┌────────────────────────────────────────────────────────┐ │
│  │  UI层                                                  │ │
│  │  - 菜单栏、工具栏                                      │ │
│  │  - 文件管理                                            │ │
│  │  - 社区管理                                            │ │
│  │  - 参数设置面板                                        │ │
│  └────────────────────────────────────────────────────────┘ │
│  ┌────────────────────────────────────────────────────────┐ │
│  │  Unity集成层                                           │ │
│  │  - Unity Widget (NeXTMakeStudio)                      │ │
│  │  - 功能桥接层                                          │ │
│  │  - UV模式编辑器（独立）                                │ │
│  │  - 3D模式编辑器（独立）                                │ │
│  │  - 混合模式编辑器（预览+编辑）                         │ │
│  └────────────────────────────────────────────────────────┘ │
│  ┌────────────────────────────────────────────────────────┐ │
│  │  服务客户端层                                          │ │
│  │  - Slicer Service Client                              │ │
│  │  - RIP Service Client                                 │ │
│  │  - Device Manager Client                              │ │
│  │  - AI Agent Client                                    │ │
│  └────────────────────────────────────────────────────────┘ │
└──────────────┬───────────────────────────────────────────────┘
               │ HTTP REST API
               │
    ┌──────────┼──────────┬──────────┬──────────┐
    │          │          │          │          │
    ▼          ▼          ▼          ▼          ▼
┌─────────┐ ┌─────────┐ ┌─────────┐ ┌─────────┐ ┌─────────┐
│ Device  │ │   AI    │ │   MCP   │ │  FDM    │ │   UV    │
│ Manager │ │ Agent   │ │ Server  │ │ Slicer  │ │   RIP   │
│ Service │ │ Service │ │         │ │ Engine  │ │ Engine  │
│(8080)   │ │(8085)   │ │(8082)   │ │(8083)   │ │(8084)   │
└─────────┘ └─────────┘ └─────────┘ └─────────┘ └─────────┘
     │           │           │           │           │
     └───────────┴───────────┴───────────┴───────────┘
                          │
                 ┌────────┴────────┐
                 │                 │
            ┌────▼────┐      ┌────▼────┐
            │  FDM    │      │   UV     │
            │ Printer │      │ Printer  │
            └─────────┘      └──────────┘
```

### 端口分配

- **Device Manager Service**: 8080 (REST API), 8081 (WebSocket)
- **MCP Server**: 8082
- **FDM Slicer Engine**: 8083
- **UV RIP Engine**: 8084
- **AI Agent Service**: 8085

## 核心服务架构

### 1. Device Manager Service

设备管理服务，负责设备发现、状态监控、任务队列等。

**详细设计**: 参考现有文档

### 2. AI Agent Service

AI辅助服务，提供模型生成、参数调整等功能。

**详细设计**: 参考 `docs/AI_AGENT_INTEGRATION.md`

### 3. MCP Server

MCP协议服务器，作为AI Agent与设备管理系统之间的中间层。

**详细设计**: 参考 `docs/MCP_SERVER_ARCHITECTURE.md`

### 4. FDM Slicer Engine（新增）

FDM切片引擎，负责3D模型预处理和G-code生成。

### 5. UV RIP Engine（新增）

UV光栅化引擎，负责UV图像处理和打印指令生成。

## FDM Slicer Engine 设计

### 架构设计

```
┌─────────────────────────────────────────┐
│      FDM Slicer Engine Service          │
│  ┌────────────────────────────────────┐ │
│  │  REST API Server                  │ │
│  │  - 接收切片请求                    │ │
│  │  - 返回G-code                     │ │
│  └────────────────────────────────────┘ │
│  ┌────────────────────────────────────┐ │
│  │  Geometry Preprocessor             │ │
│  │  - 网格修复                        │ │
│  │  - 法向校正                        │ │
│  │  - 网格简化                        │ │
│  │  - UV展开                          │ │
│  │  - 布尔运算                        │ │
│  └────────────────────────────────────┘ │
│  ┌────────────────────────────────────┐ │
│  │  FDM Slicer                       │ │
│  │  - 支撑生成                        │ │
│  │  - 填充生成                        │ │
│  │  - 路径规划                        │ │
│  │  - G-code生成                     │ │
│  └────────────────────────────────────┘ │
└─────────────────────────────────────────┘
```

### 接口设计

```cpp
// include/slicer/IFDMSlicerEngine.h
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
```

### REST API设计

```cpp
// FDM Slicer Engine提供的REST API

// POST /api/slicer/preprocess
// 请求体: {
//   "inputPath": "/path/to/model.stl",
//   "outputPath": "/path/to/processed.stl",
//   "params": { ... }
// }

// POST /api/slicer/slice
// 请求体: {
//   "modelPath": "/path/to/model.stl",
//   "outputPath": "/path/to/output.gcode",
//   "params": { ... }
// }

// GET /api/slicer/estimate?gcodePath=/path/to/file.gcode
// 响应: {
//   "printTime": 120.5,
//   "materialUsage": 45.2
// }
```

## UV RIP Engine 设计

### 架构设计

```
┌─────────────────────────────────────────┐
│      UV RIP Engine Service              │
│  ┌────────────────────────────────────┐ │
│  │  REST API Server                  │ │
│  │  - 接收RIP请求                     │ │
│  │  - 返回打印指令                    │ │
│  └────────────────────────────────────┘ │
│  ┌────────────────────────────────────┐ │
│  │  2D → 2.5D映射                    │ │
│  │  - 投影参数                        │ │
│  │  - 表面纹理生成                    │ │
│  └────────────────────────────────────┘ │
│  ┌────────────────────────────────────┐ │
│  │  色彩管理                          │ │
│  │  - ICC Profile加载                 │ │
│  │  - RGB → CMYK转换                  │ │
│  │  - 白墨通道生成                    │ │
│  └────────────────────────────────────┘ │
│  ┌────────────────────────────────────┐ │
│  │  光栅化处理                        │ │
│  │  - 高DPI渲染                      │ │
│  │  - 图像处理                        │ │
│  │  - 加网处理                        │ │
│  └────────────────────────────────────┘ │
│  ┌────────────────────────────────────┐ │
│  │  量化与压缩                        │ │
│  │  - 8-bit → 2-bit量化              │ │
│  │  - 抖动算法                        │ │
│  └────────────────────────────────────┘ │
│  ┌────────────────────────────────────┐ │
│  │  分色与设备适配                    │ │
│  │  - 通道分离                        │ │
│  │  - 设备对齐                        │ │
│  └────────────────────────────────────┘ │
└─────────────────────────────────────────┘
```

### 接口设计

```cpp
// include/rip/IUVRIPEngine.h
#pragma once

#include <string>
#include <vector>
#include <memory>
#include <future>
#include <map>

namespace RIPEngine {

// 2D到2.5D映射参数
struct Mapping2DTo2_5DParams {
    std::string projectionType = "cylindrical"; // 投影类型：cylindrical/spherical/planar
    double radius = 50.0;                      // 投影半径（mm）
    double height = 100.0;                     // 投影高度（mm）
    double depth = 0.1;                        // 深度（mm）
    bool generateNormals = true;              // 生成法向
};

// 色彩管理参数
struct ColorManagementParams {
    std::string iccProfile = "ISOCoated_v2";  // ICC Profile
    bool convertToCMYK = true;                // 转换为CMYK
    bool generateWhiteChannel = true;         // 生成白墨通道
    double whiteThreshold = 0.1;              // 白墨阈值
};

// 光栅化参数
struct RasterizationParams {
    int dpi = 1440;                           // DPI（180-2880）
    bool enableEdgeDetection = true;          // 边缘检测
    std::string edgeAlgorithm = "Canny";      // 边缘算法：Canny/Sobel
    bool enableImageSegmentation = true;      // 图像分割
    bool enableHalftoning = true;             // 加网
    std::string halftoneType = "AM";          // 加网类型：AM/FM/hybrid
};

// 量化参数
struct QuantizationParams {
    int outputBits = 2;                       // 输出位数（2-bit = 4级）
    std::string ditherAlgorithm = "Floyd-Steinberg"; // 抖动算法
    bool enableCompression = true;            // 启用压缩
};

// 分色参数
struct SeparationParams {
    bool separateChannels = true;             // 分离通道
    std::vector<std::string> channels = {"C", "M", "Y", "K", "W"}; // 通道列表
    bool applyDeviceAlignment = true;         // 设备对齐
    double nozzleOffsetX = 0.0;               // X偏移
    double nozzleOffsetY = 0.0;               // Y偏移
    double platformMargin = 5.0;              // 平台边距（mm）
};

// RIP结果
struct RIPResult {
    bool success = false;
    std::string outputPath;                   // 输出文件路径
    std::string errorMessage;                 // 错误信息
    std::map<std::string, std::string> channelFiles; // 各通道文件路径
    double estimatedPrintTime = 0.0;          // 预计打印时间（分钟）
    std::string previewImagePath;             // 预览图路径
};

/**
 * @brief UV RIP引擎接口
 */
class IUVRIPEngine {
public:
    virtual ~IUVRIPEngine() = default;
    
    // ========== 2D → 2.5D映射 ==========
    
    /**
     * @brief 将2D图像映射到3D表面
     * @param imagePath 输入图像路径（SVG/PNG）
     * @param outputPath 输出模型路径
     * @param params 映射参数
     * @return 是否成功
     */
    virtual std::future<bool> map2DTo2_5D(
        const std::string& imagePath,
        const std::string& outputPath,
        const Mapping2DTo2_5DParams& params
    ) = 0;
    
    // ========== 色彩管理 ==========
    
    /**
     * @brief 加载ICC Profile
     * @param profilePath ICC Profile路径
     * @return 是否成功
     */
    virtual bool loadICCProfile(const std::string& profilePath) = 0;
    
    /**
     * @brief RGB转CMYK
     * @param inputPath RGB图像路径
     * @param outputPath CMYK图像输出路径
     * @param params 色彩管理参数
     * @return 是否成功
     */
    virtual std::future<bool> convertRGBToCMYK(
        const std::string& inputPath,
        const std::string& outputPath,
        const ColorManagementParams& params
    ) = 0;
    
    /**
     * @brief 生成白墨通道
     * @param inputPath 输入图像路径
     * @param outputPath 白墨通道输出路径
     * @param threshold 白墨阈值
     * @return 是否成功
     */
    virtual std::future<bool> generateWhiteChannel(
        const std::string& inputPath,
        const std::string& outputPath,
        double threshold = 0.1
    ) = 0;
    
    // ========== 光栅化处理 ==========
    
    /**
     * @brief 光栅化处理
     * @param inputPath 输入图像路径
     * @param outputPath 输出路径
     * @param params 光栅化参数
     * @return 是否成功
     */
    virtual std::future<bool> rasterize(
        const std::string& inputPath,
        const std::string& outputPath,
        const RasterizationParams& params
    ) = 0;
    
    /**
     * @brief 边缘检测
     * @param inputPath 输入图像路径
     * @param outputPath 输出路径
     * @param algorithm 算法（Canny/Sobel）
     * @return 是否成功
     */
    virtual std::future<bool> detectEdges(
        const std::string& inputPath,
        const std::string& outputPath,
        const std::string& algorithm = "Canny"
    ) = 0;
    
    /**
     * @brief 图像分割
     * @param inputPath 输入图像路径
     * @param outputPath 输出路径
     * @return 是否成功
     */
    virtual std::future<bool> segmentImage(
        const std::string& inputPath,
        const std::string& outputPath
    ) = 0;
    
    /**
     * @brief 加网处理
     * @param inputPath 输入图像路径
     * @param outputPath 输出路径
     * @param halftoneType 加网类型
     * @return 是否成功
     */
    virtual std::future<bool> applyHalftoning(
        const std::string& inputPath,
        const std::string& outputPath,
        const std::string& halftoneType = "AM"
    ) = 0;
    
    // ========== 量化与压缩 ==========
    
    /**
     * @brief 量化处理
     * @param inputPath 输入图像路径
     * @param outputPath 输出路径
     * @param params 量化参数
     * @return 是否成功
     */
    virtual std::future<bool> quantize(
        const std::string& inputPath,
        const std::string& outputPath,
        const QuantizationParams& params
    ) = 0;
    
    /**
     * @brief 应用抖动算法
     * @param inputPath 输入图像路径
     * @param outputPath 输出路径
     * @param algorithm 抖动算法
     * @return 是否成功
     */
    virtual std::future<bool> applyDithering(
        const std::string& inputPath,
        const std::string& outputPath,
        const std::string& algorithm = "Floyd-Steinberg"
    ) = 0;
    
    // ========== 分色与设备适配 ==========
    
    /**
     * @brief 分色处理
     * @param inputPath 输入图像路径
     * @param outputPath 输出目录
     * @param params 分色参数
     * @return 各通道文件路径
     */
    virtual std::future<std::map<std::string, std::string>> separateChannels(
        const std::string& inputPath,
        const std::string& outputPath,
        const SeparationParams& params
    ) = 0;
    
    /**
     * @brief 设备对齐补偿
     * @param channelPath 通道文件路径
     * @param outputPath 输出路径
     * @param offsetX X偏移
     * @param offsetY Y偏移
     * @return 是否成功
     */
    virtual std::future<bool> applyDeviceAlignment(
        const std::string& channelPath,
        const std::string& outputPath,
        double offsetX,
        double offsetY
    ) = 0;
    
    // ========== 完整RIP流程 ==========
    
    /**
     * @brief 完整RIP流程
     * @param inputPath 输入图像路径
     * @param outputPath 输出目录
     * @param mappingParams 映射参数
     * @param colorParams 色彩管理参数
     * @param rasterParams 光栅化参数
     * @param quantParams 量化参数
     * @param sepParams 分色参数
     * @return RIP结果
     */
    virtual std::future<RIPResult> process(
        const std::string& inputPath,
        const std::string& outputPath,
        const Mapping2DTo2_5DParams& mappingParams,
        const ColorManagementParams& colorParams,
        const RasterizationParams& rasterParams,
        const QuantizationParams& quantParams,
        const SeparationParams& sepParams
    ) = 0;
};

} // namespace RIPEngine
```

### REST API设计

```cpp
// UV RIP Engine提供的REST API

// POST /api/rip/map2dto2_5d
// 请求体: {
//   "imagePath": "/path/to/image.png",
//   "outputPath": "/path/to/output.obj",
//   "params": { ... }
// }

// POST /api/rip/convert_rgb_to_cmyk
// 请求体: {
//   "inputPath": "/path/to/rgb.png",
//   "outputPath": "/path/to/cmyk.tiff",
//   "params": { ... }
// }

// POST /api/rip/process
// 请求体: {
//   "inputPath": "/path/to/image.png",
//   "outputPath": "/path/to/output",
//   "mappingParams": { ... },
//   "colorParams": { ... },
//   "rasterParams": { ... },
//   "quantParams": { ... },
//   "sepParams": { ... }
// }
```

## 混合打印预览与编辑设计

### 问题分析

当前NeXTMakeStudio中UV模式和3D打印模式是独立的，但需要支持混合打印。需要考虑：

1. **预览模式**：同时预览FDM部分和UV部分
2. **编辑模式**：可以同时编辑FDM模型和UV贴图
3. **状态切换**：在预览和编辑之间切换
4. **后期打印**：预览完成后，需要能够直接打印

### 设计决策

**推荐方案：混合模式编辑器支持预览和编辑两种状态**

**理由**：
1. ✅ **用户体验**：用户可以在同一个界面中预览和编辑，无需切换
2. ✅ **实时反馈**：编辑时可以看到实时预览效果
3. ✅ **工作流顺畅**：预览 → 编辑 → 预览 → 打印，流程顺畅
4. ✅ **资源利用**：不需要维护两套独立的编辑器

### 架构设计

```
┌─────────────────────────────────────────┐
│      Unity混合模式编辑器                 │
│  ┌────────────────────────────────────┐ │
│  │  模式管理器                        │ │
│  │  - 预览模式                        │ │
│  │  - 编辑模式                        │ │
│  │  - 模式切换                        │ │
│  └────────────────────────────────────┘ │
│  ┌────────────────────────────────────┐ │
│  │  FDM编辑器                         │ │
│  │  - 3D模型编辑                      │ │
│  │  - 参数调整                        │ │
│  └────────────────────────────────────┘ │
│  ┌────────────────────────────────────┐ │
│  │  UV编辑器                          │ │
│  │  - UV贴图编辑                      │ │
│  │  - 纹理调整                        │ │
│  └────────────────────────────────────┘ │
│  ┌────────────────────────────────────┐ │
│  │  混合预览器                        │ │
│  │  - FDM+UV组合预览                  │ │
│  │  - 实时渲染                        │ │
│  └────────────────────────────────────┘ │
└─────────────────────────────────────────┘
```

### 状态管理

#### 预览模式（Preview Mode）

**特点**：
- 只读模式，不能编辑
- 显示FDM模型和UV贴图的组合效果
- 可以旋转、缩放、平移查看
- 可以切换显示FDM部分、UV部分或组合效果
- 性能优化，渲染流畅

**使用场景**：
- 查看最终效果
- 检查模型和贴图的匹配
- 向他人展示设计

#### 编辑模式（Edit Mode）

**特点**：
- 可编辑模式，可以修改FDM模型和UV贴图
- 可以切换编辑FDM部分或UV部分
- 编辑时显示实时预览
- 提供编辑工具和参数面板

**使用场景**：
- 修改3D模型
- 调整UV贴图
- 调整参数

#### 模式切换

**切换方式**：
1. **工具栏按钮**：点击"预览"/"编辑"按钮切换
2. **快捷键**：按`Space`键切换
3. **自动切换**：编辑完成后自动进入预览模式

**切换效果**：
- 平滑过渡动画
- 保持当前视角
- 保持当前选择的对象

### 解决方案：混合模式编辑器

#### Unity端设计

```csharp
// Unity Scripts/HybridModeEditor.cs
public class HybridModeEditor : MonoBehaviour
{
    public enum EditorMode
    {
        Preview,    // 预览模式
        Edit        // 编辑模式
    }
    
    private EditorMode m_currentMode = EditorMode.Preview;
    
    // FDM部分
    private GameObject m_fdmModel;
    private ModelEditor m_fdmEditor;
    
    // UV部分
    private GameObject m_uvSurface;
    private UVEditor m_uvEditor;
    
    // 混合预览
    private HybridPreview m_hybridPreview;
    
    /// <summary>
    /// 切换到预览模式
    /// </summary>
    public void SwitchToPreviewMode()
    {
        m_currentMode = EditorMode.Preview;
        
        // 禁用编辑工具
        if (m_fdmEditor != null) m_fdmEditor.SetEditMode(false);
        if (m_uvEditor != null) m_uvEditor.SetEditMode(false);
        
        // 启用预览
        if (m_hybridPreview != null) m_hybridPreview.EnablePreview();
        
        // 显示预览UI
        ShowPreviewUI();
    }
    
    /// <summary>
    /// 切换到编辑模式
    /// </summary>
    public void SwitchToEditMode()
    {
        m_currentMode = EditorMode.Edit;
        
        // 启用编辑工具
        if (m_fdmEditor != null) m_fdmEditor.SetEditMode(true);
        if (m_uvEditor != null) m_uvEditor.SetEditMode(true);
        
        // 禁用预览
        if (m_hybridPreview != null) m_hybridPreview.DisablePreview();
        
        // 显示编辑UI
        ShowEditUI();
    }
    
    /// <summary>
    /// 加载混合项目
    /// </summary>
    public void LoadHybridProject(HybridProjectData projectData)
    {
        // 加载FDM模型
        if (!string.IsNullOrEmpty(projectData.fdmModelPath))
        {
            LoadFDMModel(projectData.fdmModelPath);
        }
        
        // 加载UV贴图
        if (!string.IsNullOrEmpty(projectData.uvTexturePath))
        {
            LoadUVTexture(projectData.uvTexturePath);
        }
        
        // 应用UV贴图到FDM模型
        ApplyUVToFDM();
    }
    
    /// <summary>
    /// 编辑FDM模型
    /// </summary>
    public void EditFDMModel()
    {
        if (m_fdmEditor != null)
        {
            m_fdmEditor.EnterEditMode();
        }
    }
    
    /// <summary>
    /// 编辑UV贴图
    /// </summary>
    public void EditUVTexture()
    {
        if (m_uvEditor != null)
        {
            m_uvEditor.EnterEditMode();
        }
    }
    
    /// <summary>
    /// 预览混合效果
    /// </summary>
    public void PreviewHybrid()
    {
        if (m_hybridPreview != null)
        {
            m_hybridPreview.Preview(m_fdmModel, m_uvSurface);
        }
    }
    
    /// <summary>
    /// 导出混合项目
    /// </summary>
    public HybridProjectData ExportHybridProject()
    {
        HybridProjectData data = new HybridProjectData();
        
        // 导出FDM模型
        if (m_fdmModel != null)
        {
            data.fdmModelPath = ExportFDMModel();
        }
        
        // 导出UV贴图
        if (m_uvSurface != null)
        {
            data.uvTexturePath = ExportUVTexture();
        }
        
        return data;
    }
    
    /// <summary>
    /// 准备打印（调用后端服务处理）
    /// </summary>
    public void PrepareForPrint()
    {
        // 切换到预览模式
        SwitchToPreviewMode();
        
        // 导出FDM模型用于切片
        string fdmModelPath = ExportFDMModel();
        
        // 导出UV贴图用于RIP
        string uvTexturePath = ExportUVTexture();
        
        // 通知Qt准备打印
        NotifyQtPreparePrint(fdmModelPath, uvTexturePath);
    }
}

// 混合项目数据
[Serializable]
public class HybridProjectData
{
    public string fdmModelPath;
    public string uvTexturePath;
    public Vector3 fdmPosition;
    public Vector3 uvPosition;
    public Quaternion fdmRotation;
    public Quaternion uvRotation;
}
```

#### Qt端集成

```cpp
// include/unity/HybridModeBridge.h
class HybridModeBridge : public QObject
{
    Q_OBJECT
    
public:
    explicit HybridModeBridge(UnityWidget* unityWidget, QObject* parent = nullptr);
    
    // 模式切换
    Q_INVOKABLE void switchToPreviewMode();
    Q_INVOKABLE void switchToEditMode();
    
    // 加载混合项目
    Q_INVOKABLE void loadHybridProject(const QString& projectPath);
    
    // 编辑功能
    Q_INVOKABLE void editFDMModel();
    Q_INVOKABLE void editUVTexture();
    
    // 预览功能
    Q_INVOKABLE void previewHybrid();
    
    // 导出
    Q_INVOKABLE void exportHybridProject(const QString& outputPath);
    
signals:
    void modeChanged(bool isEditMode);
    void hybridProjectLoaded(const QString& projectPath);
    
private:
    UnityWidget* m_unityWidget;
    bool m_isEditMode = false;
};
```

## 完整工作流程

### FDM打印流程

```
用户在Unity中创建/编辑3D模型
    ↓
Qt调用FDM Slicer Engine预处理
    ↓
FDM Slicer Engine生成G-code
    ↓
Qt提交任务到Device Manager
    ↓
Device Manager执行打印
```

### UV打印流程

```
用户在Unity中创建/编辑UV贴图
    ↓
Qt调用UV RIP Engine处理
    ↓
UV RIP Engine生成打印指令
    ↓
Qt提交任务到Device Manager
    ↓
Device Manager执行打印
```

### 混合打印流程

```
用户在Unity混合模式中创建项目
    ↓
编辑FDM模型部分
    ↓
编辑UV贴图部分
    ↓
预览混合效果
    ↓
Qt调用FDM Slicer Engine处理FDM部分
    ↓
Qt调用UV RIP Engine处理UV部分
    ↓
Qt提交混合任务到Device Manager
    ↓
Hybrid Coordinator协调打印
```

## 接口集成设计

### 服务客户端封装

```cpp
// include/services/SlicerServiceClient.h
class SlicerServiceClient {
public:
    SlicerServiceClient(const std::string& baseUrl);
    
    // 调用FDM Slicer Engine
    std::future<SlicingResult> sliceModel(
        const std::string& modelPath,
        const SlicingParams& params
    );
    
private:
    std::string m_baseUrl;
    HttpClient m_httpClient;
};

// include/services/RIPServiceClient.h
class RIPServiceClient {
public:
    RIPServiceClient(const std::string& baseUrl);
    
    // 调用UV RIP Engine
    std::future<RIPResult> processImage(
        const std::string& imagePath,
        const RIPParams& params
    );
    
private:
    std::string m_baseUrl;
    HttpClient m_httpClient;
};
```

## 总结

### 核心设计要点

1. **FDM Slicer Engine**：独立的切片服务，提供完整的几何预处理和切片功能
2. **UV RIP Engine**：独立的光栅化服务，提供完整的UV图像处理功能
3. **混合模式编辑器**：Unity中支持预览和编辑两种模式，可以同时处理FDM和UV
4. **接口预留**：所有引擎功能都通过接口定义，便于后期集成
5. **服务化架构**：所有引擎作为独立服务，通过REST API调用

### 扩展性

- ✅ 接口设计完整，便于后期集成
- ✅ 服务化架构，易于扩展
- ✅ 支持混合打印的完整流程
- ✅ 预览和编辑模式分离，用户体验好

