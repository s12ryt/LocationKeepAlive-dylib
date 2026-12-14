# question.md — 需求確認與 TDD 驗收標準

> 建立日期：2026-12-15 ｜ 來源：question 工具與用戶確認
> 需求原話：「做一個LiveContainer補丁插件,實時採集定位用於LC本體保活」

## 用戶確認的決策

| # | 問題 | 決策 | 說明 |
|---|------|------|------|
| 1 | 構建方式 | **GitHub Actions 自動構建** | 推送到 GitHub 後由 CI（macOS runner）自動產出 arm64 dylib，無需本機 Mac |
| 2 | 定位資料去留 | **純保活、不留資料** | 不寫檔、不上傳、不落地任何座標；定位僅用於維持進程存活 |
| 3 | 採集精度 | **連續高精度** | desiredAccuracy=Best、distanceFilter=kCLDistanceFilterNone、pausesLocationUpdatesAutomatically=NO |
| 4 | 生效範圍 | **載入即生效** | 無配置檔、無 bundle ID 過濾；放入 LC Tweaks 資料夾即對所有 guest app 生效 |

## TDD 驗收標準（Acceptance Criteria）

### AC-1 授權狀態機（core/LKAEngine，純 C，本機 zig 測試）
1. App 就緒（didFinishLaunching）前不觸發任何定位動作
2. App 就緒且授權為 `AuthorizedAlways` → 啟動持續定位
3. App 就緒且授權為 `AuthorizedWhenInUse` → 啟動定位 + 請求升級 Always（僅一次）
4. App 就緒且授權為 `NotDetermined` → 只請求 Always 授權、不啟動
5. 授權變更為 `Denied`/`Restricted` → 停止定位並進入終態（不再重試）
6. `kCLErrorLocationUnknown(0)` → 忽略，保持定位
7. `kCLErrorDenied(1)` → 停止定位
8. 收到暫停通知 → 防禦性重啟定位
9. 冪等性：重複 on_app_ready / 重複 start 不產生重複副作用

### AC-2 接線層（shell/LocationKeepAlive，Objective-C，CI 編譯）
1. `__attribute__((constructor))` 註冊 UIApplicationDidFinishLaunchingNotification，不阻塞啟動
2. CLLocationManager：requestAlwaysAuthorization、startUpdatingLocation、Best、無 distanceFilter、pausesLocationUpdatesAutomatically=NO、allowsBackgroundLocationUpdates=YES（active 時設定）、activityType=OtherNavigation
3. 監聽 CLLocationManagerDidPauseLocationUpdatesNotification → 防禦性重啟
4. 授權狀態/錯誤餵入 LKAEngine 決策，行為透過 NSLog 觀察（僅狀態，不含座標內容）
5. guest app 無定位 usage keys 時優雅降級（不 crash、不彈窗）

### AC-3 構建與交付
1. Makefile：macOS clang 產出 arm64 `-dynamiclib`，codesign ad-hoc 簽名
2. GitHub Actions：推 tag/main 自動構建並上傳 artifact（LocationKeepAlive.dylib）
3. README：放入 `Tweaks/` 或 `Tweaks/<app>/` 的安裝說明、Always 授權要求、耗電提醒

### AC-4 不做的事（Negative Requirements）
- 不寫檔、不上傳任何定位資料
- 不過濾 bundle ID、無配置檔
- 不使用 signpost location monitoring 觸發 LC 本體 UI 喚起（避免殺死後以 LC 啟動畫面復活）
