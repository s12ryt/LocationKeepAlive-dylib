#ifndef LKA_ENGINE_H
#define LKA_ENGINE_H

/*
 * LKAEngine — LocationKeepAlive 核心狀態機（純 C，無 Apple 依賴）
 *
 * 功能索引：
 *   - 授權狀態機       : lka_engine_on_app_ready / lka_engine_on_auth_change
 *   - 錯誤分類決策     : lka_engine_on_location_error
 *   - 暫停防禦性重啟   : lka_engine_on_updates_paused
 *   - 生命週期與觀察   : lka_engine_create / destroy / is_tracking / is_dead
 *
 * 語意見 agent/question.md AC-1。
 */

#include <stdbool.h>

/* 與 CLAuthorizationStatus 數值一致 */
typedef enum {
    LKA_AUTH_NOT_DETERMINED = 0,
    LKA_AUTH_RESTRICTED     = 1,
    LKA_AUTH_DENIED         = 2,
    LKA_AUTH_ALWAYS         = 3,
    LKA_AUTH_WHEN_IN_USE    = 4,
    LKA_AUTH_UNKNOWN        = -1
} LKAAuthStatus;

/* kCLErrorLocationUnknown = 0, kCLErrorDenied = 1（與 CLError 一致） */
#define LKA_ERROR_LOCATION_UNKNOWN 0
#define LKA_ERROR_DENIED           1

typedef struct {
    void *ctx;
    void (*request_always_auth)(void *ctx);
    void (*start_updating)(void *ctx);
    void (*stop_updating)(void *ctx);
} LKAOps;

typedef struct LKAEngine LKAEngine;

LKAEngine *lka_engine_create(const LKAOps *ops);
void lka_engine_destroy(LKAEngine *engine);

/* App 就緒（UIApplicationDidFinishLaunching）後才允許定位動作 */
void lka_engine_on_app_ready(LKAEngine *engine);
void lka_engine_on_auth_change(LKAEngine *engine, LKAAuthStatus status);
void lka_engine_on_location_error(LKAEngine *engine, int code);
void lka_engine_on_updates_paused(LKAEngine *engine);

bool lka_engine_is_tracking(const LKAEngine *engine);
bool lka_engine_is_dead(const LKAEngine *engine);

#endif /* LKA_ENGINE_H */
