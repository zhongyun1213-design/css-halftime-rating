# 1.4.0 validation, 2026-12-05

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
