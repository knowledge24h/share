# ESP32-S3 LED 控制技术笔记（WorkBuddy MCP）

> 日期：2026-12-28　|　工程：`C:\Users\ysk\Desktop\idf-source\esp32s3_mcp`　|　工具链：ESP-IDF v5.3.1（target = esp32s3）

## 0. 判词

**三句话结论：**

1. 板载 LED 不是普通单色 GPIO LED，而是 **WS2812 可寻址 RGB LED**（本板 GPIO48），必须走 RMT 800 kHz 单线归零码时序，`gpio_set_level()` 点不亮。
2. WorkBuddy 无原生串口/GPIO 能力，PC 端控制链路是 **WorkBuddy → 本地 stdio MCP 子进程 → pyserial 打开 COM12 → ASCII 行命令 → 固件 RMT 驱动 LED**；中间是进程间管道，不是 HTTP 服务。
3. MCP 相比直接跑 Python 串口脚本，**不增加硬件能力与实时性**，换来的是工具契约、参数校验、会话管理与权限边界；闪烁节奏等时序动作放在设备端本地执行，不受 LLM/MCP 延迟影响。

---

## 1. 功能介绍

### 1.1 控制对象与硬件约束

| 项 | 实际情况 |
|---|---|
| 器件 | ESP32-S3-DevKitC-1 板载 **WS2812（NeoPixel 兼容）单总线 RGB LED** |
| 数据脚 | v1.0 = **GPIO48**（本板实测）；v1.1 = GPIO38，由 `CONFIG_MCP_LED_GPIO` 配置 |
| 驱动方式 | RMT TX + `rmt_bytes_encoder`，10 MHz 分辨率（100 ns/tick） |
| 时序参数 | `T0H=4 / T0L=9`、`T1H=9 / T1L=4` ticks；**GRB 字节序**；帧后拉低 80 µs 锁存 |
| 为什么不能当普通 LED | WS2812 是串码器件，不接受电平翻转；`gpio_set_level()` 只拉高/拉低数据线，灯完全不亮 |

### 1.2 固件提供的控制能力

统一 **ASCII 行协议**（一条命令一行响应），上行命令与下行回包一一对应：

| 能力 | 命令 | 说明 |
|---|---|---|
| 连通性探测 | `PING` | 返回 `PONG` |
| 亮 / 灭 | `ON` / `OFF` | `ON` 恢复上次 RGB 颜色；`OFF` 写 `0,0,0` 但**保留 `s_rgb`**，下次开灯仍是原色 |
| 翻转 | `TOGGLE` | 基于逻辑状态 `s_led_level` 翻转 |
| 调色 | `RGB <r> <g> <b>` | 各 0–255，设置颜色并直接点亮；同时终止闪烁 |
| 本地闪烁 | `BLINK <times> <interval_ms>` | `times` 1–100，`interval_ms` 10–5000；由 `blink_tick()` 10 ms 周期本地驱动，完成后恢复原状态 |
| 状态查询 | `STATUS` | 返回亮灭、RGB、传输模式、闪烁中标志、运行时间 |

**关键设计**：`s_rgb[3]` 与 `s_led_level` 分离，颜色与开关解耦；闪烁状态机（`s_blink_active` / `s_blink_half_left` / `s_blink_origin`）在 `app_main` 主循环里跑，LLM 推理延迟和 MCP 往返时间不会抖动 LED 波形。

---

## 2. 数据链路说明

### 2.1 PC 端 MCP 数据流（当前实际生效路径）

以对话中说「设为红色」为例，逐层如下：

```
用户对话 "设红色"
  │
  ▼ ① 对话层：WorkBuddy 解析意图，选择工具 mcp__esp32s3-led__set_rgb(r=255,g=0,b=0)
  │
  ▼ ② MCP 协议层：WorkBuddy 已拉起本地常驻子进程 server.py（stdio JSON-RPC 2.0）
  │     写一行 {"jsonrpc":"2.0","id":N,"method":"tools/call",...} 到子进程 stdin
  │
  ▼ ③ 传输适配层：server.py 查 TOOLS 表 → call_tool() 做参数校验 → 拼 "RGB 255 0 0"
  │     pyserial 打开 COM12@115200，reset_input_buffer() → write() → readline() 等一行回包 → 关闭串口
  │
  ▼ ④ 设备协议层：ESP32-S3 UART0 收字节，serial_task() 按 \r/\n 组行 → handle_line() 解析
  │
  ▼ ⑤ 硬件驱动层：s_rgb 更新 → led_write(1) → ws2812_write() → RMT 发 3 字节 GRB → 80µs 锁存 → 红灯亮
  │
  ▼ ⑥ 回程：emit("OK LED=1 RGB=255,0,0\n") → 直写 UART0 TX FIFO（\n 前补 \r）
  │     → server.py 读到此行 → 包成 {"result":{"content":[{"type":"text","text":"OK ..."}]}} 返回 WorkBuddy
```

**要点**：
- 这是 **stdio 子进程 + 串口**，不是 HTTP 服务、也不是 WorkBuddy 直接读写 COM 口。
- `server.py` 每条命令**开一次串口、发完等一行、随即关闭**；无长连接复用。
- 固件启动输出 `READY transport=serial`；`server.py` 只认 `OK ` / `ERR ` / `PONG` / `READY ` 前缀的行，过滤启动日志。

### 2.2 两种传输模式对照

| 维度 | serial（默认，当前使用） | network（可选） |
|---|---|---|
| 固件 menuconfig | `CONFIG_MCP_TRANSPORT_SERIAL=y` | `CONFIG_MCP_TRANSPORT_WIFI=y`，填 SSID/密码/端口（默认 3333） |
| PC 侧参数 | `--transport serial --port COM12 --baud 115200` | `--transport network --host <设备IP> --tcp-port 3333` |
| 物理链路 | USB-UART 桥（CH343） | WiFi STA + TCP（单客户端 `accept`） |
| 日志 | 串口模式 `esp_log_set_vprintf(silent_vprintf)` **静默日志**，避免污染行协议 | UART0 保留日志，便于查看分配到的 IP |
| 回包通道 | `uart_ll_write_txfifo()` 直写 UART0 TX FIFO | `send(s_client_fd, ...)` |
| 共同点 | **完全相同的 ASCII 行协议与 6 个工具** | 同左 |

### 2.3 串口辨识（最容易踩的坑）

| 端口 | USB 硬件 ID | 角色 | 是否参与 MCP |
|---|---|---|---|
| **COM12**（曾为 COM8） | `USB-Enhanced-SERIAL CH343` `1A86:55D3` | **UART0 主 console（GPIO43/44）**，命令与回包都在这里 | **是，必须连它** |
| **COM6**（曾为 COM7） | `USB VID:PID=303A:1001` | ESP32-S3 原生 USB Serial/JTAG，secondary 日志口 | 否，只出日志不收命令 |

`esp_log` 会同时打印到两路，所以两边都能看到日志，但 `stdin` 只绑在主 console。COM 号由 Windows 按插拔顺序分配，换驱动/USB 口会变（COM8→COM12）；**COM 号只存在于 PC 侧配置，固件不感知**。

### 2.4 常见链路疑问

- **为什么手机端 WorkBuddy 控制不到？** 手机端无法访问 PC 上的本地 stdio 子进程与 COM12。若要远程控制，须把 MCP 改成 SSE/Streamable HTTP 服务，并把设备切到 network 模式或做一台常驻网关。
- **MCP 相比脚本的优势是什么？** 在本工程里底层就是 py 串口脚本加一层 JSON-RPC 2.0 壳，不增加硬件实时性；优势是工具契约与 JSON Schema 参数校验、会话常驻、多客户端复用、连接器「信任」权限开关，以及被 LLM 原生发现和调用。
- **为什么 `mcp.json` 和示例模板都要配端口？** 两者是「实例配置」与「模板」的关系，真正生效的只有 `~/.workbuddy/mcp.json`；`server.py` 自身作为独立进程也需要知道串口号，优先级为 **命令行参数 > 环境变量 > 默认值**（默认 `serial` / `COM3` / `115200`）。
- **启用 MCP 方式的步骤**：`mcp.json` 配好 → 在连接器管理对 `esp32s3-led` 点「信任」→ **新建会话** → 工具列表出现 `mcp__esp32s3-led__*`。在此之前，对话里的实际控制是 Bash 临时调用 pyserial 脚本完成的。

### 2.5 车端类比与断点

| 环节 | 车端对应 | 本工程 | 类比在哪一层断掉 |
|---|---|---|---|
| 端侧执行器 | MCU + 驱动芯片 + 负载 | ESP32-S3 + RMT + WS2812 | 无闭环反馈、无诊断回读（只有逻辑状态，不是物理 LED 实测） |
| 上位机桥接 | VCI / 诊断仪协议转换 | MCP Server（stdio + pyserial） | 请求—响应模型且经过 LLM 推理，不能做毫秒级实时控制 |
| 服务化接口 | 带服务目录的诊断 API | `tools/list` 暴露 6 个工具 | 无鉴权、无会话隔离；network 模式同网段任何设备都能发命令 |

---

## 3. 工程结构与配置介绍

### 3.1 目录结构（当前实际落盘文件）

```
esp32s3_mcp/
├── CMakeLists.txt               # ESP-IDF 工程入口，project(esp32s3_mcp)
├── sdkconfig.defaults           # CONFIG_IDF_TARGET="esp32s3"、主任务栈 4096、WDT 使能
├── sdkconfig                    # 当前生效配置：UART0 主 console + USB Serial/JTAG secondary
├── TECH_NOTES.md                # 本笔记
├── main/
│   ├── Kconfig.projbuild        # 传输模式、LED GPIO、WiFi/TCP 参数
│   ├── CMakeLists.txt           # 组件 REQUIRES
│   └── mcp_led_main.c           # 双传输 + 行协议 + WS2812 RMT + 本地闪烁状态机
└── mcp_server/
    ├── server.py                # stdio JSON-RPC 2.0 MCP Server（仅依赖 pyserial）
    └── requirements.txt         # pyserial
```

> 说明：工程内目前**没有** `mcp.serial.json.example` / `mcp.network.json.example` 模板文件，实际注册配置直接维护在 `C:\Users\ysk\.workbuddy\mcp.json`。

### 3.2 固件侧配置（`idf.py menuconfig` → `ESP32-S3 MCP LED`）

| 配置项 | 默认值 | 说明 |
|---|---|---|
| `Command transport` | `UART0 serial over USB` | 可选 `WiFi STA + TCP server`；两者共用行协议 |
| `MCP_LED_GPIO` | `48` | v1.0 = 48，v1.1 = 38 |
| `MCP_WIFI_SSID` / `MCP_WIFI_PASSWORD` | 占位值 | 仅 network 模式可见 |
| `MCP_TCP_PORT` | `3333` | 仅 network 模式可见 |

`sdkconfig` 当前关键项：`CONFIG_ESP_CONSOLE_UART_DEFAULT=y`、`CONFIG_ESP_CONSOLE_UART_NUM=0`、`CONFIG_ESP_CONSOLE_UART_BAUDRATE=115200`、`CONFIG_ESP_CONSOLE_SECONDARY_USB_SERIAL_JTAG=y`、`CONFIG_MCP_TRANSPORT_SERIAL=y`、`CONFIG_MCP_LED_GPIO=48`。

`main/CMakeLists.txt` 的 `REQUIRES`：
`esp_driver_rmt esp_driver_uart esp_driver_gpio esp_event esp_netif esp_wifi lwip esp_timer vfs esp_rom`（缺 `esp_event.h` 报错即因漏 `esp_event` 等组件）。

### 3.3 PC 侧 MCP Server 配置

`server.py` 启动参数（CLI 覆盖环境变量）：

| 参数 | 环境变量 | 默认值 |
|---|---|---|
| `--transport serial\|network` | `ESP32S3_MCP_TRANSPORT` | `serial` |
| `--port` | `ESP32S3_MCP_PORT` | `COM3` |
| `--baud` | `ESP32S3_MCP_BAUD` | `115200` |
| `--host` | `ESP32S3_MCP_HOST` | `192.168.1.50` |
| `--tcp-port` | `ESP32S3_MCP_TCP_PORT` | `3333` |
| `--selftest` | — | 用 mock 设备自检两种传输与 6 个工具 |

自检命令：`python server.py --selftest`。

`~/.workbuddy/mcp.json` 当前生效配置：

```json
{
  "mcpServers": {
    "esp32s3-led": {
      "command": "C:/Users/ysk/.workbuddy/binaries/python/versions/3.13.12/python.exe",
      "args": [
        "C:/Users/ysk/Desktop/idf-source/esp32s3_mcp/mcp_server/server.py",
        "--transport", "serial",
        "--port", "COM12",
        "--baud", "115200"
      ]
    }
  }
}
```

### 3.4 固件关键实现要点

1. **不重装 UART0 驱动**：UART0 已被 ESP-IDF console VFS 占用，重复 `uart_driver_install()` 会导致无 `READY`、写超时；直接 `read(STDIN_FILENO, ...)` 收命令。
2. **回包直写 TX FIFO**：双 console 下 `stdout` 路由不确定，用 `UART_LL_GET_HW(CONFIG_ESP_CONSOLE_UART_NUM)` + `uart_ll_get_txfifo_len()` + `uart_ll_write_txfifo()` 保证回包必从 UART0（COM12）出去，并在 `\n` 前补 `\r`。
3. **非阻塞轮询 + 让出 CPU**：`read()` 若 `n <= 0` 则 `vTaskDelay(10)`；避免阻塞 `fgets` 占死 CPU0 触发 `task_wdt: IDLE0 (CPU 0)`。
4. **日志静默**：串口模式用 `esp_log_set_vprintf(silent_vprintf)`，防止日志混进协议行。
5. **WS2812 RMT**：见 1.1；发送后 `rmt_tx_wait_all_done()` 再 `esp_rom_delay_us(80)` 锁存。

---

## 4. MCP 工具清单

`server.py` 实现 MCP 协议 `initialize` / `notifications/initialized` / `ping` / `tools/list` / `tools/call`，协议版本 `2024-11-05`，`serverInfo = {"name": "esp32s3-led", "version": "1.0.0"}`。共暴露 6 个工具：

| 工具 | 参数与 JSON Schema 约束 | 下发固件命令 | 典型回包 |
|---|---|---|---|
| `set_led` | `state`: `"on"` \| `"off"`（必填） | `ON` / `OFF` | `OK LED=1 RGB=255,255,255` / `OK LED=0` |
| `set_rgb` | `r`,`g`,`b`: integer 0–255（必填） | `RGB <r> <g> <b>` | `OK LED=1 RGB=255,0,0` |
| `toggle_led` | 无 | `TOGGLE` | `OK LED=0 RGB=255,255,255` |
| `blink_led` | `times`: 1–100（默认 3）；`interval_ms`: 10–5000（默认 200） | `BLINK <times> <interval_ms>` | `OK BLINK 3 200` |
| `get_status` | 无 | `STATUS` | `OK LED=0 RGB=255,255,255 TRANSPORT=serial BLINKING=0 UPTIME=...` |
| `ping` | 无 | `PING` | `PONG` |

**调用与返回报文示例**（stdio 一行一条 JSON）：

```json
{"jsonrpc":"2.0","id":7,"method":"tools/call","params":{"name":"set_rgb","arguments":{"r":255,"g":0,"b":0}}}
{"jsonrpc":"2.0","id":7,"result":{"content":[{"type":"text","text":"OK LED=1 RGB=255,0,0"}],"isError":false}}
```

- 参数越界由 `call_tool()` 拦截并返回 `ERR BAD_ARGS (...)`，`isError: true`；固件侧另有 `ERR BAD_ARGS` / `ERR UNKNOWN_CMD` 二级校验。
- 教育性提示：`tools/list` 的 `description` 与 Schema 就是 LLM 决定「调哪个工具、填什么参数」的唯一依据，工具描述写得越明确，误调用越少。

**端到端验证记录**：按 `mcp.json` 原参数拉起 `server.py`，`initialize`、`tools/list`（6 工具）、`ping`、`get_status`、`set_rgb(0,0,255)`、`set_led(on/off)` 均返回真实设备回包；`--selftest` 对两种传输与 6 个工具的 mock 校验通过。

---

## 5. 关键问题与修复记录

| # | 现象 | 根因 | 修复 |
|---|---|---|---|
| 1 | 无 `READY`、`STATUS` 写超时 | 重复 `uart_driver_install(UART_NUM_0)` 与 console VFS 冲突 | 改用 console `stdin/stdout` |
| 2 | 命令执行但回包不到 COM12 | 双 console 下 `stdout` 路由歧义 | 回包直写 UART0 TX FIFO 并补 `\r` |
| 3 | LED 完全不亮 | 把 WS2812 当普通 GPIO LED 驱动 | 改 RMT 800 kHz GRB 时序 |
| 4 | `task_wdt: IDLE0 (CPU 0)` | `fgets(stdin)` 阻塞占死 CPU0 | 非阻塞 `read()` + `vTaskDelay(10)` |
| 5 | `esp_event.h: No such file or directory` | `main/CMakeLists.txt` 漏 `REQUIRES` | 补全 10 个组件依赖 |
| 6 | COM6/COM7 无命令响应 | 原生 USB Serial/JTAG 只是 secondary 日志口 | 命令通道切到 UART0（现 COM12） |
| 7 | `PermissionError(13)` | CH343 重枚举时串口短暂被占用 | 等待枚举稳定/重插，无需改配置 |

---

## 6. 当前状态与后续方向

- 当前状态（2026-12-28）：COM12 通信稳定，`READY transport=serial` 正常；灯为**灭**（`LED=0`，保留 `RGB=255,255,255`，下次开灯恢复白色）；COM6 保留作日志/JTAG。
- 按用户要求**未代为编译**，源码改动由用户在 ESP-IDF 环境自行编译烧录：`idf.py -p COM12 flash monitor`。
- 演进方向：把 `idf/main/can_bridge.c` 的 TWAI/TJA1050 CAN 帧收发、ISO-TP、UDS、DTC 解析接入同一套 MCP 工具契约，形成「机器人诊断网关 + AI 诊断上位机」原型；届时 MCP 的价值在于服务发现与多客户端复用，而非点灯本身。
