# 验证记录

## 1.6.0（2026-12-17）

- 背景：2026-12-16 23:53 的 CS:S 更新（Steam buildid 27426680）之后，SourceMod 1.12.0.7255 的 `CS_GetTeamScore` 返回乱数。实测日志：`RATING_FINAL T=1103 CT=29159`，换边快照 `HALFTIME snapshot T=-18346 CT=-20547`。1.5.5 的 `RatingCheckFinish` 据此在首个回合结束后误判 13 分，随后 `ServerCommand("disconnect")` 返回主菜单。
- 变更：回合胜场改为插件按 `round_end` 的 winner 自己统计（`tWins`/`ctWins`）；13 分判定、换边快照、评分面板和 `RATING_FINAL` 日志都用自数结果；换边后胜场随原班人马交换（T 槽得到原 CT 胜场）。计分板改用 SDKTools 的 `SetTeamScore`（写 team 实体 `m_iScore` 网络属性，运行时查表，不走已失效的 gamedata 偏移）恢复并在每回合结束后校准；不再调用 `CS_GetTeamScore` / `CS_SetTeamScore`。玩家 kills/deaths/MVP 快照与恢复保持不变（`CS_GetMVPCount`/`CS_SetMVPCount` 本次对局无报错）。
- 引擎内测试（de_mirage_csgo_new，1 真人 + 9 BOT，T 方，本地 listen server）：
  - 自数与引擎读数一致：`WINS T=... CT=... engineT=... engineCT=...` 每回合两对数相同（例：`T=0 CT=1 engineT=0 engineCT=1`；`T=1 CT=1 engineT=1 engineCT=1`）。
  - 临时构建（`sm_local_halftime_rounds=1`）验证换边：`HALFTIME snapshot T=0 CT=1` → `RESTORE_ENGINE T=1 CT=0` / `RESTORE T=1 CT=0`（round_start、RequestFrame、freeze_end 三次恢复），比分随原班人马交换正确、无崩溃；下半场后续回合自数与引擎读数继续一致。
  - 临时构建（结算阈值 2 分）验证结算路径：`WINS T=2 CT=1` → `RATING_FINAL T=2 CT=1` → CSV 写出 → 2 秒后 `RATING_RETURN_MENU`，游戏正常回主菜单。
  - 正式 1.6.0（默认 12 回合 / 13 分）对局：第 1、2、3 回合均正常记分，`RATING_FINAL` 不再在第 1 回合误触发。
- 未跑完整 12 回合上半场 + 13 分的整场对局；换边与结算路径通过上述同代码路径的临时构建验证。

## 1.5.5（2026-12-13）

- SourcePawn 1.12.0.7264 编译通过。
- 使用编译后的 SMX 在离线 SourcePawn 虚拟机中复算：120 条职业赛输入及 719 条 CS:S 历史有效分段输入。与冻结的 Python Entry 结果最大绝对差约 0.00000101；839/839 条在两位小数一致，838/839 条在四位小数一致。
- 23 个模拟事件场景的经济权重、Swing 和回退行为与 1.5.4 一致；包括装备优势、落后救局、捡枪、换边、阵容不全和开关。这些场景使用模拟引擎输入，不是游戏内验收。
- 未运行 1.5.5 的 CS:S 引擎对局。职业赛数据用来做拟合与数值复算，不能证明 CS:S 评分等价于 HLTV。

## 历史版本

### 1.4.0 validation, 2026-12-05

SourceMod 1.12.0.7255 compilation completed. A temporary harness compiled the same rating implementation and ran in a local CSS listen server.

- Given eK=22, eD=20, eADR=88.6, eKAST=65.7, MK=8, Swing=8.35, rounds=28, the SourcePawn model returned 1.552900, matching the supplied Poly2 function within 0.00001.
- Real SDKHooks damage caused one enemy death. Recorded one kill, one death, 100 damage, 1.000 eK, 1.000 eD and 100 weighted damage for equal equipment.
- The manpower proxy recorded 0.109756 for a 5v5 opening and 0.058823 for a 4v1 cleanup.
- Twelve controlled played rounds triggered halftime at 8:4. All ten client identities, names, frags, deaths and MVP counts persisted, teams switched, and team score became 4:8.
- Continued to 4:13. The final CSV contained 30 rows for ten participants across 12 first-half, 5 second-half and 17 total rounds.
- Recomputed all 30 CSV ratings using the documented formula. Maximum difference was 0.00009548, within four-decimal formatting precision.
- Server logs recorded final rating output and the return-to-menu callback.
- Production SMX is installed locally. Temporary runtime test commands are excluded from production source.

Round wins were induced by the test harness to exercise lifecycle transitions. These checks establish collection, arithmetic, halftime and finish behavior. They do not calibrate the local economy and Swing proxies against professional match inputs.
