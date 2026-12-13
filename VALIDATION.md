# 验证记录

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
