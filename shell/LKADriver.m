//
//  LKADriver.m — LocationKeepAlive ObjC 接線層（僅 iOS/macOS 可編譯）
//
//  功能索引：
//    - constructor 與啟動接線   : lka_dylib_entry / +bootstrap
//    - CLLocationManager 設定   : -setupManager
//    - LKAEngine ops 橋接       : ops_request / ops_start / ops_stop
//    - 授權事件                 : -locationManagerDidChangeAuthorization:
//    - 錯誤與暫停處理           : -locationManager:didFailWithError: / -locationManagerDidPauseLocationUpdates:
//    - 定位更新（僅首幀信號）    : -locationManager:didUpdateLocations:
//    - 背景定位旗標安全設定      : -safeSetBackgroundFlag / -onDidBecomeActive
//
//  設計：所有決策交給 core/LKAEngine（純 C 狀態機），本檔只做 Apple SDK 接線。
//  不寫檔、不上傳、不落地任何座標資料（agent/question.md AC-4）。
//

#import <Foundation/Foundation.h>
#import <UIKit/UIKit.h>
#import <CoreLocation/CoreLocation.h>
#import "LKAEngine.h"

static CLLocationManager *g_manager = nil;
static LKAEngine *g_engine = nil;
static BOOL g_first_fix_logged = NO;

#pragma mark - LKAEngine ops 橋接

static void ops_request(void *ctx) {
    (void)ctx;
    NSLog(@"[LKA] requesting Always authorization");
    [g_manager requestAlwaysAuthorization];
}

static void ops_start(void *ctx) {
    (void)ctx;
    NSLog(@"[LKA] startUpdatingLocation");
    [g_manager startUpdatingLocation];
}

static void ops_stop(void *ctx) {
    (void)ctx;
    NSLog(@"[LKA] stopUpdatingLocation");
    [g_manager stopUpdatingLocation];
}

static LKAOps g_ops = { .ctx = NULL,
                        .request_always_auth = ops_request,
                        .start_updating = ops_start,
                        .stop_updating = ops_stop };

#pragma mark - Driver

@interface LKADriver : NSObject <CLLocationManagerDelegate>
@end

@implementation LKADriver

/* allowsBackgroundLocationUpdates 必須在前台設定，否則系統拋出例外 */
+ (void)safeSetBackgroundFlag {
    UIApplicationState state = [UIApplication sharedApplication].applicationState;
    if (state == UIApplicationStateBackground) return;
    @try {
        g_manager.allowsBackgroundLocationUpdates = YES;
    } @catch (NSException *e) {
        NSLog(@"[LKA] allowsBackgroundLocationUpdates failed: %@", e);
    }
}

- (void)setupManager {
    g_manager = [[CLLocationManager alloc] init];
    g_manager.delegate = self;
    g_manager.desiredAccuracy = kCLLocationAccuracyBest;
    g_manager.distanceFilter = kCLDistanceFilterNone;
    g_manager.pausesLocationUpdatesAutomatically = NO;
    g_manager.activityType = CLActivityTypeOtherNavigation;
    [LKADriver safeSetBackgroundFlag];

    [[NSNotificationCenter defaultCenter] addObserverForName:UIApplicationDidBecomeActiveNotification
                                                      object:nil queue:nil
                                                  usingBlock:^(NSNotification *n) {
        [LKADriver safeSetBackgroundFlag];
    }];
}

- (instancetype)init {
    self = [super init];
    if (self) {
        [self setupManager];
        g_engine = lka_engine_create(&g_ops);
        lka_engine_on_app_ready(g_engine);
        lka_engine_on_auth_change(g_engine, (LKAAuthStatus)g_manager.authorizationStatus);
    }
    return self;
}

#pragma mark - CLLocationManagerDelegate

- (void)locationManagerDidChangeAuthorization:(CLLocationManager *)manager {
    LKAAuthStatus st = (LKAAuthStatus)manager.authorizationStatus;
    NSLog(@"[LKA] authorization -> %ld", (long)st);
    lka_engine_on_auth_change(g_engine, st);
}

- (void)locationManager:(CLLocationManager *)manager didFailWithError:(NSError *)error {
    NSLog(@"[LKA] location error code=%ld domain=%@", (long)error.code, error.domain);
    lka_engine_on_location_error(g_engine, (int)error.code);
}

- (void)locationManagerDidPauseLocationUpdates:(CLLocationManager *)manager {
    NSLog(@"[LKA] updates paused by system; engine will restart");
    lka_engine_on_updates_paused(g_engine);
}

- (void)locationManager:(CLLocationManager *)manager didUpdateLocations:(NSArray<CLLocation *> *)locations {
    if (!g_first_fix_logged && locations.count > 0) {
        g_first_fix_logged = YES;
        NSLog(@"[LKA] first location fix received (tracking alive)");
    }
}

@end

#pragma mark - dylib 進入點

__attribute__((constructor))
static void lka_dylib_entry(void) {
    /* constructor 早於 UIApplicationMain：等 App 就緒再初始化，避免阻塞啟動 */
    [[NSNotificationCenter defaultCenter] addObserverForName:UIApplicationDidFinishLaunchingNotification
                                                      object:nil queue:nil
                                                  usingBlock:^(NSNotification *n) {
        static LKADriver *driver = nil;
        static dispatch_once_t once;
        dispatch_once(&once, ^{ driver = [[LKADriver alloc] init]; });
    }];
}
