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
