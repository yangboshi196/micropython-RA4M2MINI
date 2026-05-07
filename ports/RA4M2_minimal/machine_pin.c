#include "py/runtime.h"
#include "py/mphal.h"
#include "hal_data.h"

typedef struct _machine_pin_obj_t {
    mp_obj_base_t base;
    bsp_io_port_pin_t pin_id; 
} machine_pin_obj_t;

static bsp_io_port_pin_t parse_pin_name(const char *str) {
    if (str[0] == 'P' || str[0] == 'p') {
        int port = 0;
        int i = 1;
        if (str[i] >= 'A' && str[i] <= 'K') {
            port = str[i] - 'A' + 10;
            i++;
        } else if (str[i] >= 'a' && str[i] <= 'k') {
            port = str[i] - 'a' + 10;
            i++;
        } else if (str[i] >= '0' && str[i] <= '9') {
            port = str[i] - '0';
            i++;
        } else { return 0; }

        int pin = 0;
        while (str[i] != '\0') {
            if (str[i] >= '0' && str[i] <= '9') {
                pin = pin * 10 + (str[i] - '0');
            }
            i++;
        }
        return (bsp_io_port_pin_t)((port << 8) | pin);
    }
    return 0; 
}

static mp_obj_t machine_pin_make_new(const mp_obj_type_t *type, size_t n_args, size_t n_kw, const mp_obj_t *args) {
    mp_arg_check_num(n_args, n_kw, 1, 2, false);
    machine_pin_obj_t *self = m_new_obj(machine_pin_obj_t);
    self->base.type = type;
    const char *pin_name = mp_obj_str_get_str(args[0]);
    self->pin_id = parse_pin_name(pin_name);
    uint32_t dir = 0; 
    if (n_args > 1) { dir = mp_obj_get_int(args[1]); }

    // RA 系列通用的引脚配置宏
    uint32_t fsp_cfg = (dir == 1) ? IOPORT_CFG_PORT_DIRECTION_OUTPUT : IOPORT_CFG_PORT_DIRECTION_INPUT;
    R_IOPORT_PinCfg(&g_ioport_ctrl, self->pin_id, fsp_cfg);
    return MP_OBJ_FROM_PTR(self);
}

static mp_obj_t machine_pin_value(size_t n_args, const mp_obj_t *args) {
    machine_pin_obj_t *self = MP_OBJ_TO_PTR(args[0]);
    if (n_args == 1) {
        bsp_io_level_t level;
        R_IOPORT_PinRead(&g_ioport_ctrl, self->pin_id, &level);
        return MP_OBJ_NEW_SMALL_INT(level);
    } else {
        int val = mp_obj_get_int(args[1]);
        R_IOPORT_PinWrite(&g_ioport_ctrl, self->pin_id, val ? BSP_IO_LEVEL_HIGH : BSP_IO_LEVEL_LOW);
        return mp_const_none;
    }
}
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(machine_pin_value_obj, 1, 2, machine_pin_value);

static const mp_rom_map_elem_t machine_pin_locals_dict_table[] = {
    { MP_ROM_QSTR(MP_QSTR_value), MP_ROM_PTR(&machine_pin_value_obj) },
    { MP_ROM_QSTR(MP_QSTR_IN), MP_ROM_INT(0) },
    { MP_ROM_QSTR(MP_QSTR_OUT), MP_ROM_INT(1) },
};
static MP_DEFINE_CONST_DICT(machine_pin_locals_dict, machine_pin_locals_dict_table);

MP_DEFINE_CONST_OBJ_TYPE(
    machine_pin_type,
    MP_QSTR_Pin,
    MP_TYPE_FLAG_NONE,
    make_new, machine_pin_make_new,
    locals_dict, &machine_pin_locals_dict
);