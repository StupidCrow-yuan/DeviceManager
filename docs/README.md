# Device Manager Service 文档索引

## 核心文档

### Device Manager Service 独立架构
- **[设备管理系统完整架构](DEVICE_MANAGER_COMPLETE_ARCHITECTURE.md)** ⭐ **最新完整文档（推荐）**
  - 系统概述和核心特性
  - 完整架构图（整合所有最新功能）
  - 核心模块详解
  - 多喷头支持架构
  - 完整流程图
  - 数据流设计
  - 接口定义
  - 部署架构

- **[Device Manager Service 独立架构](DEVICE_MANAGER_ARCHITECTURE.md)**
  - Device Manager Service的职责边界
  - 内部模块架构
  - 文件结构
  - 在整个系统中的位置
  - 与Bambu Studio的对比

### Bambu Studio对比和改进
- **[Bambu Studio对比分析](BAMBU_STUDIO_COMPARISON.md)**
  - Bambu Studio设备管理核心思想
  - 与当前系统的对比
  - 当前系统的特殊需求
  - 改进建议

- **[设备管理改进方案](DEVICE_MANAGER_IMPROVEMENTS.md)**
  - 批次管理模块设计
  - 电源管理模块设计
  - 多喷头设备支持
  - 任务队列增强
  - 集成方案

## 完整系统架构

- **[完整系统架构](COMPLETE_SYSTEM_ARCHITECTURE.md)**
  - 整个系统的架构图
  - 各服务的职责划分
  - 服务间通信
  - 数据流

## 流程图

- **[Device Manager Service 流程图](DEVICE_MANAGER_FLOWCHARTS.md)**
  - 设备发现流程
  - 设备连接流程
  - 任务执行流程
  - FDM/UV打印流程
  - 混合打印流程
  - 状态监控流程

- **[多喷头流程图](MULTI_PRINTHEAD_FLOWCHARTS.md)**
  - 设备初始化流程（多喷头）
  - 单喷头任务执行流程
  - 多喷头任务执行流程（GCODE）
  - 喷头切换流程
  - 纯UV多喷头打印流程（CMYKW）
  - 纯FDM多喷头打印流程（双色）
  - Hybrid设备混合打印流程
  - 复杂混合组合打印流程
  - 喷头状态监控流程

## 混合打印

- **[混合打印模式分析](HYBRID_PRINTING_MODES.md)**
  - 单设备混合打印
  - 双设备混合打印
  - 可行性分析

- **[混合打印架构设计](HYBRID_PRINTING_ARCHITECTURE.md)**
  - 架构设计
  - 模块说明

- **[混合打印完整架构](HYBRID_PRINTING_COMPLETE_ARCHITECTURE.md)**
  - 完整架构说明

## 迁移和测试

- **[迁移指南](DEVICE_MANAGER_MIGRATION_GUIDE.md)**
  - 从虚拟设备迁移到真实设备
  - 集成到完整系统
  - 测试策略

- **[快速开始](QUICK_START.md)**
  - 编译和运行
  - 测试程序使用

- **[设备管理模块说明](DEVICE_MANAGER_MODULE.md)**
  - 各模块核心思想
  - 实现细节

- **[设备管理测试](DEVICE_MANAGER_TESTING.md)**
  - 测试程序说明

- **[测试用例](DEVICE_MANAGER_TEST_CASES.md)**
  - 完整测试用例文档
  - 单设备单喷头测试
  - 单设备多喷头测试
  - 多设备管理测试
  - 混合打印测试
  - 错误处理测试

## 多喷头支持

- **[多喷头架构设计](MULTI_PRINTHEAD_ARCHITECTURE.md)**
  - 喷头组合类型（纯UV、纯FDM、混合组合）
  - 架构设计
  - 数据结构
  - GCODE工作流
  - 任务类型与喷头选择
  - 喷头切换策略
  - 状态管理
  - 错误处理

- **[多喷头流程图](MULTI_PRINTHEAD_FLOWCHARTS.md)**
  - 各种多喷头场景的流程图

## 其他文档

- **[架构文档](ARCHITECTURE.md)**
  - 整体架构说明

- **[架构重构说明](ARCHITECTURE_REFACTOR.md)**
  - HybridCoordinator重构说明

## 文档阅读顺序建议

### 对于初学者
1. [快速开始](QUICK_START.md) - 先跑通demo
2. [Device Manager Service 独立架构](DEVICE_MANAGER_ARCHITECTURE.md) - 了解Device Manager的职责
3. [设备管理模块说明](DEVICE_MANAGER_MODULE.md) - 了解各模块功能
4. [Device Manager Service 流程图](DEVICE_MANAGER_FLOWCHARTS.md) - 了解工作流程

### 对于开发者
1. [Device Manager Service 独立架构](DEVICE_MANAGER_ARCHITECTURE.md) - 了解架构
2. [完整系统架构](COMPLETE_SYSTEM_ARCHITECTURE.md) - 了解系统整体
3. [混合打印架构设计](HYBRID_PRINTING_ARCHITECTURE.md) - 了解混合打印
4. [迁移指南](DEVICE_MANAGER_MIGRATION_GUIDE.md) - 了解如何迁移

### 对于架构师
1. [完整系统架构](COMPLETE_SYSTEM_ARCHITECTURE.md) - 系统整体架构
2. [Device Manager Service 独立架构](DEVICE_MANAGER_ARCHITECTURE.md) - Device Manager详细架构
3. [混合打印模式分析](HYBRID_PRINTING_MODES.md) - 混合打印可行性
4. [混合打印完整架构](HYBRID_PRINTING_COMPLETE_ARCHITECTURE.md) - 混合打印详细设计

