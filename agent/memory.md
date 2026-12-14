# memory.md — 操作紀錄

僅記錄關鍵讀/寫/刪除操作（程式碼檔案的每次迭代不逐一列出，見 deep_todos.md 的輪次摘要）。

| 日期 | 操作 | 對象 | 備註 |
|---|---|---|---|
| 2026-12-15 | 讀 | LiveContainer repo: docs/guides/tweaks.md, architecture.md, TweakLoader/TweakLoader.m, LiveProcess/main.m, Info.plist x2 | 研究插件機制與 Info.plist 定位鍵值（詳見壓縮摘要/研究結論） |
| 2026-12-15 | 寫 | agent/question.md | 用戶 4 項決策 + TDD 驗收標準 AC-1..AC-4 |
| 2026-12-15 | 寫 | agent/項目表.md, agent/memory.md, agent/deep_todos.md | 紀錄檔初始化 |
| 2026-12-15 | 寫 | git init | 建立本地 repo（.gitignore 一併建立） |
| 2026-12-15 | 安裝 | zig 0.17.1（winget） | 用於本機 TDD（zig cc 編譯純 C 核心） |
| 2026-12-15 | 寫 | core/LKAEngine.c, shell/LKADriver.m, Makefile, build.yml, README.md, tests/ | GREEN 實作 + 構建交付物 |
| 2026-12-15 | 讀 | livecontainer.github.io/docs/guides/tweaks.md | 確認導入方式（Tweaks 分頁）與 LC 自動重簽行為 |
| 2026-12-15 | 寫 | GitHub repo s12ryt/LocationKeepAlive-dylib（github-mcp create_repository，public） | https://github.com/s12ryt/LocationKeepAlive-dylib |
| 2026-12-15 | 寫 | git remote add origin + push -u origin master | 4 commits 推上遠端，CI「Build tweak」自動觸發（run 49388709159） |
| 2026-12-15 | 讀 | CI run 49388709159 失敗日誌（gh run view --log-failed） | RED：Makefile 只建 build/ 未建 build/core、build/shell 子目錄，clang 無法輸出 object |
| 2026-12-15 | 寫 | Makefile 修正（commit ef63afd）：編譯規則內 @mkdir -p $(@D)；make test 補 mkdir -p build；取消注定失敗的排隊 run 49388799705 | CI run 49390247198 綠燈 |
| 2026-12-15 | 讀/寫 | gh run download 下載 artifact 驗證 | LocationKeepAlive.dylib 90080 bytes、Mach-O 0xFEEDFACF、cputype 0x0100000C (ARM64)、filetype 0x6 (MH_DYLIB) ✓ |
| 2026-12-15 | 寫 | .github/workflows/build.yml 加 permissions: contents: write（commit 68b881c） | tag run 49391526163 RED：HTTP 403 Resource not accessible by integration（新 repo GITHUB_TOKEN 預設 read-only，無法建 Release） |
| 2026-12-15 | 寫 | tag v1.0.0 刪除重打（指向 68b881c） | 舊 tag 指向含缺陷 workflow 的 commit |
| 2026-12-15 | 寫 | gh run rerun 49391810496 | 首次因 macOS runner 容量不足 15 分鐘未獲配給而失敗（infra 問題非程式問題）；rerun 後綠燈 |
| 2026-12-15 | 讀 | releases API 驗證 | Release v1.0.0 附 LocationKeepAlive.dylib（90080 bytes）✓ https://github.com/s12ryt/LocationKeepAlive-dylib/releases/tag/v1.0.0 |
