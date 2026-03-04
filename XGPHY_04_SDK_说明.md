## XGPHY_04 PHY SDK 说明

### 工程概览

**工程名称**: `sdk-src-phy_0.0.5_20241204`  
**版本信息**: 由 `xgphy_04_version.h` 定义，当前 SDK 版本为 `sdk-src-phy_0.0.5_20241204`。  

该工程提供了针对 XGPHY_04 系列多端口 10G 以太网 PHY 的 **驱动与 SERDES 配置库**，主要功能包括：

- **MDIO 访问封装**：支持 Clause 22 / Clause 45 的 MDIO 寄存器读写接口。
- **PHY 端口管理**：端口能力配置、速率/双工/自协商、环回、计数器、LED 等控制接口。
- **固件下载与校验**：通过 MDIO 方式对 PHY 下载固件镜像，并进行头部与校验和检查。
- **SERDES 调优**：包括 TX 预加重、CTLE/DFE 均衡参数、PRBS/眼图/EOM 测试等配置。
- **RS-FEC / PRBS / Loopback / 测试模式**：用于链路质量评估和生产测试。

工程本身不依赖具体操作系统，仅依赖 `stdint.h / stdio.h / string.h / stdlib.h` 等标准 C 头文件，MDIO 读写以及延时/打印需要由上层系统适配。

### 目录结构

- `xgphy_04.h`  
  - 对外公开的 **基础类型定义、宏定义以及端口/LED/速率等枚举类型**。
  - 定义错误码 `xgphy_04_error_code_t`、端口速率/双工/自协商/环回/LED 等配置结构和枚举。
  - 定义 PHY / 端口数量、页寄存器、固件头大小、最大固件尺寸等宏。
  - 定义 `XGPHY_04_E_IF_ERROR_RETURN`、`XGPHY_04_CALC_MASK` 等常用辅助宏。

- `xgphy_04_serdes.h`  
  - 定义 SERDES 相关的 **寄存器域描述宏**，通过 `XGPHY_04_FIELD_DEFINE` 将寄存器地址、bit 位宽、掩码等打包为一个字段结构。
  - 包含：
    - **Lane 选择**、眼图扫描相关寄存器字段（`XGPHY_04_LANE_SEL`、`XGPHY_04_ESM_*` 等）。
    - **TX Equalization（预加重）** 字段：`XGPHY_04_TX_EM_PO_CTRL`、`XGPHY_04_TX_EM_PEAK_CTRL`、`XGPHY_04_TX_EM_PRE_CTRL` 及对应读回字段。
    - **RS-FEC 相关寄存器地址**：统计纠错/不可纠错码字、符号错误计数等。
    - **PRBS 控制与计数寄存器**：PRBS 使能、模式选择、计数器等。
    - **SERDES 模式选择、Loopback、TX/RX 选择和均衡参数**（CTLE、DFE Tap 等枚举）。
  - 提供 `xgphy_04_pin_cfg_t`、`xgphy_04_ctle_param_t`、`xgphy_04_dfe_tap_t` 等 SERDES 调优与引脚功能配置枚举。

- `xgphy_04.c`  
  - 核心 PHY 驱动实现文件，主要包含：
    - **MDIO 访问适配层**：`xgphy_04_mdio_t mdio_read_write` 结构体及 `xgphy_04_mdio_interface_load` 初始化函数，用于由用户填充 `mdio_read_c22 / mdio_write_c22 / mdio_read_c45 / mdio_write_c45` 函数指针。
    - **基础寄存器读写封装**：
      - `xgphy_04_port_register_read` / `xgphy_04_port_register_write`：根据 Clause 22 或 Clause 45 访问 PHY 寄存器，并完成 phy_addr 组装。
      - `xgphy_04_GetPhyRegField` / `xgphy_04_SetPhyRegField`：基于 bit 段偏移+长度的位域读写封装。
    - **固件下载相关内部函数**：
      - 固件头解析 `_xgphy_04_GetHeader`：检查校验和、解析长度、目标地址等。
      - `_xgphy_04_PutPhyInMdioDownloadMode` / `_xgphy_04_IsPhyInMdioDownloadMode` 等，用于控制 PHY 进入/检测 MDIO 下载模式。
    - **端口/链路管理接口**（在文件后部，未全部展开）：包括端口初始化、速率/双工配置、自协商控制、环回设置、计数器读取、LED 模式设置等高层 API。

- `xgphy_04_serdes.c`  
  - 主要实现针对 `xgphy_04_serdes.h` 中字段的 **SERDES 读写和调优接口**：
    - `xgphy_04_hw_write_reg` / `xgphy_04_hw_read_reg`：将 SERDES APB 地址通过 `XGPHY_04_COMPHY_*` 寄存器映射到底层 MDIO 接口。
    - `xgphy_04_serdes_read_reg` / `xgphy_04_serdes_write_field` / `xgphy_04_serdes_read_field`：实现 lane 选择、字段级读写封装。
    - `xgphy_04_SetTxEqParam` / `xgphy_04_GetTxEqParam`：设置/获取 TX Equalization 参数（post/peak/pre/margin）。
    - 其它与 RS-FEC、PRBS、Loopback、眼图扫描、DFE/CTLE 相关的调优接口（位于文件中部和末尾）。

- `xgphy_04_version.h`  
  - 定义 SDK 编译时间和版本号：
    - `TIME`：例如 `_20241204`。
    - `SDK_VERSION`：`"sdk-src-phy_0.0.5" TIME`。

### 依赖与集成方式

- **标准 C 依赖**：`stdint.h`、`stdio.h`、`string.h`、`stdlib.h`。
- **外部依赖（需用户实现/适配）**：
  - `XGPHY_04_PRINT`：默认宏中预留为 `printf`，可根据实际平台替换为日志输出接口。
  - `XGPHY_04_DELAY_MS`：延时接口宏，需在移植时实现真实的毫秒级延时。
  - `xgphy_04_mdio_t` 中的 MDIO 读写函数指针：
    - `mdio_read_c22 / mdio_write_c22`
    - `mdio_read_c45 / mdio_write_c45`
  - 用户需在自己平台上实现 MDIO 访问函数，并在初始化时填充到 `mdio_read_write` 中。

### 典型使用流程（示意）

1. **平台适配**
   - 在你的 BSP / 驱动层中，实现 MDIO 读写函数，并在系统启动时调用：
     - 填充 `mdio_read_write.mdio_read_c22 / mdio_write_c22 / mdio_read_c45 / mdio_write_c45`。
   - 根据需要定义 `XGPHY_04_PRINT` 与 `XGPHY_04_DELAY_MS` 宏的实际实现。

2. **PHY 初始化（示例逻辑）**
   - 对每个需要管理的端口（0 ~ 3）：
     - 通过 `xgphy_04_port_register_read/write` 完成基础寄存器配置。
     - 配置端口 MAC 模式（`xgphy_04_port_macmode_t`）及最大速率限制。
     - 若需要下载固件，则按固件下载接口与 `_xgphy_04_PutPhyInMdioDownloadMode` 等函数流程完成固件加载。

3. **端口控制与状态获取**
   - **配置速率/双工/自协商**：使用对应的高层 API（在 `xgphy_04.c` 后半部分定义），根据 `xgphy_04_port_speed_t`、`xgphy_04_port_duplex_t`、`xgphy_04_port_an_t` 等枚举进行配置。
   - **查询端口状态**：通过 `xgphy_04_port_status_t` 结构对应的接口函数读取 link/duplex/speed/an。
   - **配置环回**：使用 `xgphy_04_port_loopback_t` 相关接口，实现 MAC/Line 浅层/深层环回。
   - **读取计数器**：使用 `xgphy_04_port_counter_t` 相关接口，获取 TX/RX Packet/Byte 等统计信息。
   - **配置 LED**：结合 `xgphy_04_led_t`、`xgphy_04_led_blink_mode_t`、`xgphy_04_led_solid_mode_t` 对 PHY 外部 LED 行为进行控制。

4. **SERDES 调优与测试**
   - **TX 预加重**：
     - 使用 `xgphy_04_SetTxEqParam(chip_id, port, lane, param, value)` 设置各项 TX EQ 参数。
     - 使用 `xgphy_04_GetTxEqParam` 读取当前配置以校验。
   - **CTLE/DFE 调整**：
     - 使用相关 SERDES API 配置 `xgphy_04_ctle_param_t`、`xgphy_04_dfe_tap_t` 指定的参数。
   - **PRBS 测试**：
     - 通过 `XGPHY_04_PRBS_*` 寄存器字段接口打开 PRBS 发送/接收、选择 PRBS 模式（例如 `XGPHY_04_PRBS31`），并读取误码计数。
   - **眼图/EOM 扫描**：
     - 通过 `XGPHY_04_ESM_*` 和 `XGPHY_04_EOM_*` 字段接口，控制电压/相位步进和计数器读取，实现链路质量可视化分析（结合上位机或脚本）。

### 关键设计要点

- **错误处理统一宏**：  
  所有内部接口大量使用 `XGPHY_04_E_IF_ERROR_RETURN` 宏，对底层调用结果进行统一检查并在错误时直接返回，保证调用链上的错误能快速向上冒泡。

- **位域操作封装**：  
  通过 `_xgphy_04_GetRegFieldFromWord`、`_xgphy_04_SetRegFieldFromWord`、`xgphy_04_GetPhyRegField`、`xgphy_04_SetPhyRegField` 以及 `XGPHY_04_FIELD_DEFINE`，实现了高度通用的 **寄存器位域读写框架**，便于在不同功能之间复用。

- **硬件抽象良好**：  
  MDIO 总线访问、延时和打印完全由上层注入，使得此 SDK 可以方便地移植到不同 MCU/SoC/操作系统环境中。

### 移植与使用建议

- **先搭建最小可用环境**：
  - 先实现并验证 MDIO 读写是否正确（可通过读写某些固定 ID 寄存器自检）。
  - 打通 `XGPHY_04_PRINT` 与 `XGPHY_04_DELAY_MS`。

- **再接入 PHY SDK**：
  - 将本工程的 `.c` 文件加入你的工程编译系统（Makefile / CMake / IDE 工程等）。
  - 在初始化代码中调用 MDIO 适配和 PHY 初始化接口。

- **最后进行 SERDES 优化**：
  - 当链路已经能够正常 UP 后，再通过 `xgphy_04_serdes.c` 中的接口做 TX EQ / CTLE / DFE / PRBS / 眼图等调优和验证。

如需，我可以在此基础上再帮助你补充 **更详细的 API 列表** 或 **示例初始化代码**（例如一个 `xgphy_04_port_init_demo()` 的参考实现）。

