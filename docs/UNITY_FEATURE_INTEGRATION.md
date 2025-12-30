# Unity功能在Qt中的集成与交互方案

## 问题背景

您已经开发了一个完整的Unity工程（NeXTMakeStudio），包含：
- UV打印模式（创作、发布、预览、编辑UV素材）
- 3D打印模式（创作、发布、预览、编辑3D模型参数）
- 完整的用户交互界面

现在需要将这个Unity工程作为库集成到Qt中，并保持所有功能的可用性。

## 核心挑战

1. **功能保持**：如何保持Unity中的所有功能
2. **交互桥接**：Qt如何调用Unity的功能
3. **双向通信**：Unity如何通知Qt状态变化
4. **二次编辑**：如何在Qt中触发Unity的编辑功能
5. **数据同步**：Qt和Unity之间的数据同步

## 解决方案：Unity功能桥接层

### 架构设计

```
┌─────────────────────────────────────────┐
│         Qt Application                  │
│  ┌────────────────────────────────────┐ │
│  │  Qt UI层                          │ │
│  │  - 模式切换按钮                    │ │
│  │  - 创作工具栏                      │ │
│  │  - 参数设置面板                    │ │
│  │  - 发布对话框                      │ │
│  └──────────┬─────────────────────────┘ │
│             │ 调用Unity功能              │
│  ┌──────────▼─────────────────────────┐ │
│  │  Unity功能桥接层                   │ │
│  │  - 功能调用接口                    │ │
│  │  - 事件监听                        │ │
│  │  - 数据转换                        │ │
│  └──────────┬─────────────────────────┘ │
└─────────────┼───────────────────────────┘
              │ Unity API调用
              ▼
┌─────────────────────────────────────────┐
│      Unity Library (您的NeXTMakeStudio) │
│  ┌────────────────────────────────────┐ │
│  │  Unity场景和功能                   │ │
│  │  - UV打印模式                      │ │
│  │  - 3D打印模式                      │ │
│  │  - 创作工具                        │ │
│  │  - 预览功能                        │ │
│  │  - 编辑功能                        │ │
│  └────────────────────────────────────┘ │
└─────────────────────────────────────────┘
```

## 实现方案

### 方案1：Unity功能接口层（推荐）

在Unity中创建统一的接口层，暴露所有功能给Qt调用。

#### 1. Unity端：创建功能接口

```csharp
// Unity Scripts/NeXTMakeStudioBridge.cs
using UnityEngine;
using System.Runtime.InteropServices;
using System;

public class NeXTMakeStudioBridge : MonoBehaviour
{
    public static NeXTMakeStudioBridge Instance { get; private set; }
    
    // 模式管理
    public enum PrintMode
    {
        UV,
        FDM3D
    }
    
    private PrintMode m_currentMode = PrintMode.UV;
    
    // 事件定义
    public event Action<PrintMode> OnModeChanged;
    public event Action<string> OnModelCreated;
    public event Action<string> OnModelEdited;
    public event Action<string> OnModelPublished;
    public event Action<object> OnParameterChanged;
    
    void Awake()
    {
        Instance = this;
    }
    
    // ========== 模式切换 ==========
    
    /// <summary>
    /// 切换到UV打印模式
    /// </summary>
    [DllImport("__Internal")]
    private static extern void NotifyQtModeChanged(int mode);
    
    public void SwitchToUVMode()
    {
        m_currentMode = PrintMode.UV;
        // 加载UV模式场景或激活UV模式UI
        LoadUVModeScene();
        
        // 通知Qt
        NotifyQtModeChanged(0);
        OnModeChanged?.Invoke(PrintMode.UV);
    }
    
    public void SwitchToFDM3DMode()
    {
        m_currentMode = PrintMode.FDM3D;
        // 加载3D打印模式场景或激活3D模式UI
        LoadFDM3DModeScene();
        
        // 通知Qt
        NotifyQtModeChanged(1);
        OnModeChanged?.Invoke(PrintMode.FDM3D);
    }
    
    // ========== UV模式功能 ==========
    
    /// <summary>
    /// 创建新的UV贴纸
    /// </summary>
    public void CreateNewUVSticker()
    {
        // 调用Unity中的UV编辑器
        var uvEditor = FindObjectOfType<UVEditor>();
        if (uvEditor != null)
        {
            uvEditor.CreateNew();
            OnModelCreated?.Invoke("uv_sticker");
        }
    }
    
    /// <summary>
    /// 编辑UV贴纸
    /// </summary>
    public void EditUVSticker(string stickerPath)
    {
        var uvEditor = FindObjectOfType<UVEditor>();
        if (uvEditor != null)
        {
            uvEditor.LoadSticker(stickerPath);
            uvEditor.EnterEditMode();
            OnModelEdited?.Invoke(stickerPath);
        }
    }
    
    /// <summary>
    /// 预览UV贴纸
    /// </summary>
    public void PreviewUVSticker(string stickerPath)
    {
        var uvPreview = FindObjectOfType<UVPreview>();
        if (uvPreview != null)
        {
            uvPreview.LoadAndPreview(stickerPath);
        }
    }
    
    /// <summary>
    /// 发布UV贴纸
    /// </summary>
    public void PublishUVSticker(string stickerPath, PublishOptions options)
    {
        var uvPublisher = FindObjectOfType<UVPublisher>();
        if (uvPublisher != null)
        {
            uvPublisher.Publish(stickerPath, options);
            OnModelPublished?.Invoke(stickerPath);
        }
    }
    
    // ========== 3D打印模式功能 ==========
    
    /// <summary>
    /// 创建新的3D模型
    /// </summary>
    public void CreateNew3DModel()
    {
        var modelEditor = FindObjectOfType<ModelEditor>();
        if (modelEditor != null)
        {
            modelEditor.CreateNew();
            OnModelCreated?.Invoke("3d_model");
        }
    }
    
    /// <summary>
    /// 编辑3D模型
    /// </summary>
    public void Edit3DModel(string modelPath)
    {
        var modelEditor = FindObjectOfType<ModelEditor>();
        if (modelEditor != null)
        {
            modelEditor.LoadModel(modelPath);
            modelEditor.EnterEditMode();
            OnModelEdited?.Invoke(modelPath);
        }
    }
    
    /// <summary>
    /// 预览3D模型
    /// </summary>
    public void Preview3DModel(string modelPath)
    {
        var modelPreview = FindObjectOfType<ModelPreview>();
        if (modelPreview != null)
        {
            modelPreview.LoadAndPreview(modelPath);
        }
    }
    
    /// <summary>
    /// 编辑3D模型参数
    /// </summary>
    public void EditModelParameters(string modelPath, ModelParameters parameters)
    {
        var parameterEditor = FindObjectOfType<ParameterEditor>();
        if (parameterEditor != null)
        {
            parameterEditor.LoadModel(modelPath);
            parameterEditor.SetParameters(parameters);
            OnParameterChanged?.Invoke(parameters);
        }
    }
    
    /// <summary>
    /// 发布3D模型
    /// </summary>
    public void Publish3DModel(string modelPath, PublishOptions options)
    {
        var modelPublisher = FindObjectOfType<ModelPublisher>();
        if (modelPublisher != null)
        {
            modelPublisher.Publish(modelPath, options);
            OnModelPublished?.Invoke(modelPath);
        }
    }
    
    // ========== 辅助方法 ==========
    
    private void LoadUVModeScene()
    {
        // 加载或激活UV模式相关的场景/UI
        // 例如：SceneManager.LoadScene("UVMode");
    }
    
    private void LoadFDM3DModeScene()
    {
        // 加载或激活3D打印模式相关的场景/UI
        // 例如：SceneManager.LoadScene("FDM3DMode");
    }
    
    // ========== 供Qt调用的C接口 ==========
    
    [DllExport]
    public static void SwitchToUVMode()
    {
        if (Instance != null)
        {
            Instance.SwitchToUVMode();
        }
    }
    
    [DllExport]
    public static void SwitchToFDM3DMode()
    {
        if (Instance != null)
        {
            Instance.SwitchToFDM3DMode();
        }
    }
    
    [DllExport]
    public static void CreateNewUVSticker()
    {
        if (Instance != null)
        {
            Instance.CreateNewUVSticker();
        }
    }
    
    [DllExport]
    public static void EditUVSticker([MarshalAs(UnmanagedType.LPStr)] string path)
    {
        if (Instance != null)
        {
            Instance.EditUVSticker(path);
        }
    }
    
    // ... 其他C接口导出
}
```

#### 2. Qt端：Unity功能封装类

```cpp
// include/unity/NeXTMakeStudioBridge.h
#pragma once

#include <QObject>
#include <QString>
#include <QVariant>
#include <functional>

class UnityWidget;

/**
 * @brief Unity NeXTMakeStudio功能桥接类
 * 
 * 封装Unity的所有功能，供Qt调用
 */
class NeXTMakeStudioBridge : public QObject
{
    Q_OBJECT
    
public:
    enum PrintMode {
        UV = 0,
        FDM3D = 1
    };
    Q_ENUM(PrintMode)
    
    explicit NeXTMakeStudioBridge(UnityWidget* unityWidget, QObject* parent = nullptr);
    ~NeXTMakeStudioBridge();
    
    // ========== 模式切换 ==========
    
    /**
     * @brief 切换到UV打印模式
     */
    Q_INVOKABLE void switchToUVMode();
    
    /**
     * @brief 切换到3D打印模式
     */
    Q_INVOKABLE void switchToFDM3DMode();
    
    /**
     * @brief 获取当前模式
     */
    Q_INVOKABLE PrintMode getCurrentMode() const;
    
    // ========== UV模式功能 ==========
    
    /**
     * @brief 创建新的UV贴纸
     */
    Q_INVOKABLE void createNewUVSticker();
    
    /**
     * @brief 编辑UV贴纸
     * @param stickerPath UV贴纸文件路径
     */
    Q_INVOKABLE void editUVSticker(const QString& stickerPath);
    
    /**
     * @brief 预览UV贴纸
     * @param stickerPath UV贴纸文件路径
     */
    Q_INVOKABLE void previewUVSticker(const QString& stickerPath);
    
    /**
     * @brief 发布UV贴纸
     * @param stickerPath UV贴纸文件路径
     * @param options 发布选项
     */
    Q_INVOKABLE void publishUVSticker(const QString& stickerPath, 
                                     const QVariantMap& options);
    
    // ========== 3D打印模式功能 ==========
    
    /**
     * @brief 创建新的3D模型
     */
    Q_INVOKABLE void createNew3DModel();
    
    /**
     * @brief 编辑3D模型
     * @param modelPath 模型文件路径
     */
    Q_INVOKABLE void edit3DModel(const QString& modelPath);
    
    /**
     * @brief 预览3D模型
     * @param modelPath 模型文件路径
     */
    Q_INVOKABLE void preview3DModel(const QString& modelPath);
    
    /**
     * @brief 编辑3D模型参数
     * @param modelPath 模型文件路径
     * @param parameters 参数映射
     */
    Q_INVOKABLE void editModelParameters(const QString& modelPath,
                                        const QVariantMap& parameters);
    
    /**
     * @brief 发布3D模型
     * @param modelPath 模型文件路径
     * @param options 发布选项
     */
    Q_INVOKABLE void publish3DModel(const QString& modelPath,
                                   const QVariantMap& options);
    
signals:
    /**
     * @brief 模式切换信号
     */
    void modeChanged(PrintMode mode);
    
    /**
     * @brief 模型创建信号
     */
    void modelCreated(const QString& type);
    
    /**
     * @brief 模型编辑信号
     */
    void modelEdited(const QString& modelPath);
    
    /**
     * @brief 模型发布信号
     */
    void modelPublished(const QString& modelPath);
    
    /**
     * @brief 参数变化信号
     */
    void parametersChanged(const QVariantMap& parameters);
    
private slots:
    /**
     * @brief 处理Unity发送的消息
     */
    void onUnityMessage(const QString& message);
    
private:
    UnityWidget* m_unityWidget;
    PrintMode m_currentMode;
    
    // Unity函数指针
    typedef void (*UnityFunction)(const char*);
    
    // 调用Unity函数
    void callUnityFunction(const char* functionName, const QString& param = QString());
};
```

```cpp
// src/unity/NeXTMakeStudioBridge.cpp
#include "unity/NeXTMakeStudioBridge.h"
#include "unity/UnityWidget.h"
#include <QLibrary>

NeXTMakeStudioBridge::NeXTMakeStudioBridge(UnityWidget* unityWidget, QObject* parent)
    : QObject(parent)
    , m_unityWidget(unityWidget)
    , m_currentMode(UV)
{
    // 连接Unity消息
    if (m_unityWidget) {
        connect(m_unityWidget, &UnityWidget::messageReceived,
                this, &NeXTMakeStudioBridge::onUnityMessage);
    }
}

void NeXTMakeStudioBridge::switchToUVMode()
{
    callUnityFunction("SwitchToUVMode");
    m_currentMode = UV;
    emit modeChanged(UV);
}

void NeXTMakeStudioBridge::switchToFDM3DMode()
{
    callUnityFunction("SwitchToFDM3DMode");
    m_currentMode = FDM3D;
    emit modeChanged(FDM3D);
}

void NeXTMakeStudioBridge::createNewUVSticker()
{
    callUnityFunction("CreateNewUVSticker");
    emit modelCreated("uv_sticker");
}

void NeXTMakeStudioBridge::editUVSticker(const QString& stickerPath)
{
    callUnityFunction("EditUVSticker", stickerPath);
    emit modelEdited(stickerPath);
}

void NeXTMakeStudioBridge::previewUVSticker(const QString& stickerPath)
{
    callUnityFunction("PreviewUVSticker", stickerPath);
}

void NeXTMakeStudioBridge::publishUVSticker(const QString& stickerPath, 
                                           const QVariantMap& options)
{
    // 构建发布选项JSON
    QJsonObject jsonOptions;
    for (auto it = options.begin(); it != options.end(); ++it) {
        jsonOptions[it.key()] = QJsonValue::fromVariant(it.value());
    }
    
    QJsonDocument doc(jsonOptions);
    QString optionsJson = QString::fromUtf8(doc.toJson());
    
    // 调用Unity发布功能
    callUnityFunction("PublishUVSticker", QString("%1|%2").arg(stickerPath, optionsJson));
    emit modelPublished(stickerPath);
}

void NeXTMakeStudioBridge::createNew3DModel()
{
    callUnityFunction("CreateNew3DModel");
    emit modelCreated("3d_model");
}

void NeXTMakeStudioBridge::edit3DModel(const QString& modelPath)
{
    callUnityFunction("Edit3DModel", modelPath);
    emit modelEdited(modelPath);
}

void NeXTMakeStudioBridge::preview3DModel(const QString& modelPath)
{
    callUnityFunction("Preview3DModel", modelPath);
}

void NeXTMakeStudioBridge::editModelParameters(const QString& modelPath,
                                              const QVariantMap& parameters)
{
    // 构建参数JSON
    QJsonObject jsonParams;
    for (auto it = parameters.begin(); it != parameters.end(); ++it) {
        jsonParams[it.key()] = QJsonValue::fromVariant(it.value());
    }
    
    QJsonDocument doc(jsonParams);
    QString paramsJson = QString::fromUtf8(doc.toJson());
    
    callUnityFunction("EditModelParameters", QString("%1|%2").arg(modelPath, paramsJson));
    emit parametersChanged(parameters);
}

void NeXTMakeStudioBridge::publish3DModel(const QString& modelPath,
                                         const QVariantMap& options)
{
    QJsonObject jsonOptions;
    for (auto it = options.begin(); it != options.end(); ++it) {
        jsonOptions[it.key()] = QJsonValue::fromVariant(it.value());
    }
    
    QJsonDocument doc(jsonOptions);
    QString optionsJson = QString::fromUtf8(doc.toJson());
    
    callUnityFunction("Publish3DModel", QString("%1|%2").arg(modelPath, optionsJson));
    emit modelPublished(modelPath);
}

void NeXTMakeStudioBridge::onUnityMessage(const QString& message)
{
    // 解析Unity发送的消息
    // 格式: "EventType:Data"
    QStringList parts = message.split(':');
    if (parts.size() < 2) return;
    
    QString eventType = parts[0];
    QString data = parts[1];
    
    if (eventType == "ModeChanged") {
        int mode = data.toInt();
        m_currentMode = static_cast<PrintMode>(mode);
        emit modeChanged(m_currentMode);
    }
    else if (eventType == "ModelCreated") {
        emit modelCreated(data);
    }
    else if (eventType == "ModelEdited") {
        emit modelEdited(data);
    }
    else if (eventType == "ModelPublished") {
        emit modelPublished(data);
    }
    else if (eventType == "ParametersChanged") {
        // 解析参数JSON
        QJsonDocument doc = QJsonDocument::fromJson(data.toUtf8());
        if (doc.isObject()) {
            QVariantMap params = doc.object().toVariantMap();
            emit parametersChanged(params);
        }
    }
}

void NeXTMakeStudioBridge::callUnityFunction(const char* functionName, const QString& param)
{
    if (!m_unityWidget) return;
    
    // 通过Unity Widget调用Unity函数
    m_unityWidget->sendCommand(QString("%1:%2").arg(functionName, param));
}

PrintMode NeXTMakeStudioBridge::getCurrentMode() const
{
    return m_currentMode;
}
```

#### 3. Qt UI集成示例

```cpp
// src/ui/MainWindow.cpp
#include "ui/MainWindow.h"
#include "unity/NeXTMakeStudioBridge.h"
#include "unity/UnityWidget.h"

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setupUI();
    setupUnity();
}

void MainWindow::setupUnity()
{
    // 创建Unity Widget
    m_unityWidget = new UnityWidget(this);
    setCentralWidget(m_unityWidget);
    
    // 创建Unity功能桥接
    m_unityBridge = new NeXTMakeStudioBridge(m_unityWidget, this);
    
    // 连接信号
    connect(m_unityBridge, &NeXTMakeStudioBridge::modeChanged,
            this, &MainWindow::onModeChanged);
    connect(m_unityBridge, &NeXTMakeStudioBridge::modelCreated,
            this, &MainWindow::onModelCreated);
    connect(m_unityBridge, &NeXTMakeStudioBridge::modelEdited,
            this, &MainWindow::onModelEdited);
    connect(m_unityBridge, &NeXTMakeStudioBridge::modelPublished,
            this, &MainWindow::onModelPublished);
}

void MainWindow::setupUI()
{
    // 创建工具栏
    QToolBar* toolBar = addToolBar("创作工具");
    
    // 模式切换按钮
    QAction* uvModeAction = toolBar->addAction("UV模式");
    QAction* fdm3dModeAction = toolBar->addAction("3D打印模式");
    
    connect(uvModeAction, &QAction::triggered, [this]() {
        m_unityBridge->switchToUVMode();
    });
    
    connect(fdm3dModeAction, &QAction::triggered, [this]() {
        m_unityBridge->switchToFDM3DMode();
    });
    
    // UV模式工具
    QAction* createUVAction = toolBar->addAction("新建UV贴纸");
    QAction* editUVAction = toolBar->addAction("编辑UV贴纸");
    QAction* previewUVAction = toolBar->addAction("预览UV贴纸");
    
    connect(createUVAction, &QAction::triggered, [this]() {
        m_unityBridge->createNewUVSticker();
    });
    
    connect(editUVAction, &QAction::triggered, [this]() {
        QString path = QFileDialog::getOpenFileName(this, "选择UV贴纸", 
                                                    "", "UV Files (*.uv *.png)");
        if (!path.isEmpty()) {
            m_unityBridge->editUVSticker(path);
        }
    });
    
    connect(previewUVAction, &QAction::triggered, [this]() {
        QString path = QFileDialog::getOpenFileName(this, "选择UV贴纸", 
                                                    "", "UV Files (*.uv *.png)");
        if (!path.isEmpty()) {
            m_unityBridge->previewUVSticker(path);
        }
    });
    
    // 3D模式工具
    QAction* create3DAction = toolBar->addAction("新建3D模型");
    QAction* edit3DAction = toolBar->addAction("编辑3D模型");
    QAction* preview3DAction = toolBar->addAction("预览3D模型");
    
    connect(create3DAction, &QAction::triggered, [this]() {
        m_unityBridge->createNew3DModel();
    });
    
    connect(edit3DAction, &QAction::triggered, [this]() {
        QString path = QFileDialog::getOpenFileName(this, "选择3D模型", 
                                                    "", "3D Files (*.stl *.obj *.fbx)");
        if (!path.isEmpty()) {
            m_unityBridge->edit3DModel(path);
        }
    });
    
    connect(preview3DAction, &QAction::triggered, [this]() {
        QString path = QFileDialog::getOpenFileName(this, "选择3D模型", 
                                                    "", "3D Files (*.stl *.obj *.fbx)");
        if (!path.isEmpty()) {
            m_unityBridge->preview3DModel(path);
        }
    });
    
    // 参数编辑面板
    m_parameterPanel = new ParameterEditPanel(this);
    addDockWidget(Qt::RightDockWidgetArea, m_parameterPanel);
    
    connect(m_unityBridge, &NeXTMakeStudioBridge::parametersChanged,
            m_parameterPanel, &ParameterEditPanel::updateParameters);
}

void MainWindow::onModeChanged(NeXTMakeStudioBridge::PrintMode mode)
{
    // 更新UI以反映当前模式
    if (mode == NeXTMakeStudioBridge::UV) {
        statusBar()->showMessage("当前模式：UV打印模式");
    } else {
        statusBar()->showMessage("当前模式：3D打印模式");
    }
}

void MainWindow::onModelCreated(const QString& type)
{
    statusBar()->showMessage(QString("已创建：%1").arg(type), 3000);
}

void MainWindow::onModelEdited(const QString& modelPath)
{
    statusBar()->showMessage(QString("正在编辑：%1").arg(modelPath));
}

void MainWindow::onModelPublished(const QString& modelPath)
{
    statusBar()->showMessage(QString("已发布：%1").arg(modelPath), 3000);
    // 可以显示发布成功对话框
    QMessageBox::information(this, "发布成功", 
                            QString("模型已成功发布：\n%1").arg(modelPath));
}
```

#### 4. 参数编辑面板

```cpp
// include/ui/ParameterEditPanel.h
class ParameterEditPanel : public QDockWidget
{
    Q_OBJECT
    
public:
    explicit ParameterEditPanel(QWidget* parent = nullptr);
    
public slots:
    /**
     * @brief 更新参数显示
     */
    void updateParameters(const QVariantMap& parameters);
    
    /**
     * @brief 应用参数修改
     */
    void applyParameters();
    
signals:
    /**
     * @brief 参数修改信号
     */
    void parametersChanged(const QVariantMap& parameters);
    
private:
    QFormLayout* m_layout;
    QMap<QString, QWidget*> m_parameterWidgets;
    QVariantMap m_currentParameters;
};
```

```cpp
// src/ui/ParameterEditPanel.cpp
void ParameterEditPanel::updateParameters(const QVariantMap& parameters)
{
    m_currentParameters = parameters;
    
    // 清除旧控件
    QLayoutItem* item;
    while ((item = m_layout->takeAt(0)) != nullptr) {
        delete item->widget();
        delete item;
    }
    m_parameterWidgets.clear();
    
    // 创建参数控件
    for (auto it = parameters.begin(); it != parameters.end(); ++it) {
        QString key = it.key();
        QVariant value = it.value();
        
        QWidget* widget = nullptr;
        
        if (value.type() == QVariant::Double || value.type() == QVariant::Int) {
            QDoubleSpinBox* spinBox = new QDoubleSpinBox(this);
            spinBox->setValue(value.toDouble());
            widget = spinBox;
        }
        else if (value.type() == QVariant::Bool) {
            QCheckBox* checkBox = new QCheckBox(this);
            checkBox->setChecked(value.toBool());
            widget = checkBox;
        }
        else if (value.type() == QVariant::String) {
            QLineEdit* lineEdit = new QLineEdit(this);
            lineEdit->setText(value.toString());
            widget = lineEdit;
        }
        
        if (widget) {
            m_layout->addRow(key, widget);
            m_parameterWidgets[key] = widget;
        }
    }
}

void ParameterEditPanel::applyParameters()
{
    QVariantMap newParameters;
    
    for (auto it = m_parameterWidgets.begin(); it != m_parameterWidgets.end(); ++it) {
        QString key = it.key();
        QWidget* widget = it.value();
        
        QVariant value;
        if (QDoubleSpinBox* spinBox = qobject_cast<QDoubleSpinBox*>(widget)) {
            value = spinBox->value();
        }
        else if (QCheckBox* checkBox = qobject_cast<QCheckBox*>(widget)) {
            value = checkBox->isChecked();
        }
        else if (QLineEdit* lineEdit = qobject_cast<QLineEdit*>(widget)) {
            value = lineEdit->text();
        }
        
        newParameters[key] = value;
    }
    
    emit parametersChanged(newParameters);
}
```

## 使用流程示例

### 场景1：用户在Qt中创建UV贴纸

```
1. 用户在Qt工具栏点击"新建UV贴纸"
   ↓
2. Qt调用 m_unityBridge->createNewUVSticker()
   ↓
3. Unity Bridge调用Unity的CreateNewUVSticker()
   ↓
4. Unity加载UV编辑器场景，显示UV编辑界面
   ↓
5. 用户在Unity中编辑UV贴纸
   ↓
6. Unity通过消息通知Qt：模型已创建
   ↓
7. Qt更新UI，显示创建成功
```

### 场景2：用户在Qt中编辑3D模型参数

```
1. 用户在Qt中打开3D模型文件
   ↓
2. Qt调用 m_unityBridge->edit3DModel(modelPath)
   ↓
3. Unity加载模型并进入编辑模式
   ↓
4. 用户在Qt的参数面板修改参数
   ↓
5. Qt调用 m_unityBridge->editModelParameters(modelPath, parameters)
   ↓
6. Unity应用参数，实时更新模型显示
   ↓
7. Unity通过消息通知Qt：参数已更新
   ↓
8. Qt更新参数面板显示
```

### 场景3：模式切换

```
1. 用户在Qt工具栏点击"切换到UV模式"
   ↓
2. Qt调用 m_unityBridge->switchToUVMode()
   ↓
3. Unity切换到UV模式场景
   ↓
4. Unity通过消息通知Qt：模式已切换
   ↓
5. Qt更新工具栏和菜单，显示UV模式相关工具
```

## 关键技术点

### 1. Unity函数导出

使用 `[DllExport]` 或 `[DllImport]` 导出Unity函数供Qt调用。

### 2. 双向通信

- **Qt → Unity**：通过函数调用
- **Unity → Qt**：通过消息/事件

### 3. 数据传递

- 简单参数：直接传递字符串
- 复杂数据：使用JSON格式

### 4. 状态同步

- Unity状态变化通过事件通知Qt
- Qt状态变化通过函数调用通知Unity

## 注意事项

1. **线程安全**：确保Unity调用在主线程
2. **资源管理**：Unity资源路径需要适配
3. **错误处理**：处理Unity调用失败的情况
4. **性能优化**：避免频繁的Qt ↔ Unity通信

## 总结

**Unity功能在Qt中的集成方案**：

1. ✅ **功能保持**：Unity中的所有功能都可以通过接口调用
2. ✅ **交互支持**：Qt可以调用Unity的所有功能
3. ✅ **二次编辑**：通过参数面板和功能桥接实现
4. ✅ **双向通信**：Qt ↔ Unity双向通信
5. ✅ **数据同步**：实时同步状态和参数

**关键实现**：
- Unity端：创建统一的功能接口层
- Qt端：封装Unity功能为Qt类
- 通信：通过函数调用和消息传递
- UI集成：Qt工具栏和面板调用Unity功能

这样，您的Unity工程（NeXTMakeStudio）的所有功能都可以在Qt中完整使用，并且支持二次编辑和交互。

## 混合模式预览和编辑

### 设计建议

**推荐：在混合模式编辑器中同时支持预览和编辑两种状态**

虽然您的NeXTMakeStudio中UV模式和3D打印模式是独立的，但为了支持混合打印，建议在混合模式编辑器中：

1. **支持预览模式**：
   - 同时显示FDM模型和UV贴图的组合效果
   - 可以旋转、缩放、平移查看
   - 可以切换显示FDM部分、UV部分或组合效果

2. **支持编辑模式**：
   - 可以编辑FDM模型部分
   - 可以编辑UV贴图部分
   - 编辑时显示实时预览

3. **模式切换**：
   - 工具栏按钮切换
   - 快捷键切换（如Space键）
   - 编辑完成后自动进入预览模式

### 实现示例

```csharp
// Unity混合模式编辑器
public class HybridModeEditor : MonoBehaviour
{
    public enum EditorMode { Preview, Edit }
    private EditorMode m_currentMode = EditorMode.Preview;
    
    // 切换到预览模式
    public void SwitchToPreviewMode()
    {
        m_currentMode = EditorMode.Preview;
        // 禁用编辑工具，启用预览
    }
    
    // 切换到编辑模式
    public void SwitchToEditMode()
    {
        m_currentMode = EditorMode.Edit;
        // 启用编辑工具，显示实时预览
    }
}
```

**优势**：
- ✅ 用户可以在同一个界面中预览和编辑
- ✅ 工作流顺畅：预览 → 编辑 → 预览 → 打印
- ✅ 实时反馈：编辑时可以看到效果
- ✅ 不需要维护两套独立的编辑器

详细设计请参考: [完整框架设计文档](COMPLETE_ARCHITECTURE.md)

