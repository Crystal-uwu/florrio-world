# 模拟资源预算

主机使用 HTTPS 来源（`world_host --origin https://game.example.com`）时默认启用。其他模式保持原有行为，设置 `WORLD_SIMULATION_LIMITS` 后也可启用。环境变量为一个 JSON 对象，`{}` 使用下表默认值，只需填写需要调整的字段。启动时拒绝未知键、非整数及超出范围的值。

```sh
WORLD_SIMULATION_LIMITS='{"crystalRooms":128,"termiteMounds":64,"privateStarts":4}' npm start
```

| 字段 | 默认值 | 范围 | 生效位置 |
| --- | ---: | ---: | --- |
| `crystalRooms` | 128 | 1–1024 | 同时保留的水晶房，包含等待投影、掉落或奖励完成的房间 |
| `termiteMounds` | 64 | 1–1024 | 同时运行的白蚁巢，包含仍在撤离或结算的巢穴 |
| `privateStarts` | 4 | 1–1024 | 每个模拟步允许尝试新建的私人实例总数，分配前计费 |
| `totalEntities` | 262144 | 1–16777216 | 所有运行中地图的实体总数软阈值 |
| `mapEntities` | 65536 | 1–819200 | 单图实体数软阈值 |
| `mapDrops` | 32768 | 1–102400 | 单图掉落数软阈值 |
| `placementAttempts` | 16384 | 1–1048576 | 每图每步的自然补怪选点次数，失败的选点也计算在内 |
| `wildSummons` | 1024 | 1–819200 | 每图每步的野怪召唤尝试次数，不计玩家所属召唤 |

私人实例满额时，玩家留在原地图。已有副本可继续进入，返回主地图不扣创建额度。没有成功接收任何玩家的新白蚁巢会释放，正常关闭的巢穴停止模拟，原有的对象地址仍保留供返回投影使用。该限制仅约束活跃实例。

服务器在分派模拟任务前读取各地图已有计数。全服软阈值达到后暂停新建私人实例。全服或本图软阈值达到后推迟自然补怪，限制新增野怪召唤和管理刷怪。对应数量降至阈值的 90% 以下时恢复。一次性的野怪召唤可能跳过，管理批量刷怪可能只成功一部分。选点额度用尽后，下个模拟步从后续区域轮转继续，不额外触发失败冷却。

不会主动删除已有怪物、掉落或玩家，不调整正常等级、伤害、战利品和装备规则。全服采样存在一步延迟，分段怪物按完整个体生成，玩家动作、战斗效果、地图转移和掉落结算仍受原硬上限约束。上述软阈值不能用作进程内存上限。

## 调整与验收

受保护的 `/world/admin/performance` 在启用时增加 `simulationBudget`。通过 `entities`、`drops`、`crystalRooms`、`termiteMounds` 观察规模，`globalPressure` 表示全服实体压力，`deniedStarts` 累计被拒的实例创建尝试。其余的 `deferredRefills`、`refusedSummons`、`refusedAdminSpawns` 汇总运行中各地图的累计次数，地图退役后可能下降。

上线先记录高峰在线时的计数、模拟耗时和内存。用临时存档逐项调低阈值，核对玩家仍能返回、拾取和结算，恢复阈值后重新验证。参数修改需要重启，其他模式可移除环境变量恢复原有行为。

```sh
ctest --test-dir build/world/native --output-on-failure -R 'world_ecology|world_termite_mound|world_transfer'
```
