# deep_todos.md — 歷史任務紀錄

## 輪次 1（2026-12-15）：研究與需求確認

- [x] 調研 LiveContainer 補丁插件機制（TweakLoader：Tweaks/ 資料夾、dlopen、自動重簽、.disabled 停用）
- [x] 調研 LC 架構（現代模式：LiveProcess 承載 guest；插件運行於承載進程）
- [x] 驗證 Info.plist：UIBackgroundModes 含 location（主 LC 與 LiveProcess 皆有）；LiveProcess 缺 NSLocation usage keys → 需優雅降級
- [x] question 工具確認 4 項決策：GitHub Actions 構建 / 純保活不留資料 / 連續高精度 / 載入即生效
- [x] 寫入 agent/question.md（AC-1..AC-4 驗收標準）

## 輪次 2（2026-12-15）：實作

- [ ] agent 紀錄檔初始化 + git init
- [ ] 安裝 zig（本機 TDD 環境）
- [ ] RED：tests/test_lka_engine.c（預期編譯失敗/測試失敗）
- [ ] GREEN：core/LKAEngine.c 通過全部測試
- [ ] shell/LKADriver.m ObjC 接線層
- [ ] Makefile（macOS arm64 + ad-hoc 簽名）
- [ ] .github/workflows/build.yml
- [ ] README.md
- [ ] 全量回歸 + 完成報告
