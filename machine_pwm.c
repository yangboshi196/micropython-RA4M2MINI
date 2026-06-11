#include "py/runtime.h"
#include "py/mphal.h"
#include "hal_data.h"
#include <stdio.h>

// 外部引用 FSP 自动生成的 GPT 句柄，变更为 g_timer1
extern const timer_instance_t g_timer1;

typedef struct _machine_pwm_obj_t {
    mp_obj_base_t base;
    const timer_instance_t *p_timer;
    uint32_t current_period; // <--- 【新增】：我们自己手动缓存真实周期
} machine_pwm_obj_t;

// 提前声明类型对象
const mp_obj_type_t machine_pwm_type;

// --- 内部辅助函数：获取当前 PCLKD 频率 (96MHz) ---
static uint32_t get_gpt_clock_freq(void) {
    return 96000000; 
}

// 1. PWM 构造函数
static mp_obj_t machine_pwm_make_new(const mp_obj_type_t *type, size_t n_args, size_t n_kw, const mp_obj_t *args) {
    mp_arg_check_num(n_args, n_kw, 1, 1, false);

    machine_pwm_obj_t *self = mp_obj_malloc(machine_pwm_obj_t, &machine_pwm_type);
    // 指向 g_timer1 实例，从而调用 g_timer1_ctrl 和 g_timer1_cfg
    self->p_timer = &g_timer1;

    // 打开并启动 GPT
    fsp_err_t err = R_GPT_Open(self->p_timer->p_ctrl, self->p_timer->p_cfg);
    if (err != FSP_SUCCESS && err != FSP_ERR_ALREADY_OPEN) {
        mp_raise_msg(&mp_type_RuntimeError, MP_ERROR_TEXT("GPT Open Failed"));
    }
    R_GPT_Start(self->p_timer->p_ctrl);

    // 【新增】：记录芯片初始化时的默认周期
    self->current_period = self->p_timer->p_cfg->period_counts;

    return MP_OBJ_FROM_PTR(self);
}

// 2. duty() 函数
static mp_obj_t machine_pwm_duty(size_t n_args, const mp_obj_t *args) {
    machine_pwm_obj_t *self = MP_OBJ_TO_PTR(args[0]);

    if (n_args == 1) {
        return MP_OBJ_NEW_SMALL_INT(0);
    }

    uint32_t duty_0_1023 = mp_obj_get_int(args[1]);
    if (duty_0_1023 > 1024) duty_0_1023 = 1024;
    
    // 用 self->current_period
    uint32_t duty_cycles = (uint32_t)(((uint64_t)duty_0_1023 * self->current_period) >> 10);
    
    // 依然可以保留这句打印看看结果：
    //printf("Python Duty: %lu, Real Period: %lu, HW Output: %lu\n", duty_0_1023, self->current_period, duty_cycles);

    R_GPT_DutyCycleSet(self->p_timer->p_ctrl, duty_cycles, GPT_IO_PIN_GTIOCA);
    
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(machine_pwm_duty_obj, 1, 2, machine_pwm_duty);

// 3. freq() 函数
static mp_obj_t machine_pwm_freq(size_t n_args, const mp_obj_t *args) {
    machine_pwm_obj_t *self = MP_OBJ_TO_PTR(args[0]);
    uint32_t pclkd = get_gpt_clock_freq();

    if (n_args == 1) {
        timer_info_t info;
        R_GPT_InfoGet(self->p_timer->p_ctrl, &info);
        return MP_OBJ_NEW_SMALL_INT(pclkd / info.period_counts);
    }

    uint32_t freq = mp_obj_get_int(args[1]);
    if (freq == 0) mp_raise_ValueError(MP_ERROR_TEXT("Freq must > 0"));

    uint32_t new_period = pclkd / freq;
    R_GPT_PeriodSet(self->p_timer->p_ctrl, new_period);

    // 【新增】：同步更新我们自己的缓存
    self->current_period = new_period;

    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(machine_pwm_freq_obj, 1, 2, machine_pwm_freq);

// 4. deinit() 函数
static mp_obj_t machine_pwm_deinit(mp_obj_t self_in) {
    machine_pwm_obj_t *self = MP_OBJ_TO_PTR(self_in);
    R_GPT_Stop(self->p_timer->p_ctrl);
    R_GPT_Close(self->p_timer->p_ctrl);
    return mp_const_none;
}
// 【修正点】：这里必须用 DEFINE，而不是 DECLARE
static MP_DEFINE_CONST_FUN_OBJ_1(machine_pwm_deinit_obj, machine_pwm_deinit);

// 5. 注册字典
static const mp_rom_map_elem_t machine_pwm_locals_dict_table[] = {
    { MP_ROM_QSTR(MP_QSTR_duty), MP_ROM_PTR(&machine_pwm_duty_obj) },
    { MP_ROM_QSTR(MP_QSTR_freq), MP_ROM_PTR(&machine_pwm_freq_obj) },
    { MP_ROM_QSTR(MP_QSTR_deinit), MP_ROM_PTR(&machine_pwm_deinit_obj) },
};
static MP_DEFINE_CONST_DICT(machine_pwm_locals_dict, machine_pwm_locals_dict_table);

// 6. 【核心修正】：使用新版 MicroPython 的标准对象定义宏
MP_DEFINE_CONST_OBJ_TYPE(
    machine_pwm_type,
    MP_QSTR_PWM,
    MP_TYPE_FLAG_NONE, 
    make_new, machine_pwm_make_new,
    locals_dict, &machine_pwm_locals_dict
);