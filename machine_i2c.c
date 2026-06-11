#include "py/runtime.h"
#include "py/mperrno.h"
#include "py/mphal.h"
#include "hal_data.h"

// 发送完成标志位 (加 volatile 防优化)
volatile bool i2c0_tx_done = false;

typedef struct _machine_i2c_obj_t {
    mp_obj_base_t base;
    const i2c_master_instance_t *p_i2c;
} machine_i2c_obj_t;

// 引用 e2studio 里生成的实例
extern const i2c_master_instance_t g_i2c0;
const mp_obj_type_t machine_i2c_type;

// 【核心】：硬件中断回调函数
void user_i2c0_callback(i2c_master_callback_args_t *p_args) {
    // OLED 屏幕主要用写操作，抓取 TX 完成事件即可
    if (p_args->event == I2C_MASTER_EVENT_TX_COMPLETE) {
        i2c0_tx_done = true;
    }
}

// 1. I2C 构造函数
static mp_obj_t machine_i2c_make_new(const mp_obj_type_t *type, size_t n_args, size_t n_kw, const mp_obj_t *args) {
    mp_arg_check_num(n_args, n_kw, 1, 1, false);

    machine_i2c_obj_t *self = mp_obj_malloc(machine_i2c_obj_t, &machine_i2c_type);
    self->p_i2c = &g_i2c0;

    // 打开 I2C 硬件外设
    fsp_err_t err = R_IIC_MASTER_Open(self->p_i2c->p_ctrl, self->p_i2c->p_cfg);
    if (err != FSP_SUCCESS && err != FSP_ERR_ALREADY_OPEN) {
        mp_raise_msg(&mp_type_RuntimeError, MP_ERROR_TEXT("I2C Open Failed"));
    }

    return MP_OBJ_FROM_PTR(self);
}

// 2. 发送函数：writeto(addr, buf)
static mp_obj_t machine_i2c_writeto(mp_obj_t self_in, mp_obj_t addr_in, mp_obj_t buf_in) {
    machine_i2c_obj_t *self = MP_OBJ_TO_PTR(self_in);
    
    // 获取 Python 传进来的从机地址 (OLED 通常是 0x3C)
    uint16_t addr = mp_obj_get_int(addr_in);
    
    // 解析要发送的字节流
    mp_buffer_info_t bufinfo;
    mp_get_buffer_raise(buf_in, &bufinfo, MP_BUFFER_READ);

    // 【关键】：每次发送前动态设置从机地址
    R_IIC_MASTER_SlaveAddressSet(self->p_i2c->p_ctrl, addr, I2C_MASTER_ADDR_MODE_7BIT);

    // 清除标志位，触发硬件发送
    i2c0_tx_done = false;
    R_IIC_MASTER_Write(self->p_i2c->p_ctrl, bufinfo.buf, bufinfo.len, false);
    
    // 死等硬件中断把标志位拉高
    while (!i2c0_tx_done) {
        // 挂起等待
    }

    // 返回成功发送的字节数
    return mp_obj_new_int(bufinfo.len);
}
static MP_DEFINE_CONST_FUN_OBJ_3(machine_i2c_writeto_obj, machine_i2c_writeto);

// 3. 注册字典与类型
static const mp_rom_map_elem_t machine_i2c_locals_dict_table[] = {
    { MP_ROM_QSTR(MP_QSTR_writeto), MP_ROM_PTR(&machine_i2c_writeto_obj) },
};
static MP_DEFINE_CONST_DICT(machine_i2c_locals_dict, machine_i2c_locals_dict_table);

MP_DEFINE_CONST_OBJ_TYPE(
    machine_i2c_type,
    MP_QSTR_I2C,
    MP_TYPE_FLAG_NONE,
    make_new, machine_i2c_make_new,
    locals_dict, &machine_i2c_locals_dict
);