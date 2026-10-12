# IIC 多字节寄存器：PDO 与 Sink 目标值

以下内容根据用户提供的寄存器表整理。多字节寄存器采用小端字节序：低地址存放低有效字节。单字节寄存器见 [IIC 单字节寄存器：字节配置与策略](IIC_单字节寄存器_字节配置与策略.md)。

PDO 是完整的 32 位多字节寄存器，读写时必须从该 PDO 的首地址一次传输全部 4 字节，不可单独访问其中某个字节地址。

| IIC 地址 | 寄存器 | 宽度 | 定义 |
| --- | --- | --- | --- |
| `04H～07H` | `SOURCE_PDO1` | 32 位 | 独立的 Fixed Source PDO；使用下文 Source PDO 位定义。 |
| `08H～0BH` | `SOURCE_PDO2` | 32 位 | 独立的 Fixed Source PDO；使用下文 Source PDO 位定义。 |
| `0CH～0FH` | `SOURCE_PDO3` | 32 位 | 独立的 Fixed Source PDO；使用下文 Source PDO 位定义。 |
| `10H～13H` | `SOURCE_PDO4` | 32 位 | 独立的 Fixed Source PDO；使用下文 Source PDO 位定义。 |
| `14H～17H` | `SOURCE_PDO5` | 32 位 | 独立的 Fixed Source PDO；使用下文 Source PDO 位定义。 |
| `18H～19H` | `SINK_TARGET_VOLTAGE` | 16 位 | `B15:B0`：期望电压，`50 mV/LSB`；例如 `5 V` 为 `0064H`。不是 PDO，也不是预生成 RDO。 |
| `1AH～1BH` | `SINK_MAX_CURRENT` | 16 位 | `B15:B0`：最大请求电流，`10 mA/LSB`；例如 `1 A` 为 `0064H`。不是预生成 RDO。 |
| `1DH～20H` | `SINK_PDO1` | 32 位 | 独立的 Fixed Sink PDO；使用下文 Sink PDO 位定义。 |
| `21H～24H` | `SINK_PDO2` | 32 位 | 独立的 Fixed Sink PDO；使用下文 Sink PDO 位定义。 |
| `25H～28H` | `SINK_PDO3` | 32 位 | 独立的 Fixed Sink PDO；使用下文 Sink PDO 位定义。 |
| `29H～2CH` | `SINK_PDO4` | 32 位 | 独立的 Fixed Sink PDO；使用下文 Sink PDO 位定义。 |
| `2DH～30H` | `SINK_PDO5` | 32 位 | 独立的 Fixed Sink PDO；使用下文 Sink PDO 位定义。 |

## 多字节字节序

所有上述 16 位和 32 位寄存器均按小端存放。若寄存器的首地址为 `A`：

| 地址 | 16 位寄存器 | 32 位寄存器 |
| --- | --- | --- |
| `A` | `B7:B0` | `B7:B0` |
| `A+1` | `B15:B8` | `B15:B8` |
| `A+2` | — | `B23:B16` |
| `A+3` | — | `B31:B24` |

例如，`SINK_TARGET_VOLTAGE = 0064H` 时，`18H = 64H`、`19H = 00H`；`SINK_MAX_CURRENT = 0064H` 时，`1AH = 64H`、`1BH = 00H`。若 `SOURCE_PDO1 = 12345678H`，则 `04H～07H` 依次为 `78H 56H 34H 12H`。

## Fixed Source PDO 位定义

五组 `SOURCE_PDO1～5` 使用相同的 32 位定义。

| 位段 | 字段与含义 |
| --- | --- |
| `B31:B30` | `SUPPLY_TYPE`：`00` 为 Fixed Supply。 |
| `B29` | `DUAL_ROLE_POWER`：声明双电源角色能力。 |
| `B28` | `USB_SUSPEND_SUPPORTED`：声明 USB Suspend 能力。 |
| `B27` | `UNCONSTRAINED_POWER`：声明非受限电源。 |
| `B26` | `USB_COMMUNICATIONS_CAPABLE`：声明 USB 通信能力。 |
| `B25` | `DUAL_ROLE_DATA`：声明双数据角色能力。 |
| `B24` | `UNCHUNKED_EXTENDED_MESSAGES_SUPPORTED`：声明不分块扩展消息能力。 |
| `B23` | 保留/EPR 位置，当前定义要求写 `0`。 |
| `B22:B20` | `PEAK_CURRENT`：峰值电流编码；不声明时写 `0`。 |
| `B19:B10` | `VOLTAGE`：`50 mV/LSB`。 |
| `B9:B0` | `MAX_CURRENT`：`10 mA/LSB`。 |

## Fixed Sink PDO 位定义

五组 `SINK_PDO1～5` 使用相同的 32 位定义。Sink 能力位须按下表解释，不直接沿用 Source 的能力位。

| 位段 | 字段与含义 |
| --- | --- |
| `B31:B30` | `SUPPLY_TYPE`：`00` 为 Fixed Supply。 |
| `B29` | `DUAL_ROLE_POWER`：声明双电源角色能力。 |
| `B28` | `HIGHER_CAPABILITY`：声明需要更高供电能力。 |
| `B27` | `UNCONSTRAINED_POWER`：声明非受限电源。 |
| `B26` | `USB_COMMUNICATIONS_CAPABLE`：声明 USB 通信能力。 |
| `B25` | `DUAL_ROLE_DATA`：声明双数据角色能力。 |
| `B24:B23` | `FRS_CURRENT`：快速电源角色切换电流声明；不声明时写 `00`。 |
| `B22:B20` | 保留，写 `0`。 |
| `B19:B10` | `VOLTAGE`：`50 mV/LSB`。 |
| `B9:B0` | `OPERATIONAL_CURRENT`：`10 mA/LSB`。 |
