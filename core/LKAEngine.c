/*
 * LKAEngine.c — 授權/錯誤/暫停決策狀態機（純 C，無 Apple 依賴）
 *
 * 功能索引：
 *   - 狀態與生命週期     : struct LKAEngine / lka_engine_create / lka_engine_destroy
 *   - 授權決策核心       : apply_auth（依 CLAuthorizationStatus 分派）
 *   - 事件入口           : lka_engine_on_app_ready / on_auth_change / on_location_error / on_updates_paused
 *   - 觀察介面           : lka_engine_is_tracking / lka_engine_is_dead
 */

#include "LKAEngine.h"

#include <stdlib.h>

struct LKAEngine {
    const LKAOps *ops;
    bool app_ready;        /* didFinishLaunching 之後才允許定位動作 */
    bool auth_requested;   /* requestAlways 只發一次，避免系統判定騷擾 */
    bool tracking;         /* 目前應處於 startUpdatingLocation 狀態 */
    bool dead;             /* Denied/Restricted 終態，不再重試 */
    LKAAuthStatus last_auth;
};

static void apply_auth(LKAEngine *e, LKAAuthStatus s) {
    switch (s) {
    case LKA_AUTH_ALWAYS:
        if (!e->tracking) {
            e->ops->start_updating(e->ops->ctx);
            e->tracking = true;
        }
        break;
    case LKA_AUTH_WHEN_IN_USE:
        /* 前景保活立即啟動，同時請求升級 Always（僅一次） */
        if (!e->auth_requested) {
            e->ops->request_always_auth(e->ops->ctx);
            e->auth_requested = true;
        }
        if (!e->tracking) {
            e->ops->start_updating(e->ops->ctx);
            e->tracking = true;
        }
        break;
    case LKA_AUTH_NOT_DETERMINED:
        if (!e->auth_requested) {
            e->ops->request_always_auth(e->ops->ctx);
            e->auth_requested = true;
        }
        break;
    case LKA_AUTH_DENIED:
    case LKA_AUTH_RESTRICTED:
        if (e->tracking) {
            e->ops->stop_updating(e->ops->ctx);
            e->tracking = false;
        }
        e->dead = true;
        break;
    default:
        break; /* UNKNOWN：尚無資訊，不動作 */
    }
}

LKAEngine *lka_engine_create(const LKAOps *ops) {
    if (!ops) return NULL;
    LKAEngine *e = calloc(1, sizeof *e);
    if (e) {
        e->ops = ops;
        e->last_auth = LKA_AUTH_UNKNOWN;
    }
    return e;
}

void lka_engine_destroy(LKAEngine *engine) {
    free(engine);
}

void lka_engine_on_app_ready(LKAEngine *engine) {
    if (!engine || engine->app_ready) return;
    engine->app_ready = true;
    if (engine->last_auth != LKA_AUTH_UNKNOWN) apply_auth(engine, engine->last_auth);
}

void lka_engine_on_auth_change(LKAEngine *engine, LKAAuthStatus status) {
    if (!engine) return;
    engine->last_auth = status; /* 就緒前僅記錄，就緒後立即生效 */
    if (!engine->app_ready || engine->dead) return;
    apply_auth(engine, status);
}

void lka_engine_on_location_error(LKAEngine *engine, int code) {
    if (!engine || !engine->app_ready || engine->dead) return;
    if (code == LKA_ERROR_DENIED) {
        if (engine->tracking) {
            engine->ops->stop_updating(engine->ops->ctx);
            engine->tracking = false;
        }
        engine->dead = true;
    }
    /* kCLErrorLocationUnknown(0) 與網路等暫態錯誤：忽略，保持追蹤 */
}

void lka_engine_on_updates_paused(LKAEngine *engine) {
    if (!engine || !engine->app_ready || engine->dead || !engine->tracking) return;
    engine->ops->start_updating(engine->ops->ctx); /* 防禦性重啟 */
}

bool lka_engine_is_tracking(const LKAEngine *engine) {
    return engine && engine->tracking;
}

bool lka_engine_is_dead(const LKAEngine *engine) {
    return engine && engine->dead;
}
