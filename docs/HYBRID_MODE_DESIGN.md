# 混合模式预览与编辑设计

## 问题：是否应该在编辑预览窗口中同时支持预览和编辑两种状态？

**答案：强烈推荐同时支持预览和编辑两种状态。**

## 设计理由

### 1. 用户体验优势

**单一界面，无缝切换**：
- 用户不需要在多个窗口之间切换
- 预览和编辑在同一个界面中完成
- 工作流更顺畅：预览 → 编辑 → 预览 → 打印

**实时反馈**：
- 编辑时可以看到实时预览效果
- 参数调整立即反映在预览中
- 减少试错成本

### 2. 工作流优势

**典型工作流**：
```
1. 创建混合项目
   ↓
2. 编辑FDM模型（编辑模式）
   ↓
3. 预览效果（预览模式）
   ↓
4. 编辑UV贴图（编辑模式）
   ↓
5. 预览混合效果（预览模式）
   ↓
6. 如果满意，准备打印
   ↓
7. 后端处理（FDM Slicer + UV RIP）
   ↓
8. 提交打印任务
```

如果预览和编辑分离，用户需要在两个界面之间频繁切换，体验不佳。

### 3. 资源利用

**统一编辑器**：
- 不需要维护两套独立的编辑器
- 代码复用率高
- 维护成本低

## 实现方案

### Unity端实现

```csharp
// Unity混合模式编辑器
public class HybridModeEditor : MonoBehaviour
{
    public enum EditorMode
    {
        Preview,    // 预览模式
        Edit        // 编辑模式
    }
    
    private EditorMode m_currentMode = EditorMode.Preview;
    
    // FDM编辑器
    private ModelEditor m_fdmEditor;
    
    // UV编辑器
    private UVEditor m_uvEditor;
    
    // 混合预览器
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
        if (m_hybridPreview != null)
        {
            m_hybridPreview.EnablePreview();
            m_hybridPreview.Preview(m_fdmModel, m_uvSurface);
        }
        
        // 显示预览UI
        ShowPreviewUI();
        
        // 通知Qt
        NotifyQtModeChanged(false); // false = 预览模式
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
        
        // 保持预览显示（实时预览）
        if (m_hybridPreview != null)
        {
            m_hybridPreview.EnableRealTimePreview();
        }
        
        // 显示编辑UI
        ShowEditUI();
        
        // 通知Qt
        NotifyQtModeChanged(true); // true = 编辑模式
    }
    
    /// <summary>
    /// 编辑FDM模型（在编辑模式下）
    /// </summary>
    public void EditFDMModel()
    {
        if (m_currentMode == EditorMode.Edit && m_fdmEditor != null)
        {
            m_fdmEditor.EnterEditMode();
            // 实时预览更新
            m_hybridPreview.UpdateFDMPreview(m_fdmModel);
        }
    }
    
    /// <summary>
    /// 编辑UV贴图（在编辑模式下）
    /// </summary>
    public void EditUVTexture()
    {
        if (m_currentMode == EditorMode.Edit && m_uvEditor != null)
        {
            m_uvEditor.EnterEditMode();
            // 实时预览更新
            m_hybridPreview.UpdateUVPreview(m_uvSurface);
        }
    }
}
```

### Qt端集成

```cpp
// Qt混合模式桥接
class HybridModeBridge : public QObject
{
    Q_OBJECT
    
public:
    // 模式切换
    Q_INVOKABLE void switchToPreviewMode();
    Q_INVOKABLE void switchToEditMode();
    
    // 编辑功能
    Q_INVOKABLE void editFDMModel();
    Q_INVOKABLE void editUVTexture();
    
    // 预览功能
    Q_INVOKABLE void previewHybrid();
    
    // 准备打印
    Q_INVOKABLE void prepareForPrint();
    
signals:
    void modeChanged(bool isEditMode);
    
private:
    UnityWidget* m_unityWidget;
    bool m_isEditMode = false;
};
```

### Qt UI设计

```cpp
// Qt主窗口工具栏
void MainWindow::setupHybridModeUI()
{
    // 模式切换按钮
    QAction* previewModeAction = toolBar->addAction("预览模式");
    QAction* editModeAction = toolBar->addAction("编辑模式");
    
    connect(previewModeAction, &QAction::triggered, [this]() {
        m_hybridBridge->switchToPreviewMode();
        updateUIForPreviewMode();
    });
    
    connect(editModeAction, &QAction::triggered, [this]() {
        m_hybridBridge->switchToEditMode();
        updateUIForEditMode();
    });
    
    // 编辑工具（仅在编辑模式下可用）
    QAction* editFDMAction = toolBar->addAction("编辑FDM模型");
    QAction* editUVAction = toolBar->addAction("编辑UV贴图");
    
    connect(editFDMAction, &QAction::triggered, [this]() {
        if (m_isEditMode) {
            m_hybridBridge->editFDMModel();
        }
    });
    
    connect(editUVAction, &QAction::triggered, [this]() {
        if (m_isEditMode) {
            m_hybridBridge->editUVTexture();
        }
    });
    
    // 准备打印按钮
    QAction* preparePrintAction = toolBar->addAction("准备打印");
    connect(preparePrintAction, &QAction::triggered, [this]() {
        m_hybridBridge->prepareForPrint();
    });
}

void MainWindow::updateUIForPreviewMode()
{
    // 禁用编辑工具
    editFDMAction->setEnabled(false);
    editUVAction->setEnabled(false);
    
    // 启用预览相关工具
    previewAction->setEnabled(true);
}

void MainWindow::updateUIForEditMode()
{
    // 启用编辑工具
    editFDMAction->setEnabled(true);
    editUVAction->setEnabled(true);
    
    // 保持预览可用（实时预览）
    previewAction->setEnabled(true);
}
```

## 状态管理

### 状态机设计

```
[初始状态]
    ↓
[预览模式]
    ├─→ [编辑模式] (点击编辑按钮)
    │       ├─→ 编辑FDM模型
    │       ├─→ 编辑UV贴图
    │       └─→ [预览模式] (点击预览按钮或完成编辑)
    │
    └─→ [准备打印] (点击打印按钮)
            ↓
        [后端处理]
            ↓
        [打印任务]
```

### 状态切换规则

1. **预览 → 编辑**：
   - 用户点击"编辑"按钮
   - 或按快捷键（如`E`键）
   - 保持当前视角和选择

2. **编辑 → 预览**：
   - 用户点击"预览"按钮
   - 或按快捷键（如`Space`键）
   - 或编辑完成后自动切换
   - 保持当前视角和选择

3. **预览 → 打印**：
   - 用户点击"准备打印"按钮
   - 自动切换到预览模式（如果当前是编辑模式）
   - 导出模型和贴图
   - 调用后端服务处理

## 与独立模式的关系

### 保持独立模式的完整性

虽然混合模式支持预览和编辑，但**UV模式和3D打印模式仍然保持独立**：

```
NeXTMakeStudio
├── UV模式（独立）
│   ├── UV编辑器
│   ├── UV预览器
│   └── UV发布
│
├── 3D打印模式（独立）
│   ├── 3D模型编辑器
│   ├── 3D预览器
│   └── 3D发布
│
└── 混合模式（新增）
    ├── 混合编辑器（预览+编辑）
    ├── FDM编辑器（复用3D模式）
    ├── UV编辑器（复用UV模式）
    └── 混合预览器
```

### 代码复用

混合模式可以复用独立模式的编辑器：

```csharp
public class HybridModeEditor : MonoBehaviour
{
    // 复用UV模式的编辑器
    private UVEditor m_uvEditor; // 来自UV模式
    
    // 复用3D模式的编辑器
    private ModelEditor m_fdmEditor; // 来自3D模式
    
    // 混合预览器（新增）
    private HybridPreview m_hybridPreview;
    
    void Start()
    {
        // 复用现有编辑器
        m_uvEditor = GetComponent<UVEditor>();
        m_fdmEditor = GetComponent<ModelEditor>();
        
        // 创建混合预览器
        m_hybridPreview = gameObject.AddComponent<HybridPreview>();
    }
}
```

## 后期打印流程

### 完整流程

```
用户在混合模式中完成设计
    ↓
切换到预览模式，查看最终效果
    ↓
点击"准备打印"按钮
    ↓
Unity导出FDM模型和UV贴图
    ↓
Qt接收导出文件
    ↓
并行调用后端服务：
    ├─→ FDM Slicer Engine（处理FDM模型）
    └─→ UV RIP Engine（处理UV贴图）
    ↓
等待处理完成
    ↓
获取处理结果：
    ├─→ FDM: G-code文件
    └─→ UV: 分色通道文件
    ↓
提交混合打印任务到Device Manager
    ↓
Hybrid Coordinator协调打印
    ↓
打印完成
```

### Qt端实现

```cpp
void MainWindow::onPrepareHybridPrint()
{
    // 1. 确保在预览模式
    if (m_isEditMode) {
        m_hybridBridge->switchToPreviewMode();
    }
    
    // 2. Unity准备打印（导出模型和贴图）
    m_hybridBridge->prepareForPrint();
    
    // 3. 显示处理对话框
    showProcessingDialog("正在处理打印文件...");
    
    // 4. 异步处理
    std::thread([this]() {
        // 调用FDM Slicer Engine
        auto fdmFuture = m_slicerClient->sliceModel(
            m_fdmModelPath, m_slicingParams
        );
        
        // 调用UV RIP Engine
        auto ripFuture = m_ripClient->processImage(
            m_uvTexturePath, m_ripParams
        );
        
        // 等待处理完成
        auto fdmResult = fdmFuture.get();
        auto ripResult = ripFuture.get();
        
        // 在主线程更新UI
        QMetaObject::invokeMethod(this, [this, fdmResult, ripResult]() {
            hideProcessingDialog();
            
            if (fdmResult.success && ripResult.success) {
                // 提交混合打印任务
                submitHybridPrintTask(fdmResult, ripResult);
            } else {
                showErrorDialog("处理失败: " + 
                    (fdmResult.success ? "" : fdmResult.errorMessage) +
                    (ripResult.success ? "" : ripResult.errorMessage));
            }
        });
    }).detach();
}
```

## 优势总结

### 1. 用户体验

- ✅ **单一界面**：预览和编辑在同一个界面
- ✅ **无缝切换**：模式切换流畅自然
- ✅ **实时反馈**：编辑时实时预览
- ✅ **工作流顺畅**：预览 → 编辑 → 预览 → 打印

### 2. 开发维护

- ✅ **代码复用**：复用UV和3D模式的编辑器
- ✅ **统一管理**：状态管理清晰
- ✅ **易于扩展**：可以轻松添加新功能

### 3. 性能

- ✅ **按需渲染**：预览模式优化渲染
- ✅ **实时预览**：编辑模式实时更新
- ✅ **资源管理**：合理管理资源

## 总结

**强烈推荐在混合模式编辑器中同时支持预览和编辑两种状态**：

1. ✅ **用户体验好**：单一界面，无缝切换
2. ✅ **工作流顺畅**：预览 → 编辑 → 预览 → 打印
3. ✅ **实时反馈**：编辑时可以看到效果
4. ✅ **代码复用**：可以复用独立模式的编辑器
5. ✅ **易于维护**：统一的状态管理

**实现要点**：
- 使用状态机管理预览/编辑模式
- 提供工具栏按钮和快捷键切换
- 编辑时显示实时预览
- 预览时禁用编辑工具
- 准备打印时自动切换到预览模式

这样设计既保持了UV模式和3D打印模式的独立性，又支持了混合打印的完整工作流。

