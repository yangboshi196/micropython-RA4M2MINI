#include "py/runtime.h"
#include "py/ringbuf.h"
#include "hal_data.h"

// 接收缓冲区定义
#define UART4_RX_BUF_SIZE 256
static uint8_t uart4_rx_buf_data[UART4_RX_BUF_SIZE];
static ringbuf_t uart4_rx_ringbuf;
// 【新增】：发送完成标志位 (必须加 volatile，防止被编译器过度优化)
volatile bool uart4_tx_done = false;

typedef struct _machine_uart_obj_t {
    mp_obj_base_t base;
    const uart_instance_t *p_uart;
} machine_uart_obj_t;

extern const uart_instance_t g_uart4;
const mp_obj_type_t machine_uart_type;

// 硬件中断回调函数
void user_uart4_callback(uart_callback_args_t *p_args) {
    if (p_args->event == UART_EVENT_RX_CHAR) {
        // 直接使用 ringbuf_put
        ringbuf_put(&uart4_rx_ringbuf, (uint8_t)p_args->data);
    }
    else if (p_args->event == UART_EVENT_TX_COMPLETE) {
        // 【新增】：接收到发送完成的硬件中断，将标志位置为 true
        uart4_tx_done = true;
    }
}

// 1. UART 构造函数
static mp_obj_t machine_uart_make_new(const mp_obj_type_t *type, size_t n_args, size_t n_kw, const mp_obj_t *args) {
    mp_arg_check_num(n_args, n_kw, 1, 1, false);
    
    // 修复 ringbuf_init 问题：手动初始化结构体成员
    uart4_rx_ringbuf.buf = uart4_rx_buf_data;
    uart4_rx_ringbuf.size = UART4_RX_BUF_SIZE;
    uart4_rx_ringbuf.iget = 0;
    uart4_rx_ringbuf.iput = 0;

    machine_uart_obj_t *self = mp_obj_malloc(machine_uart_obj_t, &machine_uart_type);
    self->p_uart = &g_uart4;

    fsp_err_t err = R_SCI_UART_Open(self->p_uart->p_ctrl, self->p_uart->p_cfg);
    if (err != FSP_SUCCESS && err != FSP_ERR_ALREADY_OPEN) {
        mp_raise_msg(&mp_type_RuntimeError, MP_ERROR_TEXT("UART Open Failed"));
    }

    return MP_OBJ_FROM_PTR(self);
}

// 2. 发送函数：write(buf)
static mp_obj_t machine_uart_write(mp_obj_t self_in, mp_obj_t buf_in) {
    machine_uart_obj_t *self = MP_OBJ_TO_PTR(self_in);
    mp_buffer_info_t bufinfo;
    mp_get_buffer_raise(buf_in, &bufinfo, MP_BUFFER_READ);

    // 每次发送前，把标志位清零
    uart4_tx_done = false;
    
    // 调用底层硬件发送
    R_SCI_UART_Write(self->p_uart->p_ctrl, bufinfo.buf, bufinfo.len);
    
    // 死等中断回调里的标志位变 true
    while (!uart4_tx_done) {
        // 挂起等待，这才是真正的异步转同步的安全做法
    }

    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_2(machine_uart_write_obj, machine_uart_write);

// 3. 读取函数：read(n)
static mp_obj_t machine_uart_read(mp_obj_t self_in, mp_obj_t n_in) {
    int n = mp_obj_get_int(n_in);
    vstr_t vstr;
    vstr_init_len(&vstr, n);
    
    for (int i = 0; i < n; i++) {
        int c = ringbuf_get(&uart4_rx_ringbuf);
        if (c == -1) {
            vstr.len = i;
            break;
        }
        vstr.buf[i] = c;
    }
    return mp_obj_new_bytes((const byte *)vstr.buf, vstr.len);
}
static MP_DEFINE_CONST_FUN_OBJ_2(machine_uart_read_obj, machine_uart_read);

// 4. 注册字典与类型定义
static const mp_rom_map_elem_t machine_uart_locals_dict_table[] = {
    { MP_ROM_QSTR(MP_QSTR_write), MP_ROM_PTR(&machine_uart_write_obj) },
    { MP_ROM_QSTR(MP_QSTR_read), MP_ROM_PTR(&machine_uart_read_obj) },
};
static MP_DEFINE_CONST_DICT(machine_uart_locals_dict, machine_uart_locals_dict_table);

MP_DEFINE_CONST_OBJ_TYPE(
    machine_uart_type,
    MP_QSTR_UART,
    MP_TYPE_FLAG_NONE,
    make_new, machine_uart_make_new,
    locals_dict, &machine_uart_locals_dict
);