# AI Agent集成设计

## 概述

设备管理系统需要集成大模型AI Agent（如腾讯混元模型），用于：
1. **3D模型生成**：通过自然语言描述生成3D模型
2. **参数调整**：通过对话框形式让AI帮忙调整模型参数
3. **智能优化**：AI分析模型并提供优化建议

## 架构设计

### 整体架构

```
┌─────────────────────────────────────────┐
│         Qt Application                  │
│  ┌────────────────────────────────────┐ │
│  │  AI对话界面                        │ │
│  │  - 用户输入                        │ │
│  │  - AI回复                          │ │
│  │  - 参数调整对话框                  │ │
│  └────────────────────────────────────┘ │
└──────────────┬──────────────────────────┘
               │ HTTP/gRPC
               ▼
┌─────────────────────────────────────────┐
│      AI Agent Service (独立进程)        │
│  ┌────────────────────────────────────┐ │
│  │  混元模型API客户端                 │ │
│  │  - 文本生成                        │ │
│  │  - 模型生成                        │ │
│  └────────────────────────────────────┘ │
│  ┌────────────────────────────────────┐ │
│  │  模型处理                          │ │
│  │  - STL/OBJ生成                    │ │
│  │  - 参数提取                        │ │
│  └────────────────────────────────────┘ │
└──────────────┬──────────────────────────┘
               │ 生成模型文件
               ▼
┌─────────────────────────────────────────┐
│      Unity Runtime                      │
│  - 加载AI生成的模型                     │
│  - 3D预览                               │
│  - 参数可视化                           │
└─────────────────────────────────────────┘
```

## AI Agent服务设计

### 服务接口

```cpp
// include/ai/AIAgentService.h

namespace DeviceManager {

/**
 * @brief AI Agent服务
 * 
 * 提供AI模型生成、参数调整等功能
 */
class AIAgentService {
public:
    /**
     * @brief 生成3D模型
     * @param prompt 自然语言描述
     * @return 生成的模型文件路径
     */
    std::future<std::string> generateModel(const std::string& prompt);
    
    /**
     * @brief 调整模型参数
     * @param modelPath 模型文件路径
     * @param adjustment 调整描述
     * @return 调整后的模型文件路径
     */
    std::future<std::string> adjustModelParameters(
        const std::string& modelPath,
        const std::string& adjustment
    );
    
    /**
     * @brief 对话交互
     * @param message 用户消息
     * @return AI回复
     */
    std::future<std::string> chat(const std::string& message);
    
    /**
     * @brief 分析模型并提供建议
     * @param modelPath 模型文件路径
     * @return 优化建议
     */
    std::future<std::vector<std::string>> analyzeModel(const std::string& modelPath);
};

} // namespace DeviceManager
```

### 混元模型集成

```cpp
// src/ai/HunyuanClient.cpp

#include "ai/HunyuanClient.h"
#include <curl/curl.h>
#include <json/json.h>

class HunyuanClient {
public:
    HunyuanClient(const std::string& apiKey, const std::string& secretKey);
    
    // 调用混元模型API
    std::string callAPI(const std::string& prompt);
    
private:
    std::string m_apiKey;
    std::string m_secretKey;
    std::string m_apiUrl = "https://hunyuan.tencentcloudapi.com";
};

std::string HunyuanClient::callAPI(const std::string& prompt) {
    // 构建请求
    Json::Value request;
    request["model"] = "hunyuan-lite";
    request["messages"] = Json::arrayValue;
    
    Json::Value message;
    message["role"] = "user";
    message["content"] = prompt;
    request["messages"].append(message);
    
    // 发送HTTP请求
    // ... 实现HTTP请求逻辑
    
    // 解析响应
    // ... 解析JSON响应
    
    return responseContent;
}
```

## 使用场景

### 场景1：通过自然语言生成3D模型

```cpp
// Qt应用中的使用
void MainWindow::onGenerateModelClicked() {
    QString prompt = ui->promptEdit->text();
    
    // 调用AI服务
    auto future = m_aiAgentService->generateModel(prompt.toStdString());
    
    // 显示加载状态
    showLoadingDialog("AI正在生成模型...");
    
    // 异步获取结果
    std::thread([this, future]() {
        std::string modelPath = future.get();
        
        // 在主线程更新UI
        QMetaObject::invokeMethod(this, [this, modelPath]() {
            hideLoadingDialog();
            loadModelToUnity(QString::fromStdString(modelPath));
        });
    }).detach();
}
```

### 场景2：AI辅助参数调整

```cpp
// AI参数调整对话框
void ParameterAdjustDialog::onAskAIClicked() {
    QString question = ui->questionEdit->text();
    
    // 获取当前模型参数
    ModelParameters currentParams = getCurrentParameters();
    
    // 构建提示词
    std::string prompt = "当前模型参数：\n";
    prompt += "层高：" + std::to_string(currentParams.layerHeight) + "mm\n";
    prompt += "填充率：" + std::to_string(currentParams.infill) + "%\n";
    prompt += "用户问题：" + question.toStdString();
    prompt += "\n请提供参数调整建议。";
    
    // 调用AI
    auto future = m_aiAgentService->chat(prompt);
    
    // 显示AI回复
    std::thread([this, future]() {
        std::string response = future.get();
        
        QMetaObject::invokeMethod(this, [this, response]() {
            ui->aiResponseEdit->setPlainText(QString::fromStdString(response));
        });
    }).detach();
}
```

### 场景3：模型分析优化

```cpp
void MainWindow::onAnalyzeModelClicked() {
    QString modelPath = getCurrentModelPath();
    
    // 调用AI分析
    auto future = m_aiAgentService->analyzeModel(modelPath.toStdString());
    
    std::thread([this, future]() {
        auto suggestions = future.get();
        
        QMetaObject::invokeMethod(this, [this, suggestions]() {
            showOptimizationSuggestions(suggestions);
        });
    }).detach();
}
```

## REST API设计

### AI Agent服务API

```cpp
// AI Agent服务提供的REST API

// POST /api/ai/generate
// 请求体: {"prompt": "生成一个立方体"}
// 响应: {"success": true, "modelPath": "/path/to/model.stl"}

// POST /api/ai/adjust
// 请求体: {"modelPath": "/path/to/model.stl", "adjustment": "增加高度"}
// 响应: {"success": true, "modelPath": "/path/to/adjusted_model.stl"}

// POST /api/ai/chat
// 请求体: {"message": "如何优化这个模型？"}
// 响应: {"success": true, "response": "建议降低层高..."}

// POST /api/ai/analyze
// 请求体: {"modelPath": "/path/to/model.stl"}
// 响应: {"success": true, "suggestions": ["建议1", "建议2"]}
```

## 数据流

### 模型生成流程

```
用户输入自然语言描述
    ↓
Qt应用发送HTTP请求到AI Agent服务
    ↓
AI Agent服务调用混元模型API
    ↓
混元模型生成3D模型（STL/OBJ格式）
    ↓
AI Agent服务保存模型文件
    ↓
返回模型文件路径给Qt应用
    ↓
Qt应用通知Unity加载模型
    ↓
Unity渲染展示模型
```

### 参数调整流程

```
用户在对话框中输入调整需求
    ↓
Qt应用获取当前模型参数
    ↓
构建提示词发送给AI Agent服务
    ↓
AI Agent服务调用混元模型API
    ↓
AI返回参数调整建议
    ↓
Qt应用显示AI建议
    ↓
用户确认后应用参数调整
    ↓
重新生成/调整模型
```

## 实现细节

### 1. 混元模型API集成

```cpp
class HunyuanAPIClient {
private:
    std::string m_apiKey;
    std::string m_secretKey;
    std::string m_endpoint;
    
public:
    struct ModelGenerationRequest {
        std::string prompt;
        std::string modelType = "hunyuan-lite";
        int maxTokens = 2000;
    };
    
    struct ModelGenerationResponse {
        bool success;
        std::string modelContent;  // Base64编码的模型数据
        std::string errorMessage;
    };
    
    ModelGenerationResponse generateModel(const ModelGenerationRequest& request);
};
```

### 2. 模型格式转换

```cpp
class ModelConverter {
public:
    // 将AI生成的模型转换为STL格式
    bool convertToSTL(const std::string& inputPath, const std::string& outputPath);
    
    // 将AI生成的模型转换为OBJ格式
    bool convertToOBJ(const std::string& inputPath, const std::string& outputPath);
    
    // 提取模型参数
    ModelParameters extractParameters(const std::string& modelPath);
};
```

### 3. 参数解析

```cpp
class ParameterParser {
public:
    // 从AI回复中提取参数调整建议
    ParameterAdjustment parseAdjustment(const std::string& aiResponse);
    
    // 验证参数合理性
    bool validateParameters(const ModelParameters& params);
};
```

## 性能优化

### 1. 异步处理

- 所有AI调用使用异步（std::future）
- 不阻塞UI线程
- 显示加载状态

### 2. 缓存机制

- 缓存常用模型的生成结果
- 缓存AI对话历史
- 减少重复API调用

### 3. 批量处理

- 支持批量模型生成
- 批量参数调整

## 错误处理

### 1. API调用失败

```cpp
try {
    auto result = m_aiAgentService->generateModel(prompt);
    // 处理结果
} catch (const AIAPIException& e) {
    showErrorDialog("AI服务调用失败: " + e.what());
} catch (const std::exception& e) {
    showErrorDialog("未知错误: " + e.what());
}
```

### 2. 模型生成失败

- 提供重试机制
- 显示详细错误信息
- 记录错误日志

## 安全考虑

### 1. API密钥管理

- 密钥存储在配置文件中（加密）
- 不在代码中硬编码
- 支持密钥轮换

### 2. 输入验证

- 验证用户输入长度
- 过滤恶意输入
- 限制API调用频率

## 扩展性

### 1. 多模型支持

- 支持切换不同的AI模型
- 支持本地模型和云端模型
- 模型插件化

### 2. 自定义提示词模板

- 提供提示词模板库
- 用户可以自定义模板
- 支持模板分享

## 测试建议

### 1. 单元测试

- AI API客户端测试
- 模型转换测试
- 参数解析测试

### 2. 集成测试

- 端到端模型生成测试
- 参数调整流程测试
- 错误处理测试

### 3. 性能测试

- API调用延迟测试
- 并发请求测试
- 内存使用测试

## 总结

AI Agent集成采用**独立服务**架构：

- ✅ 不阻塞主应用
- ✅ 便于扩展和维护
- ✅ 支持多客户端
- ✅ 便于升级AI模型

与Qt主应用 + Unity嵌入的架构完美配合，形成完整的3D打印管理系统。

