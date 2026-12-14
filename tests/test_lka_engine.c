/*
 * test_lka_engine.c — LKAEngine 單元測試（zig cc 編譯，Windows 本機執行）
 *
 * 測試索引（對應 agent/question.md AC-1）：
 *   T1  app 就緒前不觸發任何定位動作
 *   T2  app 就緒 + Always → 啟動定位（不重複請求授權）
 *   T3  app 就緒 + WhenInUse → 啟動 + 請求升級 Always（僅一次）
 *   T4  NotDetermined → 只請求授權不啟動；授權後啟動
 *   T5  Denied → 停止並進入終態（不再重試）
 *   T6  Restricted → 同 Denied（終態）
 *   T7  kCLErrorLocationUnknown → 忽略，保持追蹤
 *   T8  kCLErrorDenied 錯誤 → 停止並終態
 *   T9  暫停通知 → 防禦性重啟；終態下忽略
 *   T10 重複 on_app_ready / 重複 auth 事件 → 冪等
 *   T11 就緒前收到的授權狀態在就緒時生效
 */

#include <stdio.h>
#include "LKAEngine.h"

static int g_failures = 0;
static int g_current_test_failures = 0;
static const char *g_current_test = "";

#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            printf("    FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);     \
            g_failures++;                                                  \
            g_current_test_failures++;                                     \
        }                                                                  \
    } while (0)

typedef struct {
    int request_count;
    int start_count;
    int stop_count;
} Recorder;

static void rec_request(void *ctx) { ((Recorder *)ctx)->request_count++; }
static void rec_start(void *ctx)   { ((Recorder *)ctx)->start_count++; }
static void rec_stop(void *ctx)    { ((Recorder *)ctx)->stop_count++; }

typedef LKAEngine *(*EngineFn)(const LKAOps *ops);

/* 每個測試都從全新 engine + recorder 開始 */
typedef struct {
    LKAEngine *engine;
    Recorder rec;
} Fixture;

static void fx_setup(Fixture *fx) {
    static LKAOps ops; /* 靜態存放，ctx 由各 fixture 攜帶 */
    fx->rec.request_count = 0;
    fx->rec.start_count = 0;
    fx->rec.stop_count = 0;
    ops.ctx = &fx->rec;
    ops.request_always_auth = rec_request;
    ops.start_updating = rec_start;
    ops.stop_updating = rec_stop;
    fx->engine = lka_engine_create(&ops);
}

static void fx_teardown(Fixture *fx) { lka_engine_destroy(fx->engine); }

#define RUN_TEST(name)                                                     \
    do {                                                                   \
        Fixture fx;                                                        \
        g_current_test = #name;                                            \
        g_current_test_failures = 0;                                       \
        fx_setup(&fx);                                                     \
        name(&fx);                                                         \
        fx_teardown(&fx);                                                  \
        printf("%s %s\n", g_current_test_failures ? "✗" : "✓", #name);     \
    } while (0)

/* ---- T1 ---- */
static void t_before_ready_no_action(Fixture *fx) {
    lka_engine_on_auth_change(fx->engine, LKA_AUTH_ALWAYS);
    lka_engine_on_auth_change(fx->engine, LKA_AUTH_NOT_DETERMINED);
    lka_engine_on_location_error(fx->engine, 0);
    lka_engine_on_updates_paused(fx->engine);
    CHECK(fx->rec.request_count == 0);
    CHECK(fx->rec.start_count == 0);
    CHECK(fx->rec.stop_count == 0);
    CHECK(!lka_engine_is_tracking(fx->engine));
}

/* ---- T2 ---- */
static void t_ready_always_starts(Fixture *fx) {
    lka_engine_on_app_ready(fx->engine);
    lka_engine_on_auth_change(fx->engine, LKA_AUTH_ALWAYS);
    CHECK(fx->rec.start_count == 1);
    CHECK(fx->rec.request_count == 0);
    CHECK(fx->rec.stop_count == 0);
    CHECK(lka_engine_is_tracking(fx->engine));
}

/* ---- T3 ---- */
static void t_ready_wheninuse_starts_and_requests_once(Fixture *fx) {
    lka_engine_on_app_ready(fx->engine);
    lka_engine_on_auth_change(fx->engine, LKA_AUTH_WHEN_IN_USE);
    CHECK(fx->rec.start_count == 1);
    CHECK(fx->rec.request_count == 1);
    /* 重複的 WhenInUse 事件不得再請求（避免系統判定為騷擾） */
    lka_engine_on_auth_change(fx->engine, LKA_AUTH_WHEN_IN_USE);
    CHECK(fx->rec.request_count == 1);
    CHECK(fx->rec.start_count == 1);
    CHECK(lka_engine_is_tracking(fx->engine));
}

/* ---- T4 ---- */
static void t_notdetermined_requests_only(Fixture *fx) {
    lka_engine_on_app_ready(fx->engine);
    lka_engine_on_auth_change(fx->engine, LKA_AUTH_NOT_DETERMINED);
    CHECK(fx->rec.request_count == 1);
    CHECK(fx->rec.start_count == 0);
    /* 使用者授予 Always 後才啟動 */
    lka_engine_on_auth_change(fx->engine, LKA_AUTH_ALWAYS);
    CHECK(fx->rec.start_count == 1);
    CHECK(fx->rec.request_count == 1);
}

/* ---- T5 ---- */
static void t_denied_stops_and_terminal(Fixture *fx) {
    lka_engine_on_app_ready(fx->engine);
    lka_engine_on_auth_change(fx->engine, LKA_AUTH_ALWAYS);
    lka_engine_on_auth_change(fx->engine, LKA_AUTH_DENIED);
    CHECK(fx->rec.stop_count == 1);
    CHECK(lka_engine_is_dead(fx->engine));
    CHECK(!lka_engine_is_tracking(fx->engine));
    /* 終態後任何事件都不得復活（含重新授予 Always 的舊事件重放） */
    lka_engine_on_auth_change(fx->engine, LKA_AUTH_ALWAYS);
    lka_engine_on_updates_paused(fx->engine);
    CHECK(fx->rec.stop_count == 1);
    CHECK(fx->rec.start_count == 1);
}

/* ---- T6 ---- */
static void t_restricted_is_terminal(Fixture *fx) {
    lka_engine_on_app_ready(fx->engine);
    lka_engine_on_auth_change(fx->engine, LKA_AUTH_RESTRICTED);
    CHECK(fx->rec.start_count == 0);
    CHECK(lka_engine_is_dead(fx->engine));
    lka_engine_on_auth_change(fx->engine, LKA_AUTH_ALWAYS);
    CHECK(fx->rec.start_count == 0);
}

/* ---- T7 ---- */
static void t_error_location_unknown_ignored(Fixture *fx) {
    lka_engine_on_app_ready(fx->engine);
    lka_engine_on_auth_change(fx->engine, LKA_AUTH_ALWAYS);
    lka_engine_on_location_error(fx->engine, LKA_ERROR_LOCATION_UNKNOWN);
    lka_engine_on_location_error(fx->engine, 2 /* network 等暫態錯誤 */);
    CHECK(lka_engine_is_tracking(fx->engine));
    CHECK(fx->rec.stop_count == 0);
    CHECK(fx->rec.start_count == 1);
}

/* ---- T8 ---- */
static void t_error_denied_stops(Fixture *fx) {
    lka_engine_on_app_ready(fx->engine);
    lka_engine_on_auth_change(fx->engine, LKA_AUTH_ALWAYS);
    lka_engine_on_location_error(fx->engine, LKA_ERROR_DENIED);
    CHECK(fx->rec.stop_count == 1);
    CHECK(lka_engine_is_dead(fx->engine));
    CHECK(!lka_engine_is_tracking(fx->engine));
}

/* ---- T9 ---- */
static void t_pause_restarts(Fixture *fx) {
    lka_engine_on_app_ready(fx->engine);
    lka_engine_on_auth_change(fx->engine, LKA_AUTH_ALWAYS);
    lka_engine_on_updates_paused(fx->engine);
    CHECK(fx->rec.start_count == 2); /* 原始啟動 + 防禦性重啟 */
    CHECK(lka_engine_is_tracking(fx->engine));
    /* 未啟動前收到暫停通知 → 不動作 */
    Fixture dead_case;
    fx_setup(&dead_case);
    lka_engine_on_app_ready(dead_case.engine);
    lka_engine_on_updates_paused(dead_case.engine);
    CHECK(dead_case.rec.start_count == 0);
    fx_teardown(&dead_case);
}

/* ---- T10 ---- */
static void t_repeated_events_idempotent(Fixture *fx) {
    lka_engine_on_app_ready(fx->engine);
    lka_engine_on_app_ready(fx->engine); /* 重複就緒 */
    lka_engine_on_auth_change(fx->engine, LKA_AUTH_ALWAYS);
    lka_engine_on_auth_change(fx->engine, LKA_AUTH_ALWAYS); /* 重複授權 */
    CHECK(fx->rec.start_count == 1);
    CHECK(fx->rec.request_count == 0);
}

/* ---- T11 ---- */
static void t_status_before_ready_applies_on_ready(Fixture *fx) {
    lka_engine_on_auth_change(fx->engine, LKA_AUTH_ALWAYS); /* 先於就緒到達 */
    CHECK(fx->rec.start_count == 0);
    lka_engine_on_app_ready(fx->engine);
    CHECK(fx->rec.start_count == 1);
}

int main(void) {
    RUN_TEST(t_before_ready_no_action);
    RUN_TEST(t_ready_always_starts);
    RUN_TEST(t_ready_wheninuse_starts_and_requests_once);
    RUN_TEST(t_notdetermined_requests_only);
    RUN_TEST(t_denied_stops_and_terminal);
    RUN_TEST(t_restricted_is_terminal);
    RUN_TEST(t_error_location_unknown_ignored);
    RUN_TEST(t_error_denied_stops);
    RUN_TEST(t_pause_restarts);
    RUN_TEST(t_repeated_events_idempotent);
    RUN_TEST(t_status_before_ready_applies_on_ready);

    if (g_failures > 0) {
        printf("\n%d check(s) failed\n", g_failures);
        return 1;
    }
    printf("\nAll tests passed\n");
    return 0;
}
