# LocationKeepAlive — LiveContainer 定位保活補丁

LiveContainer 補丁插件（tweak）：在承載 guest app 的 LC 進程內啟動**連續高精度定位**，藉此取得 iOS 背景執行權限，讓 LiveContainer（與其內的 guest app）持續存活不被系統凍結/終止。

- 純保活用途：**不寫檔、不上傳、不落地任何座標資料**（僅 NSLog 狀態變化，方便除錯）
- 載入即生效：無配置檔、無 bundle ID 過濾
- 決策核心為純 C 狀態機（`core/`），本機可跑 TDD 單元測試；Apple 接線層在 `shell/`

## 構建

本專案在 Windows 上開發，構建交給 GitHub Actions（macOS runner）：

1. 把本 repo 推上 GitHub
2. push 到 `main` → Actions 頁面下載 artifact `LocationKeepAlive`（內含 `LocationKeepAlive.dylib`）
3. 打 `v*` tag（如 `v1.0.0`）→ 自動建立 Release 並附上 dylib
4. 本機有 macOS + Xcode 也可以直接 `make`

## 安裝（LiveContainer 內）

1. 下載 `LocationKeepAlive.dylib`
2. LC 主界面 → **Tweaks** 分頁 → `+` → **Import Tweak** → 選擇 dylib
   - 要讓**所有** guest app 保活：放根目錄 `Tweaks` 資料夾（全域）
   - 只想保活**特定** app：建立子資料夾匯入，再到該 app 設定頁把 **Tweak Folder** 指到該資料夾
3. LC 會在啟動 app 前自動對 tweak 重簽（`TweakInfo.plist` 記錄），無需手動簽名
4. 停用：把檔名加上 `.disabled` 後綴（如 `LocationKeepAlive.dylib.disabled`）或直接刪除

## 授權要求（重要）

- 首次在 guest app 內會請求**「永遠」定位授權**，請選「使用 App 期間」→「永遠」（允許升級）
- **授權彈窗能否出現取決於 guest app 的 Info.plist 是否含定位 usage keys**（LC 的 LiveProcess 程序缺這些鍵）。guest app 本身有使用定位（如導航、外送類 app）→ 彈窗正常；guest 沒有 → 外掛安靜待命不 crash（優雅降級，不保活）
- 授權被拒 → 插件永久停止重試（省電）；想再啟用請到 設定 → 隱私權 → 定位服務 開啟

## 驗證保活是否生效

- Xcode/Console.app 連接裝置，過濾 `LKA` 可看到：授權狀態變化、`startUpdatingLocation`、`first location fix received`
- App 退到背景數分鐘後切回，進程未被重啟（畫面/狀態保持）即保活成功
- 設定 → 電池 可觀察 LC 與該 guest 的耗電占比

## 已知取捨

- 連續 Best 精度 GPS 會明顯增加耗電（保活與省電本質衝突，這是用戶選擇的方案）
- 預設不開 `showsBackgroundLocationIndicator`（不顯示藍色定位列；想對自己透明可自行打開）
- 被系統殺死後不使用顯著位置變化(SLC)復活 — SLC 喚起的是 LC 本體 UI 而非 guest app

## 開發

```
核心狀態機測試（Windows / zig）: pwsh tests/run_tests.ps1
核心狀態機測試（macOS）        : make test
構建 dylib（macOS）            : make
```

架構：`core/LKAEngine`（純 C 決策狀態機）+ `shell/LKADriver`（ObjC 接線：constructor → didFinishLaunching → CLLocationManager）。驗收標準見 `agent/question.md`。
