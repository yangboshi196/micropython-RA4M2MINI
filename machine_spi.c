#include "py/runtime.h"
#include "py/mperrno.h"
#include "py/mphal.h"
#include "hal_data.h"

// 1. 升级版状态标志：0=忙碌等待，1=成功，-1=硬件报错
volatile int spi0_status = 0;

typedef struct _machine_spi_obj_t {
    mp_obj_base_t base;
    const spi_instance_t *p_spi;
} machine_spi_obj_t;

extern const spi_instance_t g_spi0;
const mp_obj_type_t machine_spi_type;

// 2. 全面捕获的硬件中断回调函数
void user_spi0_callback(spi_callback_args_t *p_args) {
    if (p_args->event == SPI_EVENT_TRANSFER_COMPLETE) {
        spi0_status = 1;  // 完美传输完成
    } else {
        spi0_status = -1; // 捕获到错误事件 (如溢出、模式错误)
    }
}

// 3. SPI 构造函数
static mp_obj_t machine_spi_make_new(const mp_obj_type_t *type, size_t n_args, size_t n_kw, const mp_obj_t *args) {
    machine_spi_obj_t *self = mp_obj_malloc(machine_spi_obj_t, &machine_spi_type);
    self->p_spi = &g_spi0;

    fsp_err_t err = self->p_spi->p_api->open(self->p_spi->p_ctrl, self->p_spi->p_cfg);
    if (err != FSP_SUCCESS && err != FSP_ERR_ALREADY_OPEN) {
        mp_raise_msg(&mp_type_RuntimeError, MP_ERROR_TEXT("SPI Open Failed"));
    }

    return MP_OBJ_FROM_PTR(self);
}

// 4. 防弹版 exchange 方法 (硬件定时器超时版)
static mp_obj_t machine_spi_exchange(mp_obj_t self_in, mp_obj_t write_buf_in) {
    machine_spi_obj_t *self = MP_OBJ_TO_PTR(self_in);

    // 解析发送缓冲区
    mp_buffer_info_t write_bufinfo;
    mp_get_buffer_raise(write_buf_in, &write_bufinfo, MP_BUFFER_READ);

    uint8_t *rx_buf = m_new(uint8_t, write_bufinfo.len);

    spi0_status = 0; 
    fsp_err_t err = self->p_spi->p_api->writeRead(
        self->p_spi->p_ctrl, 
        write_bufinfo.buf, 
        rx_buf, 
        write_bufinfo.len, 
        SPI_BIT_WIDTH_8_BITS
    );
    
    if (err != FSP_SUCCESS) {
        m_del(uint8_t, rx_buf, write_bufinfo.len);
        mp_raise_msg(&mp_type_RuntimeError, MP_ERROR_TEXT("SPI writeRead API Failed"));
    }

    // 【终极修复】：使用 MicroPython 底层硬件时钟获取毫秒数
    uint32_t start_time = mp_hal_ticks_ms();
    
    // 循环条件：状态为 0 (忙碌) 且 时间差小于 1000 毫秒 (1秒绝对超时)
    while (spi0_status == 0) {
        if (mp_hal_ticks_ms() - start_time > 1000) {
            break; // 硬件时间超过1秒，强制突围！
        }
    }

    // 分析跳出循环的原因
    if (spi0_status == 0) {
        // 状态依然是 0，说明是超时强行 break 出来的
        m_del(uint8_t, rx_buf, write_bufinfo.len);
        mp_raise_msg(&mp_type_RuntimeError, MP_ERROR_TEXT("SPI Timeout: 中断被屏蔽！请确认 e2studio 中断等级已设为 Priority 4"));
    } else if (spi0_status < 0) {
        // 硬件报错中断
        m_del(uint8_t, rx_buf, write_bufinfo.len);
        mp_raise_msg(&mp_type_RuntimeError, MP_ERROR_TEXT("SPI Error: 硬件触发了溢出或模式错误"));
    }

    // 完美到达这里，说明 spi0_status == 1，打包返回数据
    mp_obj_t ret = mp_obj_new_bytes(rx_buf, write_bufinfo.len);
    m_del(uint8_t, rx_buf, write_bufinfo.len);

    return ret;
}
static MP_DEFINE_CONST_FUN_OBJ_2(machine_spi_exchange_obj, machine_spi_exchange);

// 5. 注册字典与类型
static const mp_rom_map_elem_t machine_spi_locals_dict_table[] = {
    // 将我们定制的 exchange 暴露给 Python
    { MP_ROM_QSTR(MP_QSTR_exchange), MP_ROM_PTR(&machine_spi_exchange_obj) },
};
static MP_DEFINE_CONST_DICT(machine_spi_locals_dict, machine_spi_locals_dict_table);

MP_DEFINE_CONST_OBJ_TYPE(
    machine_spi_type,
    MP_QSTR_SPI,
    MP_TYPE_FLAG_NONE,
    make_new, machine_spi_make_new,
    locals_dict, &machine_spi_locals_dict
);