# deep_todos.md — 歷史任務紀錄

## 輪次 1（2026-12-15）：研究與需求確認

- [x] 調研 LiveContainer 補丁插件機制（TweakLoader：Tweaks/ 資料夾、dlopen、自動重簽、.disabled 停用）
- [x] 調研 LC 架構（現代模式：LiveProcess 承載 guest；插件運行於承載進程）
- [x] 驗證 Info.plist：UIBackgroundModes 含 location（主 LC 與 LiveProcess 皆有）；LiveProcess 缺 NSLocation usage keys → 需優雅降級
- [x] question 工具確認 4 項決策：GitHub Actions 構建 / 純保活不留資料 / 連續高精度 / 載入即生效
- [x] 寫入 agent/question.md（AC-1..AC-4 驗收標準）

## 輪次 2（2026-12-15）：實作（TDD）

- [x] agent 紀錄檔初始化 + git init（commit b932484）
- [x] 安裝 zig 0.17.1（winget，zig cc 作為本機 C 編譯器）
- [x] RED：tests/test_lka_engine.c（11 個測試）— 首跑發現 include 路徑問題補 -Icore；修正後 RED 原因=LKAEngine.c 不存在（編譯失敗）✓
- [x] GREEN：core/LKAEngine.c — 首個真 bug 由測試抓出：create() 漏存 ops 指標（null deref panic）；修復後 11/11 通過
- [x] shell/LKADriver.m ObjC 接線層（constructor + didFinishLaunching + CLLocationManager + 防禦性重啟）
- [x] Makefile（arm64 + -Icore 修正 + codesign ad-hoc；移除無 recipe 的 sign 目標）
- [x] .github/workflows/build.yml（push→artifact、tag v*→Release）
- [x] README.md（官方文件確認：LC Tweaks 分頁導入、LC 自動重簽）
- [x] 全量回歸（11/11 通過，commit 4021cb2）+ 完成報告

## 輪次 3（2026-12-15）：發布 GitHub（含 CI 修復）

- [x] 建立遠端 repo s12ryt/LocationKeepAlive-dylib（public）
- [x] git remote add origin + push -u origin master（4 commits）
- [x] CI「Build tweak」push 觸發（run 49388709159）→ **RED：failure**
- [x] gh run view --log-failed 定位：Makefile 只 mkdir build/，object 輸出 build/core/、build/shell/ 子目錄不存在 → clang 'unable to open output file'
- [x] 修復（commit ef63afd）：編譯規則加 @mkdir -p $(@D)、make test 補 mkdir -p build；取消排隊中的舊 run
- [x] CI 重跑（run 49390247198）→ **GREEN：success**
- [x] gh run download 下載 artifact 驗證：90080 bytes Mach-O ARM64 MH_DYLIB ✓
- [x] tag v1.0.0 → CI 自動建 Release 附 dylib（永久下載點，artifact 90 天過期）
  - 過程 2：tag run 49391526163 RED（HTTP 403）→ build.yml 加 permissions: contents: write（commit 68b881c）→ tag 重打
  - 過程 3：重打的 tag run 因 macOS runner 容量不足被 infra 中止（15m 未獲 runner）→ gh run rerun → **綠燈**，Release v1.0.0 + LocationKeepAlive.dylib（90080 bytes）上線
  - master 構建另兩次全綠（runs 49390247198、49391796801）
