# 完整框架设计总结

## 系统架构总览

```
┌─────────────────────────────────────────────────────────────┐
│                    Qt Application (主应用)                   │
│  ┌──────────────────────────────────────────────────────┐ │
│  │  UI层                                                  │ │
│  │  - 菜单栏、工具栏、文件管理                            │ │
│  │  - 社区管理、参数设置面板                              │ │
│  └──────────────────────────────────────────────────────┘ │
│  ┌──────────────────────────────────────────────────────┐ │
│  │  Unity集成层 (NeXTMakeStudio)                         │ │
│  │  - UV模式编辑器（独立）                              │ │
│  │  - 3D模式编辑器（独立）                              │ │
│  │  - 混合模式编辑器（预览+编辑）                       │ │
│  └──────────────────────────────────────────────────────┘ │
│  ┌──────────────────────────────────────────────────────┐ │
│  │  服务客户端层                                         │ │
│  │  - Slicer Service Client                            │ │
│  │  - RIP Service Client                               │ │
│  │  - Device Manager Client                            │ │
│  │  - AI Agent Client                                  │ │
│  └──────────────────────────────────────────────────────┘ │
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
```

## 核心问题回答

### 1. Unity App能否直接集成到Qt中？

**答案：可以，推荐使用Unity as a Library方案。**

- Unity代码可以直接使用
- 需要创建功能接口层，暴露所有功能给Qt
- 通过功能桥接层实现Qt ↔ Unity通信

**详细方案**: 参考 `docs/UNITY_QT_INTEGRATION.md` 和 `docs/UNITY_FEATURE_INTEGRATION.md`

### 2. Unity作为创作者社区是否合适？

**答案：非常合适，推荐使用插件系统架构。**

- Unity强大的3D能力适合创作工具
- 插件化架构便于扩展
- 可以建立插件市场
- 用户体验统一

**详细方案**: 参考 `docs/CREATOR_COMMUNITY.md`

### 3. 是否需要单独的MCP Server进程？

**答案：推荐使用独立的MCP Server进程。**

- 职责清晰，便于维护
- 解耦合，易于扩展
- 可以作为安全边界
- 支持多个AI Agent

**详细方案**: 参考 `docs/MCP_SERVER_ARCHITECTURE.md`

### 4. 混合模式是否应该同时支持预览和编辑？

**答案：强烈推荐同时支持预览和编辑两种状态。**

**理由**：
- ✅ 用户体验好：单一界面，无缝切换
- ✅ 工作流顺畅：预览 → 编辑 → 预览 → 打印
- ✅ 实时反馈：编辑时可以看到效果
- ✅ 代码复用：可以复用独立模式的编辑器

**详细方案**: 参考 `docs/HYBRID_MODE_DESIGN.md`

## 后端服务设计

### FDM Slicer Engine

**功能**：
- 几何预处理（网格修复、UV展开、布尔运算）
- 切片生成（支撑、填充、路径规划）
- G-code生成

**接口定义**: `include/slicer/IFDMSlicerEngine.h`

**服务端口**: 8083

**详细设计**: 参考 `docs/COMPLETE_ARCHITECTURE.md`

### UV RIP Engine

**功能**：
- 2D → 2.5D映射
- 色彩管理（RGB → CMYK，白墨通道）
- 光栅化处理（边缘检测、图像分割、加网）
- 量化与压缩（2-bit量化、抖动算法）
- 分色与设备适配

**接口定义**: `include/rip/IUVRIPEngine.h`

**服务端口**: 8084

**详细设计**: 参考 `docs/COMPLETE_ARCHITECTURE.md`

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
编辑FDM模型部分（编辑模式）
    ↓
编辑UV贴图部分（编辑模式）
    ↓
预览混合效果（预览模式）
    ↓
如果满意，准备打印
    ↓
Qt并行调用：
    ├─→ FDM Slicer Engine（处理FDM模型）
    └─→ UV RIP Engine（处理UV贴图）
    ↓
获取处理结果
    ↓
Qt提交混合任务到Device Manager
    ↓
Hybrid Coordinator协调打印
    ↓
打印完成
```

## 接口预留设计

### 接口设计原则

1. **接口与实现分离**：所有引擎通过接口定义
2. **异步支持**：使用`std::future`支持异步调用
3. **参数化配置**：所有功能通过参数结构体配置
4. **错误处理**：返回结果包含成功状态和错误信息

### 接口文件

- `include/slicer/IFDMSlicerEngine.h` - FDM切片引擎接口
- `include/rip/IUVRIPEngine.h` - UV RIP引擎接口
- `include/services/SlicerServiceClient.h` - Slicer服务客户端
- `include/services/RIPServiceClient.h` - RIP服务客户端

### 接口使用示例

```cpp
// Qt中使用Slicer服务
auto slicerClient = std::make_shared<SlicerServiceClient>("http://localhost:8083");

SlicingParams params;
params.layerHeight = 0.2;
params.generateSupport = true;

auto future = slicerClient->sliceModel("/path/to/model.stl", 
                                      "/path/to/output.gcode", 
                                      params);
auto result = future.get();

if (result.success) {
    // 使用生成的G-code
    submitPrintTask(result.gcodePath);
}
```

## 混合模式设计要点

### 模式管理

```
NeXTMakeStudio
├── UV模式（独立）
│   └── 完整的UV编辑、预览、发布功能
│
├── 3D打印模式（独立）
│   └── 完整的3D编辑、预览、发布功能
│
└── 混合模式（新增）
    ├── 预览模式
    │   ├── 同时显示FDM和UV
    │   ├── 可以切换显示部分
    │   └── 只读，不能编辑
    │
    └── 编辑模式
        ├── 可以编辑FDM模型
        ├── 可以编辑UV贴图
        └── 实时预览效果
```

### 状态切换

- **预览 → 编辑**：点击编辑按钮或快捷键
- **编辑 → 预览**：点击预览按钮、快捷键或完成编辑
- **预览 → 打印**：点击准备打印按钮

### 代码复用

混合模式可以复用独立模式的编辑器：

```csharp
// 混合模式复用UV和3D模式的编辑器
m_uvEditor = GetComponent<UVEditor>();      // 来自UV模式
m_fdmEditor = GetComponent<ModelEditor>();  // 来自3D模式
m_hybridPreview = new HybridPreview();      // 新增混合预览器
```

## 扩展性设计

### 1. 接口预留

所有后端引擎功能都通过接口定义：
- ✅ 接口文件已创建
- ✅ 参数结构体已定义
- ✅ 异步调用支持
- ✅ 错误处理完善

### 2. 服务化架构

所有引擎作为独立服务：
- ✅ 可以独立开发和部署
- ✅ 可以独立更新
- ✅ 支持多客户端
- ✅ 便于扩展和维护

### 3. 插件化设计

Unity作为插件系统：
- ✅ 可以动态加载
- ✅ 支持多种创作工具
- ✅ 可以建立插件市场

## 端口分配

| 服务 | 端口 | 说明 |
|------|------|------|
| Device Manager Service | 8080 | REST API |
| Device Manager Service | 8081 | WebSocket |
| MCP Server | 8082 | MCP Protocol |
| FDM Slicer Engine | 8083 | REST API |
| UV RIP Engine | 8084 | REST API |
| AI Agent Service | 8085 | REST API |

## 开发建议

### 阶段1：基础框架（1-2周）

1. Qt主应用框架
2. Unity集成（基础）
3. Device Manager Service
4. 基础通信机制

### 阶段2：Unity功能集成（2-3周）

1. Unity功能桥接层
2. UV模式集成
3. 3D模式集成
4. 混合模式编辑器（预览+编辑）

### 阶段3：后端服务集成（3-4周）

1. FDM Slicer Engine接口对接
2. UV RIP Engine接口对接
3. 服务客户端实现
4. 完整流程测试

### 阶段4：高级功能（持续）

1. AI Agent集成
2. MCP Server实现
3. 创作者社区
4. 性能优化

## 关键文档

1. **[完整框架设计](COMPLETE_ARCHITECTURE.md)** - 核心设计文档
2. **[混合模式设计](HYBRID_MODE_DESIGN.md)** - 混合模式预览与编辑
3. **[Unity功能集成](UNITY_FEATURE_INTEGRATION.md)** - Unity功能在Qt中的使用
4. **[架构决策](ARCHITECTURE_DECISION.md)** - 架构选择说明

## 总结

### 核心设计原则

1. **服务化架构**：所有后端服务独立，便于维护和扩展
2. **接口预留**：所有引擎功能通过接口定义，便于后期集成
3. **混合模式**：支持预览和编辑两种状态，用户体验好
4. **代码复用**：混合模式复用独立模式的编辑器
5. **完整流程**：从创作到打印的完整工作流

### 关键特性

- ✅ **完整的接口设计**：FDM Slicer和UV RIP Engine接口已定义
- ✅ **服务化架构**：所有服务独立，便于扩展
- ✅ **混合模式支持**：预览和编辑两种状态
- ✅ **代码复用**：Unity编辑器可以复用
- ✅ **完整工作流**：从创作到打印的完整流程

所有设计已完成，接口已预留，可以直接开始开发！

