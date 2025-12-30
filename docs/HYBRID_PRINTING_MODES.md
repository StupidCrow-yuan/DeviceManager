# 混合打印模式设计

## 混合打印的两种技术方案

### 方案1：单设备混合打印（Hybrid Device）

**技术描述**：
- 一台打印机同时集成FDM和UV打印头
- 共用一个打印平台
- FDM打印填充物（支架/底座）后，UV打印头在同一平台上继续喷墨

**技术可行性**：⭐⭐⭐⭐⭐ **高**

**优势**：
- ✅ 设备集成度高，操作简单
- ✅ 无需设备间协调，减少同步问题
- ✅ 平台位置固定，精度高
- ✅ 成本相对较低（一台设备）

**挑战**：
- ⚠️ 设备复杂度高（需要同时集成FDM和UV系统）
- ⚠️ 维护成本较高
- ⚠️ 打印头切换需要时间

**实现方式**：
- 设备类型：`DeviceType::Hybrid`
- 打印流程：FDM打印 → 切换打印头 → UV打印 → 固化

### 方案2：双设备混合打印（Dual Device）

**技术描述**：
- 两台独立的打印机（FDM和UV）
- 共享同一个打印平台（可移动平台）
- FDM打印完成后，平台移动到UV打印机位置，UV继续打印

**技术可行性**：⭐⭐⭐⭐ **较高**

**优势**：
- ✅ 设备独立，维护简单
- ✅ 可以分别升级FDM和UV设备
- ✅ 灵活性高，可以单独使用

**挑战**：
- ⚠️ 需要精确的平台定位和同步
- ⚠️ 设备间协调复杂
- ⚠️ 成本较高（两台设备）
- ⚠️ 需要平台传输系统

**实现方式**：
- 设备类型：`DeviceType::FDM` + `DeviceType::UV`
- 打印流程：FDM打印 → 平台传输 → UV打印 → 固化

## 可行性对比

| 特性 | 单设备混合 | 双设备混合 |
|------|-----------|-----------|
| **技术可行性** | ⭐⭐⭐⭐⭐ 高 | ⭐⭐⭐⭐ 较高 |
| **实现复杂度** | 中等 | 较高 |
| **成本** | 较低 | 较高 |
| **精度** | 高 | 中等 |
| **维护性** | 中等 | 高 |
| **灵活性** | 低 | 高 |
| **扩展性** | 低 | 高 |

## 推荐方案

**推荐：优先支持单设备混合打印，同时预留双设备混合打印接口**

**理由**：
1. 单设备混合打印技术更成熟，实现更简单
2. 双设备混合打印需要额外的平台传输系统，复杂度高
3. 架构设计应同时支持两种模式，便于后期扩展

## 架构设计

### 混合打印模式枚举

```cpp
enum class HybridPrintMode {
    SingleDevice,    // 单设备混合打印（一台Hybrid设备）
    DualDevice       // 双设备混合打印（FDM + UV两台设备）
};
```

### 单设备混合打印流程

```
1. 检查Hybrid设备状态
2. FDM打印阶段
   ├─ 切换到FDM打印头
   ├─ 预热FDM系统
   ├─ 打印FDM层（支架/底座）
   └─ 等待FDM完成
3. 切换阶段
   ├─ 切换到UV打印头
   └─ 准备UV系统
4. UV打印阶段
   ├─ 检查墨量
   ├─ 准备平台
   ├─ 打印UV层（表面喷墨）
   └─ 等待UV完成
5. 固化阶段
   ├─ 激活固化灯
   └─ 等待固化完成
6. 完成
```

### 双设备混合打印流程

```
1. 检查FDM和UV设备状态
2. FDM打印阶段（在FDM设备上）
   ├─ 预热FDM设备
   ├─ 打印FDM层（支架/底座）
   └─ 等待FDM完成
3. 平台传输阶段
   ├─ 平台从FDM设备移动到UV设备
   └─ 验证平台位置
4. UV打印阶段（在UV设备上）
   ├─ 检查UV设备墨量
   ├─ 调整平台位置
   ├─ 打印UV层（表面喷墨）
   └─ 等待UV完成
5. 固化阶段
   ├─ 激活UV设备固化灯
   └─ 等待固化完成
6. 完成
```

## 架构扩展设计

### 1. 设备类型扩展

```cpp
enum class DeviceType {
    FDM,        // 纯FDM设备
    UV,         // 纯UV设备
    Hybrid      // 混合设备（同时支持FDM和UV）
};
```

### 2. 混合打印参数扩展

```cpp
struct HybridParams {
    // 混合打印模式
    HybridPrintMode mode = HybridPrintMode::SingleDevice;
    
    // 单设备模式
    std::string hybridDeviceId;  // Hybrid设备ID
    
    // 双设备模式
    std::string fdmDeviceId;    // FDM设备ID
    std::string uvDeviceId;      // UV设备ID
    
    // 平台传输（双设备模式）
    bool requiresPlatformTransfer = false;
    std::string transferSystemId; // 平台传输系统ID
    
    // 打印参数
    int fdmLayerCount = 0;
    int uvLayerCount = 0;
    bool fdmFirst = true;
    
    // 其他参数...
};
```

### 3. 平台传输系统（双设备模式）

```cpp
class PlatformTransferSystem {
    // 移动平台从FDM到UV
    bool transferToUV(const std::string& fdmDeviceId, const std::string& uvDeviceId);
    
    // 验证平台位置
    bool verifyPlatformPosition(const std::string& deviceId);
    
    // 获取平台位置
    PlatformPosition getPlatformPosition() const;
};
```

## 实现优先级

### 阶段1：基础功能（当前）
- ✅ 单独FDM打印
- ✅ 单独UV打印
- ✅ FDM和UV处理器分离

### 阶段2：单设备混合打印（优先）
- ⏳ 支持Hybrid设备
- ⏳ 打印头切换逻辑
- ⏳ 单设备混合打印流程

### 阶段3：双设备混合打印（扩展）
- ⏳ 平台传输系统
- ⏳ 双设备协调
- ⏳ 位置同步验证

## 架构设计原则

1. **向后兼容**：新功能不影响现有功能
2. **可扩展性**：架构支持未来扩展
3. **模块化**：每个功能独立模块
4. **配置化**：通过配置选择混合打印模式

