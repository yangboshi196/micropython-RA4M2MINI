#include "py/runtime.h"
#include "py/mphal.h"
#include "hal_data.h"

// 定义 MicroPython Timer 对象结构体
typedef struct _machine_timer_obj_t {
    mp_obj_base_t base;
    uint8_t timer_id;
    mp_obj_t callback; // 存储 Python 层的回调函数
} machine_timer_obj_t;

// 全局指针：用于硬件 ISR 回调时寻址 Python 对象
static machine_timer_obj_t *active_timer_obj = NULL;

// ====================================================================
// 【核心对接】：e2studio 配置的硬件中断回调函数
// 匹配你的名字：user_timer0_callback
// ====================================================================
void user_timer0_callback(timer_callback_args_t *p_args) {
    // 确保是周期结束事件触发的中断
    if (p_args->event == TIMER_EVENT_CYCLE_END) {
        if (active_timer_obj != NULL && active_timer_obj->callback != mp_const_none) {
            // 【极其重要】：将 Python 回调推入虚拟机调度器队列，防止 ISR 冲毁内存堆
            mp_sched_schedule(active_timer_obj->callback, MP_OBJ_FROM_PTR(active_timer_obj));
        }
    }
}

// Timer.init(period, mode, callback)
static mp_obj_t machine_timer_init(size_t n_args, const mp_obj_t *args, mp_map_t *kw_args) {
    machine_timer_obj_t *self = MP_OBJ_TO_PTR(args[0]);
    
    // 解析参数：1=period_ms, 2=mode(这里预留), 3=callback
    uint32_t period_ms = mp_obj_get_int(args[1]);
    self->callback = args[3];
    active_timer_obj = self; 

    // 1. 初始化定时器 (调用瑞萨 FSP API，匹配 g_timer0)
    R_GPT_Open(&g_timer0_ctrl, &g_timer0_cfg);

    // 2. 动态计算周期计数 (自适应 e2studio 里的 PCLKD 时钟频率)
    timer_info_t info;
    R_GPT_InfoGet(&g_timer0_ctrl, &info);
    uint32_t counts_per_ms = info.clock_frequency / 1000;
    uint32_t period_counts = period_ms * counts_per_ms;

    // 3. 设置周期并启动
    R_GPT_PeriodSet(&g_timer0_ctrl, period_counts);
    R_GPT_Start(&g_timer0_ctrl);

    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_KW(machine_timer_init_obj, 4, machine_timer_init);

// Timer.deinit() - 停止并关闭定时器
static mp_obj_t machine_timer_deinit(mp_obj_t self_in) {
    R_GPT_Stop(&g_timer0_ctrl);
    R_GPT_Close(&g_timer0_ctrl);
    active_timer_obj = NULL;
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_1(machine_timer_deinit_obj, machine_timer_deinit);

// 构造函数：tim = Timer(3) // 传入 channel: 3
static mp_obj_t machine_timer_make_new(const mp_obj_type_t *type, size_t n_args, size_t n_kw, const mp_obj_t *args) {
    mp_arg_check_num(n_args, n_kw, 1, 1, false);
    machine_timer_obj_t *self = m_new_obj(machine_timer_obj_t);
    self->base.type = type;
    self->timer_id = mp_obj_get_int(args[0]);
    self->callback = mp_const_none;
    return MP_OBJ_FROM_PTR(self);
}

// 绑定类方法
static const mp_rom_map_elem_t machine_timer_locals_dict_table[] = {
    { MP_ROM_QSTR(MP_QSTR_init), MP_ROM_PTR(&machine_timer_init_obj) },
    { MP_ROM_QSTR(MP_QSTR_deinit), MP_ROM_PTR(&machine_timer_deinit_obj) },
    { MP_ROM_QSTR(MP_QSTR_PERIODIC), MP_ROM_INT(1) }, 
};
static MP_DEFINE_CONST_DICT(machine_timer_locals_dict, machine_timer_locals_dict_table);

// 注册 Timer 类型
MP_DEFINE_CONST_OBJ_TYPE(
    machine_timer_type,
    MP_QSTR_Timer,
    MP_TYPE_FLAG_NONE,
    make_new, machine_timer_make_new,
    locals_dict, &machine_timer_locals_dict
);