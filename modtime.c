#include "py/runtime.h"
#include "py/mphal.h"

// 1. 现有的延时函数
static mp_obj_t time_sleep_ms(mp_obj_t ms_in) {
    mp_hal_delay_ms(mp_obj_get_int(ms_in));
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_1(time_sleep_ms_obj, time_sleep_ms);

// ==========================================
// 2. 新增：获取系统启动后的毫秒数
// ==========================================
static mp_obj_t time_ticks_ms(void) {
    // 依赖底层的 mp_hal_ticks_ms() 函数
    return mp_obj_new_int(mp_hal_ticks_ms());
}
static MP_DEFINE_CONST_FUN_OBJ_0(time_ticks_ms_obj, time_ticks_ms);

// ==========================================
// 3. 新增：计算时间差 (极其重要，处理了定时器溢出环绕)
// ==========================================
static mp_obj_t time_ticks_diff(mp_obj_t end_in, mp_obj_t start_in) {
    mp_uint_t end = mp_obj_get_int(end_in);
    mp_uint_t start = mp_obj_get_int(start_in);
    
    // 强制转换为有符号整数计算，这是 MicroPython 官方处理 32位计数器溢出的标准操作
    return mp_obj_new_int((mp_int_t)(end - start));
}
static MP_DEFINE_CONST_FUN_OBJ_2(time_ticks_diff_obj, time_ticks_diff);

// ==========================================
// 4. 新增：时间相加 (用于设置未来超时时间点)
// ==========================================
static mp_obj_t time_ticks_add(mp_obj_t ticks_in, mp_obj_t delta_in) {
    mp_uint_t ticks = mp_obj_get_int(ticks_in);
    mp_uint_t delta = mp_obj_get_int(delta_in);
    return mp_obj_new_int((mp_uint_t)(ticks + delta));
}
static MP_DEFINE_CONST_FUN_OBJ_2(time_ticks_add_obj, time_ticks_add);

// ==========================================
// 注册模块字典
// ==========================================
static const mp_rom_map_elem_t time_module_globals_table[] = {
    { MP_ROM_QSTR(MP_QSTR___name__),   MP_ROM_QSTR(MP_QSTR_time) },
    { MP_ROM_QSTR(MP_QSTR_sleep_ms),   MP_ROM_PTR(&time_sleep_ms_obj) },
    { MP_ROM_QSTR(MP_QSTR_ticks_ms),   MP_ROM_PTR(&time_ticks_ms_obj) },
    { MP_ROM_QSTR(MP_QSTR_ticks_diff), MP_ROM_PTR(&time_ticks_diff_obj) },
    { MP_ROM_QSTR(MP_QSTR_ticks_add),  MP_ROM_PTR(&time_ticks_add_obj) },
};
static MP_DEFINE_CONST_DICT(time_module_globals, time_module_globals_table);

const mp_obj_module_t mp_module_time = {
    .base = { &mp_type_module },
    .globals = (mp_obj_dict_t *)&time_module_globals,
};

MP_REGISTER_MODULE(MP_QSTR_time, mp_module_time);