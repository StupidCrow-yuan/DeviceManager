# Unity集成到Qt的技术方案

## 问题1：Unity App能否直接集成到Qt中？

**答案：可以，但需要一些适配工作。**

### 集成方案

#### 方案1：Unity as a Library (UaaL) - 推荐

Unity 2021.2+ 支持将Unity项目编译为库，可以嵌入到原生应用中。

**优点**：
- ✅ Unity代码可以直接使用
- ✅ 性能好（无进程间通信开销）
- ✅ 集成紧密

**缺点**：
- ⚠️ 需要重新编译Unity项目
- ⚠️ 平台特定（Windows/Mac/Linux需要分别编译）

**实现步骤**：

1. **Unity项目配置**
   ```
   File → Build Settings → Platform → Player Settings
   - 选择目标平台（Windows/Mac/Linux）
   - 启用 "Unity as a Library"
   ```

2. **编译Unity库**
   ```bash
   # Unity命令行编译
   Unity -batchmode -quit -projectPath ./unity_project \
     -buildTarget Win64 -buildLibrary
   ```

3. **Qt中集成**
   ```cpp
   // Qt中使用Unity库
   #include <QWidget>
   
   class UnityWidget : public QWidget {
       Q_OBJECT
   public:
       UnityWidget(QWidget* parent = nullptr);
       
   private:
       void* m_unityHandle;  // Unity库句柄
   };
   ```

#### 方案2：Unity独立进程 + IPC通信

Unity作为独立进程运行，通过进程间通信与Qt交互。

**优点**：
- ✅ Unity项目无需修改
- ✅ 可以独立更新Unity应用
- ✅ 进程隔离，稳定性好

**缺点**：
- ⚠️ 需要实现IPC通信
- ⚠️ 有进程间通信开销

**实现步骤**：

1. **Qt端启动Unity进程**
   ```cpp
   class UnityProcessManager {
   public:
       void startUnity(const QString& unityPath) {
           m_unityProcess = new QProcess(this);
           m_unityProcess->start(unityPath, QStringList() << "-parentHWND" 
                                << QString::number((qintptr)parentWidget()->winId()));
           
           // 建立通信
           connect(m_unityProcess, &QProcess::readyRead, 
                   this, &UnityProcessManager::onUnityOutput);
       }
       
       void sendCommand(const QString& command) {
           // 通过命名管道或TCP发送命令
           m_pipe->write(command.toUtf8());
       }
       
   private:
       QProcess* m_unityProcess;
       QLocalSocket* m_pipe;  // 命名管道
   };
   ```

2. **Unity端接收命令**
   ```csharp
   // Unity C#脚本
   public class QtBridge : MonoBehaviour {
       private NamedPipeClientStream pipe;
       
       void Start() {
           // 连接到Qt进程
           pipe = new NamedPipeClientStream(".", "UnityQtPipe", 
                                            PipeDirection.InOut);
           pipe.Connect();
           
           StartCoroutine(ReadCommands());
       }
       
       IEnumerator ReadCommands() {
           while (true) {
               if (pipe.IsConnected && pipe.DataAvailable) {
                   byte[] buffer = new byte[1024];
                   int bytesRead = pipe.Read(buffer, 0, buffer.Length);
                   string command = Encoding.UTF8.GetString(buffer, 0, bytesRead);
                   ProcessCommand(command);
               }
               yield return new WaitForSeconds(0.1f);
           }
       }
       
       void ProcessCommand(string command) {
           // 处理Qt发送的命令
           // 例如：加载模型、设置参数等
       }
   }
   ```

#### 方案3：Unity WebGL + QWebEngineView

将Unity编译为WebGL，在Qt中使用QWebEngineView加载。

**优点**：
- ✅ 跨平台好
- ✅ 易于部署

**缺点**：
- ❌ 性能较差
- ❌ 功能受限

**不推荐用于桌面应用**

### 推荐方案：Unity as a Library (UaaL)

对于您的场景，推荐使用**Unity as a Library**方案：

1. **开发阶段**：Unity独立开发，正常测试
2. **集成阶段**：编译为库，嵌入Qt
3. **运行时**：Unity作为Qt的一个Widget运行

### 集成示例代码

#### Qt端

```cpp
// unity_widget.h
#pragma once

#include <QWidget>
#include <QTimer>

class UnityWidget : public QWidget {
    Q_OBJECT
    
public:
    explicit UnityWidget(QWidget* parent = nullptr);
    ~UnityWidget();
    
    // 加载模型
    void loadModel(const QString& modelPath);
    
    // 设置参数
    void setParameter(const QString& key, const QVariant& value);
    
signals:
    void modelLoaded(const QString& modelPath);
    void parameterChanged(const QString& key, const QVariant& value);
    
protected:
    void resizeEvent(QResizeEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;
    
private slots:
    void onUnityReady();
    
private:
    void* m_unityHandle;
    void* m_unityContext;
    QTimer* m_updateTimer;
    
    // Unity函数指针
    typedef void (*UnityInitFunc)(void*);
    typedef void (*UnityUpdateFunc)();
    typedef void (*UnityShutdownFunc)();
    
    UnityInitFunc m_unityInit;
    UnityUpdateFunc m_unityUpdate;
    UnityShutdownFunc m_unityShutdown;
};
```

```cpp
// unity_widget.cpp
#include "unity_widget.h"
#include <QLibrary>
#include <QResizeEvent>

UnityWidget::UnityWidget(QWidget* parent)
    : QWidget(parent)
    , m_unityHandle(nullptr)
    , m_unityContext(nullptr)
{
    setAttribute(Qt::WA_NativeWindow);
    setAttribute(Qt::WA_PaintOnScreen);
    
    // 加载Unity库
    QLibrary unityLib("UnityPlayer");
    if (unityLib.load()) {
        m_unityInit = (UnityInitFunc)unityLib.resolve("UnityInit");
        m_unityUpdate = (UnityUpdateFunc)unityLib.resolve("UnityUpdate");
        m_unityShutdown = (UnityShutdownFunc)unityLib.resolve("UnityShutdown");
        
        if (m_unityInit) {
            m_unityContext = m_unityInit(winId());
        }
    }
    
    // 定时更新Unity
    m_updateTimer = new QTimer(this);
    connect(m_updateTimer, &QTimer::timeout, this, [this]() {
        if (m_unityUpdate) {
            m_unityUpdate();
        }
    });
    m_updateTimer->start(16);  // 60 FPS
}

void UnityWidget::loadModel(const QString& modelPath) {
    // 通过Unity API加载模型
    // 具体实现取决于Unity暴露的接口
    emit modelLoaded(modelPath);
}

void UnityWidget::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    // 通知Unity窗口大小变化
}
```

#### Unity端适配

```csharp
// Unity C#脚本 - QtBridge.cs
using UnityEngine;
using System.Runtime.InteropServices;

public class QtBridge : MonoBehaviour {
    [DllImport("QtApp")]
    private static extern void SendToQt(string message);
    
    public static QtBridge Instance { get; private set; }
    
    void Awake() {
        Instance = this;
    }
    
    // 供Qt调用的接口
    public void LoadModel(string modelPath) {
        // 加载模型逻辑
        StartCoroutine(LoadModelCoroutine(modelPath));
    }
    
    IEnumerator LoadModelCoroutine(string modelPath) {
        // 加载模型
        yield return null;
        
        // 通知Qt加载完成
        SendToQt($"ModelLoaded:{modelPath}");
    }
    
    // 接收Qt命令
    public void ProcessQtCommand(string command) {
        string[] parts = command.Split(':');
        string action = parts[0];
        string data = parts.Length > 1 ? parts[1] : "";
        
        switch (action) {
            case "LoadModel":
                LoadModel(data);
                break;
            case "SetParameter":
                // 处理参数设置
                break;
        }
    }
}
```

### 注意事项

1. **窗口管理**
   - Unity窗口需要嵌入Qt Widget
   - 需要处理窗口大小变化
   - 需要处理焦点切换

2. **事件传递**
   - Qt事件需要传递给Unity
   - Unity事件需要传递给Qt
   - 需要实现双向事件桥接

3. **资源管理**
   - Unity资源路径需要适配
   - 资源加载需要考虑相对路径

4. **线程安全**
   - Unity渲染在主线程
   - Qt UI在主线程
   - 需要确保线程安全

## Unity功能在Qt中的使用

对于已经开发完成的Unity工程（如NeXTMakeStudio），如何在Qt中使用所有功能？

**详细方案请参考**: [Unity功能集成文档](UNITY_FEATURE_INTEGRATION.md)

**核心要点**：
1. 在Unity中创建功能接口层，暴露所有功能
2. 在Qt中封装Unity功能为Qt类
3. 通过函数调用和消息传递实现双向通信
4. Qt UI通过桥接类调用Unity功能

**示例**：
```cpp
// Qt中调用Unity功能
m_unityBridge->switchToUVMode();           // 切换模式
m_unityBridge->createNewUVSticker();       // 创建UV贴纸
m_unityBridge->edit3DModel(modelPath);     // 编辑3D模型
m_unityBridge->editModelParameters(path, params); // 编辑参数
```

## 总结

**Unity App可以直接集成到Qt中**，推荐使用**Unity as a Library**方案：

- ✅ Unity代码可以直接使用
- ✅ 性能好
- ✅ 集成紧密
- ⚠️ 需要重新编译Unity项目为库
- ⚠️ 需要实现Qt ↔ Unity通信桥接

**开发流程**：
1. 独立开发Unity应用（正常开发测试）
2. 编译为Unity库
3. 在Qt中集成Unity库
4. 实现通信桥接
5. 创建功能接口层，暴露Unity功能给Qt使用

