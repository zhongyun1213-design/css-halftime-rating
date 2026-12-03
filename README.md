# CSS Local Halftime & Approx Rating

Counter-Strike: Source / SourceMod 本地 BOT 房插件，版本 1.2.0。

- 12 回合换边，保留客户端、BOT 身份、个人战绩和队伍分数。
- 一方达到13分时，输出上半场、下半场、全场近似Rating、K/D、ADR、KAST；聊天 `!rating` 或控制台 `sm_rating` 重看。
- 禁用本地房间的胜场/回合/时间自动换图限制，13分后仍留在当前地图；评分冻结，显式重开比赛或换图重置。
- 装备差距修正击杀和多杀分项，保留原始数据。完整公式见 [ALGORITHM.md](ALGORITHM.md)。

## 构建与安装

需要已有 SourceMod 1.12、SDKTools、SDKHooks、CS:Source 扩展及其 gamedata。用 SourceMod 自带编译器：

```powershell
New-Item -ItemType Directory -Force build
& '路径/spcomp64.exe' src/css_halftime.sp '-obuild/css_halftime.smx'
```

将生成的 `css_halftime.smx` 复制到游戏 `cstrike/addons/sourcemod/plugins/`，Steam 启动项加入 `-insecure`，重启游戏后建立本地BOT房。首次运行生成 `cfg/sourcemod/css_halftime.cfg`。需要从新地图或新比赛开始采集，无法恢复载入之前的数据。

## 状态与限制

这是独立公开公式，非HLTV/Faceit/完美/5E官方算法，未用职业比赛数据拟合；没有Round Swing胜率模型。装备快照回退有约0.1秒采样间隔。普通100HP且无复活/治疗的回合口径；仅启用于listen server。

已做受控游戏测试：中场12/1/13分段统计、13分结算、保留当前地图、伤害40+60截断、AWP对无甲默认手枪约0.45击杀点。尚未完整人工实战验收及平台评分误差校准。

CSV输出到游戏 `addons/sourcemod/logs/local-rating-时间.csv`，包含客户端serial而非永久Steam身份。仓库只发布源码及说明，不包含用户统计、凭据、游戏资源或第三方运行库。
