<div align="center">

# CSS · 换边与赛后评分

**打一场有上下半场的本地 BOT 比赛，把战绩带到换边后，再看完整比赛的评分。**

![Version](https://img.shields.io/badge/version-1.6.0-527e61)
![Game](https://img.shields.io/badge/game-CS%3ASource-384a5c)
![Model](https://img.shields.io/badge/rating-Entry-d59b38)

[能做什么](#能做什么) · [开始游戏](#开始游戏) · [评分怎么算](#评分怎么算) · [编译安装](#编译安装)

</div>

---

给 **Counter-Strike: Source 本地 BOT 房**使用的 SourceMod 插件。打完 12 个有效回合自动换边，保留原队伍成员和战绩；一队先到 13 分后，输出上半场、下半场及全场数据，再返回菜单。

> 当前版本 **1.6.0**。总分采用 **Entry** 拟合；击杀、伤害和 Swing 会考虑明确的 anti-eco（装备明显占优打弱装）情形。它是 CS:S 的本地近似评分，不是 HLTV 官方 Rating 3.0。见[算法说明](ALGORITHM.md)。

> **1.6.0 修复**：2026-12-16 的 CS:S 更新之后，SourceMod 的 `CS_GetTeamScore` 返回乱数（实测出现 `T=1103 CT=29159`），插件曾因此在第 1 回合结束后误判 13 分并退回主菜单。1.6.0 起回合胜场由插件自己按 `round_end` 胜者累计，换边快照与 13 分判定都用自数结果；计分板用 SDKTools 的 `SetTeamScore` 写 team 实体 `m_iScore`（运行时查表，不走已失效的 gamedata 偏移），不再调用 `CS_GetTeamScore` / `CS_SetTeamScore`。旧版 1.5.5 源码保留在 [legacy/v1.5.5](legacy/v1.5.5)。

## 能做什么

- **12 回合自动换边** — T 与 CT 交换阵营，原来的队伍分数跟着队伍走。
- **自己数回合胜场** — 按 `round_end` 的 winner 累计 T/CT 胜场，13 分判定与换边快照不再依赖 `CS_GetTeamScore`。
- **保留原班队友** — 真人与 BOT 的身份、名字、击杀、死亡和 MVP 在换边后保留。
- **上半场、下半场、全场三段评分** — 同时展示回合数、K/D、ADR、KAST 和模型输入。
- **考虑装备差距** — 用双方携带的枪械与护甲估算经济权重，优势装备击杀弱装备对手时降低相关贡献。
- **记录多杀与局势变化** — 至少两杀的回合计入 MK，按击杀前后的局势估算 Swing。
- **13 分结束比赛** — 输出结果，等待两秒让控制台消息送达后返回菜单。
- **保存 CSV** — 写出每位参赛者三段统计，方便复核公式和分析数据。

### 一场比赛的流程

~~~mermaid
flowchart LR
    A[新比赛开始] --> B[上半场 12 个有效回合]
    B --> C[双方换边并恢复战绩]
    C --> D[继续下半场]
    D --> E[一队先得 13 分]
    E --> F[输出三段评分与 CSV]
    F --> G[两秒后返回菜单]
~~~

例如，上半场你所在的 T 队打出 **8∶4**，换到 CT 后，原班队友和个人战绩保留，计分板对应为 **T 4∶CT 8**。

## 开始游戏

安装后，在 Steam 的 CSS 启动选项加入：

~~~text
-insecure
~~~

1. 从 Steam 启动 CSS，建立本地 BOT 房。
2. 从一场新比赛开始，让插件完整记录回合。
3. 比赛中在控制台输入 <code>sm_rating</code>，或聊天输入 <code>!rating</code>，查看已结算回合。
4. 一队达到 13 分后，在控制台查看最终结果。返回菜单后，已打印的文本仍可查看。

插件运行于本地 listen server。使用 <code>-insecure</code> 启动时，游戏会拒绝加入 VAC 安全服务器。

### 会看到哪些数据

| 数据 | 含义 |
|---|---|
| 上半场 / 下半场 / 全场 Rating | 使用对应时间段累计数据计算的模型评分 |
| R、K/D | 已结算回合数、原始击杀与死亡 |
| ADR | 每回合平均有效生命伤害 |
| KAST | 有击杀、助攻、存活或被队友交易的回合比例 |
| eK、eD、eADR、eKAST | 装备权重修正后的模型输入 |
| MK | 至少两杀的回合数 |
| Swing | 击杀前后的胜率变化贡献，按回合平均 |

评分面板只计算已结算回合。全场评分会合并两半场的输入再计算，由于评分是非线性的，结果可能与两个半场评分的加权平均不同。

## 评分怎么算

Entry 用六项输入计算总分：经济修正击杀率、死亡率、每回合伤害、KAST、多杀回合比例和 Swing。所有玩家共用同一套公式。全场先合并两半场的累计量再算分；零回合显示 N/A，打完一回合开始照常显示，没有短局门槛或最高分封顶。

严格 anti-eco 由 5v5 冻结结束时的装备判定，不把手枪后的第二局一律算作 anti-eco。装备明显占优时，顺风击杀弱枪的击杀点和有效伤害权重下降；Swing 仍看局面，救回濒临输掉的回合可以有较高贡献。手枪局不套用严格 anti-eco 修正。

[阅读完整算法、输入单位和 CSV 字段说明](ALGORITHM.md)

## 编译安装

需要 SourceMod 1.12、SDKTools、SDKHooks、CS:Source 扩展与 gamedata。

在仓库根目录编译：

~~~powershell
New-Item -ItemType Directory -Force build
& '你的SourceMod目录/scripting/spcomp64.exe' src/css_halftime.sp '-obuild/css_halftime.smx'
~~~

把生成的 SMX 放到：

~~~text
cstrike/
└─ addons/
   └─ sourcemod/
      └─ plugins/
         └─ css_halftime.smx
~~~

重启游戏并新建 BOT 房。首次运行生成 <code>cstrike/cfg/sourcemod/css_halftime.cfg</code>。

### 常用命令与配置

| 命令或配置 | 用途 | 默认值 |
|---|---|---|
| <code>sm_rating</code> / <code>!rating</code> | 查看当前已结算评分 | — |
| <code>sm_halftime_status</code> | 检查回合数、换边状态与队伍分数 | — |
| <code>sm_local_halftime</code> | 启用本地换边插件 | 1 |
| <code>sm_local_halftime_rounds</code> | 设置上半场回合数 | 12 |
| <code>sm_local_rating_fitted_economy</code> | 使用拟合的个人经济权重，下回合生效 | 1 |
| <code>sm_local_rating_context_swing</code> | 使用含地图和局势的 Swing，下回合生效 | 1 |
| <code>sm_local_rating_anti_eco</code> | 启用严格 anti-eco 击杀、伤害修正（依赖拟合经济权重） | 1 |
| <code>sm_local_rating_gear_swing</code> | 启用严格 anti-eco 装备感知 Swing（依赖局势 Swing） | 1 |

当前版本以 **先得 13 分**触发赛后结算。

## 数据保存在哪里

~~~text
cstrike/addons/sourcemod/logs/
└─ local-rating-时间.csv
~~~

每位参赛者写入上半场、下半场、全场三行。CSV 包括原始战绩和模型累计输入，可以按 [算法说明](ALGORITHM.md) 重算。

插件从新比赛开始采集。中途载入前发生的回合没有记录，CSV 使用本次连接的 client serial 标识参赛者。

## 验证记录

1.5.5 通过 SourcePawn 1.12.0.7264 编译。离线运行编译后的评分函数，839 条输入的两位小数均与冻结的 Python Entry 模型一致；23 个模拟事件场景中的经济与 Swing 行为与 1.5.4 一致；1.5.5 尚未做 CS:S 引擎内对局验收。

1.6.0 通过 SourcePawn 1.12.0.7255 编译，并在 CS:S 引擎内（de_mirage_csgo_new，1 真人 + 9 BOT）验证了自数胜场、换边快照与恢复、计分板写入和结算返回菜单。详情见[验证说明](VALIDATION.md)。

## 项目结构

| 文件 | 用途 |
|---|---|
| [src/css_halftime.sp](src/css_halftime.sp) | 比赛回合、换边、身份与战绩恢复 |
| [src/css_halftime_rating.inc](src/css_halftime_rating.inc) | 统计采集、Entry 评分和结果输出 |
| [src/css_rating_economy.inc](src/css_rating_economy.inc) | 装备等级、权重与命中前采样 |
| [src/css_rating_multikill.inc](src/css_rating_multikill.inc) | 历史多杀累计字段计算 |
| [legacy/v1.5.5](legacy/v1.5.5) | 1.5.5 原版源码（使用 `CS_GetTeamScore` 的旧实现） |
| [ALGORITHM.md](ALGORITHM.md) | 完整公式、输入单位与估算口径 |
| [VALIDATION.md](VALIDATION.md) | 已完成的受控验证与范围 |

## 后续完善

- 用 CS:S 实际装备和回合日志验证严格 anti-eco 判定与 Swing。
- 对照更多本地比赛数据校准经济权重。
- 继续测试完整比赛中的换边、异常中断与统计一致性。

---

想让 Mirage 的 T 方 BOT 配合执行进攻，可以搭配 [Mirage 战术训练插件](https://github.com/zhongyun1213-design/css-mirage-t-tactics) 使用。
