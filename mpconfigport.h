#ifndef INCLUDED_MPCONFIGPORT_H
#define INCLUDED_MPCONFIGPORT_H

#include <stdint.h>

#define MICROPY_CONFIG_ROM_LEVEL (MICROPY_CONFIG_ROM_LEVEL_MINIMUM)
#define MICROPY_FLOAT_IMPL (MICROPY_FLOAT_IMPL_FLOAT)
#define MICROPY_ENABLE_COMPILER     (1)
#define MICROPY_ENABLE_GC           (1)
#define MICROPY_HELPER_REPL         (1)
#define MICROPY_ENABLE_SOURCE_LINE  (1)
#define MICROPY_PY_BUILTINS_FLOAT   (1)

// ==========================================
// 【关键修复】：开启调度器以支持 Ctrl+C 中断！
#define MICROPY_ENABLE_SCHEDULER    (1)
#define MICROPY_KBD_EXCEPTION       (1)
// ==========================================

#define MICROPY_HEAP_SIZE           (32768)
#define MICROPY_HW_BOARD_NAME       "RA4M2_MINI"
#define MICROPY_HW_MCU_NAME         "R7FA4M2AD3CFL"

#define MICROPY_MIN_USE_CORTEX_CPU (1)
#define MICROPY_MIN_USE_STM32_MCU  (0)
// 【模块配置】：开启外设驱动模块
// ==========================================
#define MICROPY_PY_MACHINE                  (1)
#define MICROPY_PY_MACHINE_PIN              (1)
#define MICROPY_PY_TIME                     (1) // 稍后点灯闪烁需要用到时间模块

typedef intptr_t mp_int_t;
typedef uintptr_t mp_uint_t;
typedef long mp_off_t;

#include <alloca.h>

#define MP_STATE_PORT MP_STATE_VM
// ==========================================
// 配置事件轮询钩子，让系统不卡死
#define MICROPY_EVENT_POLL_HOOK \
    do { \
        mp_handle_pending(1); \
    } while (0);
// ==========================================

#endif // INCLUDED_MPCONFIGPORT_H