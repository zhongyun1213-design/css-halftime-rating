<div align="center">

# CSS · 换边与赛后评分

**打一场有上下半场的本地 BOT 比赛，把战绩带到换边后，再看完整比赛的评分。**

![Version](https://img.shields.io/badge/version-1.4.0-527e61)
![Game](https://img.shields.io/badge/game-CS%3ASource-384a5c)
![Model](https://img.shields.io/badge/rating-Eco6%20Poly2-d59b38)

[能做什么](#能做什么) · [开始游戏](#开始游戏) · [评分怎么算](#评分怎么算) · [编译安装](#编译安装)

</div>

---

给 **Counter-Strike: Source 本地 BOT 房**使用的 SourceMod 插件。打完 12 个有效回合自动换边，保留原队伍成员和战绩；一队先到 13 分后，输出上半场、下半场及全场数据，再返回菜单。

> 当前版本 **1.4.0**。评分采用 Antigravity 2026-12-05 报告推荐的 **联合 251 图 Eco-6 Poly2 拟合模型**。经济修正与回合胜率变化使用 CSS 本地估算，具体口径公开在 [算法说明](ALGORITHM.md)。

## 能做什么

- **12 回合自动换边** — T 与 CT 交换阵营，原来的队伍分数跟着队伍走。
- **保留原班队友** — 真人与 BOT 的身份、名字、击杀、死亡和 MVP 在换边后保留。
- **上半场、下半场、全场三段评分** — 同时展示回合数、K/D、ADR、KAST 和模型输入。
- **考虑装备差距** — 用双方携带的枪械与护甲估算经济权重，优势装备击杀弱装备对手时降低相关贡献。
- **记录多杀与局势变化** — 至少两杀的回合计入 MK，同时按击杀前后存活人数估算 Swing。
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
| SwingProxy | 击杀前后的人数局势变化，按回合平均 |

评分面板只计算已结算回合。全场评分会合并两半场的输入再计算，二次模型下可能与两个半场评分的加权平均不同。

## 评分怎么算

先用六项输入计算基准分，再做一次二次映射：

~~~text
z = 0.586072 × eK/R − 0.361260 × eD/R + 0.005163 × eADR
    + 0.002190 × eKAST − 0.040099 × MK/R + 0.044114 × Swing + 0.417709

Rating = 0.235157 + 0.618918 × z + 0.136823 × z²
~~~

eKAST 与 Swing 按百分数数值代入，例如 **65.7** 和 **8.35**。MK 每个多杀回合最多计一次。模型中的负 MK 系数按报告保留，多杀还会通过击杀、伤害和 Swing 影响总分。

**一个可复算的样例**：28 回合，eK=22、eD=20、eADR=88.6、eKAST=65.7、MK=8、Swing=8.35，模型结果约为 **1.552900**。

### 本地数据怎么估算

| 输入 | 本地实现 |
|---|---|
| 经济权重 | 按双方最强持有枪械、护甲和头盔分级 |
| 经济伤害 | 每次有效生命伤害乘对应装备权重 |
| 经济 KAST | 结合击杀、40 伤害助攻、存活与五秒交易窗口 |
| SwingProxy | 以双方存活人数的变化估算胜率变化 |
| 多杀 | 每回合达到两杀及以上时计一次 |

经济与 Swing 的本地代理会影响评分。SwingProxy 目前没有地图、位置、包状态、剩余时间、拆弹器和助攻分摊特征。报告作者给出的职业样本拟合精度，需要对应的输入数据才能成立。

[阅读完整算法、单位和 CSV 字段说明](ALGORITHM.md)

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

当前版本以 **先得 13 分**触发赛后结算。

## 数据保存在哪里

~~~text
cstrike/addons/sourcemod/logs/
└─ local-rating-时间.csv
~~~

每位参赛者写入上半场、下半场、全场三行。CSV 包括原始战绩和模型累计输入，可以按 [算法说明](ALGORITHM.md) 重算。

插件从新比赛开始采集。中途载入前发生的回合没有记录，CSV 使用本次连接的 client serial 标识参赛者。

## 验证记录

| 检查 | 已记录结果 |
|---|---|
| 模型样例 | SourcePawn 得到 1.552900，与报告公式对应 |
| 实体伤害 | 正常装备下记录一次击杀、一次死亡和 100 有效生命伤害 |
| 12 回合换边 | 十个客户端身份、名字、战绩和 MVP 保留，8∶4 随原队伍变成 4∶8 |
| 13 分结算 | 生成十名参赛者共 30 行 CSV，三段回合数为 12 / 5 / 17 |
| CSV 重算 | 30 条评分均在四位小数输出精度内 |
| 结束比赛 | 日志记录最终评分与返回菜单回调 |

上述换边与结算检查使用测试工具控制回合胜负。普通 100HP、无治疗复活的回合是当前统计口径，持续实战表现仍需结合游戏记录检查。

[查看完整验证说明](VALIDATION.md)

## 项目结构

| 文件 | 用途 |
|---|---|
| [src/css_halftime.sp](src/css_halftime.sp) | 比赛回合、换边、身份与战绩恢复 |
| [src/css_halftime_rating.inc](src/css_halftime_rating.inc) | 统计采集、Poly2 评分和结果输出 |
| [src/css_rating_economy.inc](src/css_rating_economy.inc) | 装备等级、权重与命中前采样 |
| [src/css_rating_multikill.inc](src/css_rating_multikill.inc) | 历史多杀累计字段计算 |
| [ALGORITHM.md](ALGORITHM.md) | 完整公式、输入单位与估算口径 |
| [VALIDATION.md](VALIDATION.md) | 已完成的受控验证与范围 |

## 后续完善

- 增强 Swing 的局势特征与助攻贡献分摊。
- 对照更多本地比赛数据校准经济权重。
- 继续测试完整比赛中的换边、异常中断与统计一致性。

---

想让 Mirage 的 T 方 BOT 配合执行进攻，可以搭配 [Mirage 战术训练插件](https://github.com/zhongyun1213-design/css-mirage-t-tactics) 使用。
