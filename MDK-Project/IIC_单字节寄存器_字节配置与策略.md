# IIC 单字节寄存器：字节配置与策略

以下内容根据用户提供的寄存器表整理。表中每个寄存器均为单字节；未给出的默认值、读写权限和访问时序不作推断。

| IIC 地址 | 寄存器 | 位 | 定义 |
| --- | --- | --- | --- |
| `00H` | `CONFIG_OPTION` | `B7` | `CONFIGURABLE`：`1` 允许 IIC 参数访问。 |
| `00H` | `CONFIG_OPTION` | `B6` | `INFO_WRITABLE`：允许写 Info。 |
| `00H` | `CONFIG_OPTION` | `B5` | `WRITE_TO_INFO`：选择本次写 Info。 |
| `00H` | `CONFIG_OPTION` | `B4:B0` | 保留。 |
| `01H` | `CC_CONFIG` | `B7:B6` | `PORT_ROLE`：`00` Sink-only；`01` Source-only；`10` DRP；`11` 保留。 |
| `01H` | `CC_CONFIG` | `B5:B4` | `RP_VALUE`：`00` 默认电流；`01` 1.5A；`10` 3A；`11` 保留。 |
| `01H` | `CC_CONFIG` | `B3:B2` | `00` 无偏好；`01` Try.SRC；`10` Try.SNK；`11` 保留。 |
| `01H` | `CC_CONFIG` | `B1:B0` | 保留。 |
| `02H` | `PD_RESPONSE_CONFIG` | `B7` | 允许评估接受对端 PR_Swap。 |
| `02H` | `PD_RESPONSE_CONFIG` | `B6` | 允许评估接受 DR_Swap。 |
| `02H` | `PD_RESPONSE_CONFIG` | `B5` | 允许评估接受 VCONN_Swap。 |
| `02H` | `PD_RESPONSE_CONFIG` | `B4` | 控制回复 Get_Source_Cap。 |
| `02H` | `PD_RESPONSE_CONFIG` | `B3` | 控制回复 Get_Sink_Cap。 |
| `02H` | `PD_RESPONSE_CONFIG` | `B2:B0` | 保留，读取为 `0`。 |
| `03H` | `SOURCE_PDO_COUNT` | `B2:B0` | 有效 Source PDO 数量：`1`～`5`。 |
| `03H` | `SOURCE_PDO_COUNT` | `B7:B3` | 保留。 |
| `1CH` | `SINK_PDO_COUNT` | `B2:B0` | 有效 Sink PDO 数量：`1`～`5`。 |
| `1CH` | `SINK_PDO_COUNT` | `B7:B3` | 保留。 |
| `31H` | `PR_SWAP_POLICY` | `B1:B0` | `00` 不主动；`01` 优先 Source；`10` 优先 Sink；`11` 保留。 |
| `31H` | `PR_SWAP_POLICY` | `B7:B2` | 保留。 |
| `32H` | `DR_SWAP_POLICY` | `B1:B0` | `00` 不主动；`01` 优先 DFP；`10` 优先 UFP；`11` 保留。 |
| `32H` | `DR_SWAP_POLICY` | `B7:B2` | 保留。 |
| `33H` | `VCONN_SWAP_POLICY` | `B1:B0` | `00` 不主动；`01` 优先本端供 VCONN；`10` 优先对端供 VCONN；`11` 保留。 |
| `33H` | `VCONN_SWAP_POLICY` | `B7:B2` | 保留，读取为 `0`。 |
| `34H` | `APPLICATION_CONFIG` | `B0` | `1` 表示芯片应用于产品主机端；`0` 表示产品从机端。 |
| `34H` | `APPLICATION_CONFIG` | `B7:B1` | 保留，读取为 `0`。 |

补充约束：

- `00H` 的 `B6`、`B5` 须在上一级权限有效时才有意义。
- 每次写入 Info 目标寄存器前，先改写 `00H` 的 `WRITE_TO_INFO` 选择；目标写入成功后等待 `20 ms`，再进行回读确认。重试写入时也重新设置该选择。
- 不写入 Info 的策略寄存器写入前，将 `00H` 的 `WRITE_TO_INFO` 清为 `0`；这种写入不使用 Info 写入后的 `20 ms` 等待。
- `02H` 的 `B7:B3` 各位为 `0` 时，拒绝或回复 Not_Supported。
- `31H`、`32H` 只控制本端主动请求；`33H` 只定义主动偏好。
- `34H` 的 `B0` 不是当前 DFP/UFP 数据角色，也不是 IIC 主从设置。
