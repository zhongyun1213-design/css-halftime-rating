# CSS Local Halftime & Approx Rating

CSS 本地 BOT 房 SourceMod 插件，版本 1.4.0。

- 12 回合换边，保留身份、个人战绩和队伍分数。
- 一队到 13 分输出上下半场及全场评分、K/D、ADR、KAST 与模型输入，两秒后返回菜单。结果在控制台查看。
- 按 Antigravity 2026-12-05 联合 251 图报告的二次模型计算，经济与 Swing 使用本地估算。见 [ALGORITHM.md](ALGORITHM.md)。

## 构建安装

需要 SourceMod 1.12、SDKTools、SDKHooks、CS:Source 扩展与 gamedata。

    New-Item -ItemType Directory -Force build
    & '路径/spcomp64.exe' src/css_halftime.sp '-obuild/css_halftime.smx'

SMX 放入游戏 cstrike/addons/sourcemod/plugins/，Steam 启动项加入 -insecure。重启建立本地 BOT 房，从新比赛开始采集。配置生成在 cfg/sourcemod/css_halftime.cfg。

比赛中控制台 sm_rating 或聊天 !rating 查看已结算数据。CSV 输出到 addons/sourcemod/logs/local-rating-时间.csv。返回菜单后查看已打印的控制台文本。

适用普通 100HP、无治疗复活的回合。职业拟合精度由报告作者提供，本地评分受代理输入限制。
