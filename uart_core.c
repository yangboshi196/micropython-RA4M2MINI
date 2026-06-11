#include <unistd.h>
#include "py/mpconfig.h"
#include "hal_data.h"
#include "py/runtime.h" // 必须包含，用于触发 KeyboardInterrupt

extern volatile uint32_t g_tick_count;

// --- 串口接收与发送的全局标志位 (引入 1024 字节环形缓冲区) ---
#define RX_BUF_SIZE 1024
volatile uint8_t rx_buf[RX_BUF_SIZE];
volatile uint16_t rx_head = 0; // 中断写入指针
volatile uint16_t rx_tail = 0; // MPY 读取指针
volatile bool g_tx_done = true;

// mp_uint_t mp_hal_ticks_ms(void) {
//     return (mp_uint_t)g_tick_count;
// }

// void mp_hal_delay_ms(mp_uint_t ms) {
//     uint32_t start = g_tick_count;
//     // 智能非阻塞延时：一边等时间，一边处理用户的 Ctrl+C 信号
//     while (g_tick_count - start < ms) {
//         #ifdef MICROPY_EVENT_POLL_HOOK
//         MICROPY_EVENT_POLL_HOOK
//         #endif
//     }
// }

// --- FSP 串口中断回调函数 ---
void user_uart9_callback(uart_callback_args_t *p_args) {
    // 捕获到：接收到单个字符事件
    if (p_args->event == UART_EVENT_RX_CHAR) {
        uint8_t data = (uint8_t)p_args->data;
        
        // 拦截 Ctrl+C 
        if (data == 3) {
            mp_sched_keyboard_interrupt(); 
        }
        
        // 存入环形缓冲区，代替原来的 g_rx_char = data;
        uint16_t next_head = (rx_head + 1) % RX_BUF_SIZE;
        if (next_head != rx_tail) { 
            rx_buf[rx_head] = data;
            rx_head = next_head;
        }
    }
    // 捕获到：发送完成事件
    else if (p_args->event == UART_EVENT_TX_COMPLETE) {
        g_tx_done = true;
    }
}

// --- MicroPython 底层接口：接收单个字符  ---
int mp_hal_stdin_rx_chr(void) {
    // 死等，直到缓冲区里有数据 (头指针 != 尾指针)
    while (rx_head == rx_tail) {
        #ifdef MICROPY_EVENT_POLL_HOOK
        MICROPY_EVENT_POLL_HOOK
        #endif
    }
    
    // 从缓冲区取出一个字符，并移动读取指针
    uint8_t c = rx_buf[rx_tail];
    rx_tail = (rx_tail + 1) % RX_BUF_SIZE;
    return c;
}

// --- MicroPython 底层接口：发送字符串  ---
void mp_hal_stdout_tx_strn(const char *str, mp_uint_t len) {
    for (mp_uint_t i = 0; i < len; i++) {
        g_tx_done = false;
        // 使用 RA4M2 的串口 API 逐字节发送
        R_SCI_UART_Write(&g_uart9_ctrl, (uint8_t *)&str[i], 1);
        while (!g_tx_done) {
            #ifdef MICROPY_EVENT_POLL_HOOK
            MICROPY_EVENT_POLL_HOOK
            #endif
        }
    }
}