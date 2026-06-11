#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "hal_data.h" 
#include "py/builtin.h"
#include "py/compile.h"
#include "py/runtime.h"
#include "py/repl.h"
#include "py/gc.h"
#include "shared/runtime/pyexec.h"
#include "py/stackctrl.h" 
#include "py/mperrno.h"
#include "py/mphal.h"

// 定义 MicroPython 的 GC 堆大小
static char heap[MICROPY_HEAP_SIZE];

/// ==========================================
// 硬件抽象层 (HAL) 时间接口
// 桥接硬件 SysTick 和 MicroPython 解释器
// ==========================================
volatile uint32_t g_tick_count = 0;

mp_uint_t mp_hal_ticks_ms(void) {            // <--- 改成了 mp_uint_t
    return g_tick_count;
}

void mp_hal_delay_ms(mp_uint_t ms) {         // <--- 改成了 mp_uint_t
    uint32_t start = g_tick_count;
    while (g_tick_count - start < ms) {
        // WFI (Wait For Interrupt): 挂起 CPU 直到下一次中断（即 1ms 后的 SysTick）到来
        // 这样写不仅精准，还能大幅降低延时期间的 CPU 功耗
        __asm__ volatile ("wfi"); 
    }
}

int main(int argc, char **argv) {
    // 1. 瑞萨 FSP 底层硬件初始化
    R_BSP_GroupIrqWrite(BSP_GRP_IRQ_MPU_STACK, NULL);
    
    // 标记栈顶，防止 GC 误删局部变量
    mp_stack_set_top(&argc);
    
    // 先开启 IOPORT，才能让引脚配置真正生效
    R_IOPORT_Open(&g_ioport_ctrl, g_ioport.p_cfg);
    // 开启我们配置的 SCI9 串口
    R_SCI_UART_Open(&g_uart9_ctrl, &g_uart9_cfg); 
    
    // 配置 SysTick 每 1ms 产生一次中断
    SysTick_Config(SystemCoreClock / 1000);
    // 设置 SysTick 为最高中断优先级 (0)
    NVIC_SetPriority(SysTick_IRQn, 0);

    // 2. 实验：系统启动成功后，先点亮 LED 示意
    R_IOPORT_PinWrite(&g_ioport_ctrl, BSP_IO_PORT_01_PIN_11, BSP_IO_LEVEL_HIGH);

    // 3. MicroPython 运行时初始化
    gc_init(heap, heap + sizeof(heap));
    mp_init();

    // 4. 进入交互式 REPL 模式
    pyexec_friendly_repl();

    // 5. 虚拟机退出清理
    mp_deinit();
    return 0;
}

// --- MicroPython 核心回调函数 ---

// 垃圾回收 root 指针收集
void gc_collect(void) {
    void *dummy;
    gc_collect_start();
    gc_collect_root(&dummy, ((mp_uint_t)MP_STATE_THREAD(stack_top) - (mp_uint_t)&dummy) / sizeof(mp_uint_t));
    gc_collect_end();
}

/* SysTick 中断处理函数：每 1ms 自动触发一次 */
void SysTick_Handler(void) {
    g_tick_count++;
}

// 必须实现：异常处理占位
void nlr_jump_fail(void *val) { 
    (void)val;
    while (1); 
}

// 必须实现：致命错误占位
void MP_NORETURN __fatal_error(const char *msg) { 
    (void)msg;
    while (1); 
}

mp_lexer_t *mp_lexer_new_from_file(qstr filename) {
    (void)filename;
    mp_raise_OSError(MP_ENOENT);
    return NULL;
}

mp_import_stat_t mp_import_stat(const char *path) {
    (void)path;
    return MP_IMPORT_STAT_NO_EXIST;
}