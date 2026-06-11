#include "py/runtime.h"

// 声明外部定义的类型对象
extern const mp_obj_type_t machine_pin_type;
extern const mp_obj_type_t machine_pwm_type;
extern const mp_obj_type_t machine_timer_type; //  声明 Timer 类型
extern const mp_obj_type_t machine_uart_type; //声明 SCI 类
extern const mp_obj_type_t machine_i2c_type; //声明 IIC 类
extern const mp_obj_type_t machine_spi_type; //声明SPI

static const mp_rom_map_elem_t machine_module_globals_table[] = {
    { MP_ROM_QSTR(MP_QSTR___name__), MP_ROM_QSTR(MP_QSTR_machine) },
    { MP_ROM_QSTR(MP_QSTR_Pin),      MP_ROM_PTR(&machine_pin_type) },
    { MP_ROM_QSTR(MP_QSTR_PWM),      MP_ROM_PTR(&machine_pwm_type) }, 
    { MP_ROM_QSTR(MP_QSTR_Timer),    MP_ROM_PTR(&machine_timer_type) }, // <--  挂载 Timer 类
    { MP_ROM_QSTR(MP_QSTR_UART), MP_ROM_PTR(&machine_uart_type) }, // <-- 挂载 SCI 类
    { MP_ROM_QSTR(MP_QSTR_I2C), MP_ROM_PTR(&machine_i2c_type) }, // 挂载 IIC 类
    { MP_ROM_QSTR(MP_QSTR_SPI), MP_ROM_PTR(&machine_spi_type) }, //挂载 SPI 类
};
static MP_DEFINE_CONST_DICT(machine_module_globals, machine_module_globals_table);

const mp_obj_module_t mp_module_machine = {
    .base = { &mp_type_module },
    .globals = (mp_obj_dict_t *)&machine_module_globals,
};

// 注册 machine 模块到 MicroPython 内核
MP_REGISTER_MODULE(MP_QSTR_machine, mp_module_machine);