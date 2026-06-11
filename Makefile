include ../../py/mkenv.mk

# 1. 核心配置：锁定 RA4M2 架构
CROSS = 1
BOARD = RA4M2_MINI
QSTR_DEFS = qstrdefsport.h
include $(TOP)/py/py.mk

# 2. 编译器定义
CROSS_COMPILE = /c/msys64/usr/gcc-arm-none-eabi-10-2020-q4-major/bin/arm-none-eabi-
CC = $(CROSS_COMPILE)gcc
CPP = $(CROSS_COMPILE)gcc -E
AS = $(CROSS_COMPILE)as
LD = $(CROSS_COMPILE)ld
OBJCOPY = $(CROSS_COMPILE)objcopy
SIZE = $(CROSS_COMPILE)size

# 3. 瑞萨 FSP 库路径
FSP_DIR = ../../lib/RA4M2_MINI

# 4. 头文件搜索路径
INC += -I.
INC += -I$(TOP)
INC += -I$(BUILD)
INC += -I$(FSP_DIR)/ra/fsp/inc
INC += -I$(FSP_DIR)/ra/fsp/inc/api
INC += -I$(FSP_DIR)/ra/fsp/inc/instances
INC += -I$(FSP_DIR)/ra_gen
INC += -I$(FSP_DIR)/ra_cfg
INC += -I$(FSP_DIR)/ra_cfg/fsp_cfg/bsp
INC += -I$(FSP_DIR)/ra_cfg/fsp_cfg
INC += -I$(FSP_DIR)/ra/arm/CMSIS_6/CMSIS/Core/Include
INC += -I$(FSP_DIR)/ra/fsp/src/bsp/cmsis/Device/RENESAS/Include

# 5. 编译器标志 (RA4M2 对应 Cortex-M33)
CFLAGS_CORTEX_M = -mthumb \
                  -mcpu=cortex-m33 \
                  -mfloat-abi=hard \
                  -mfpu=fpv5-sp-d16 \
                  -fdata-sections \
                  -ffunction-sections

CFLAGS += $(INC) -Wall -Werror -std=c99 $(CFLAGS_CORTEX_M) $(COPT)

# 6. 链接器标志
LDFLAGS += -mthumb \
           $(CFLAGS_CORTEX_M) \
           -T $(FSP_DIR)/fsp.ld \
           -L $(FSP_DIR) \
           -Wl,-Map=$@.map,--cref \
           -Wl,--gc-sections \
           -nostartfiles \
           --specs=nosys.specs

ifeq ($(DEBUG), 1)
CFLAGS += -O0 -g
else
CFLAGS += -Os -DNDEBUG
endif

# 7. 源文件列表 (MicroPython 移植层)
SRC_C = \
    main.c \
    uart_core.c \
    machine_pin.c \
    machine_pwm.c \
    machine_timer.c \
    machine_uart.c \
    machine_i2c.c \
    machine_spi.c \
    modmachine.c \
    modtime.c \
    shared/libc/printf.c \
    shared/readline/readline.c \
    shared/libc/string0.c \
    shared/runtime/pyexec.c \
    shared/runtime/stdout_helpers.c

# =========================================================
# 8. 瑞萨 FSP 底层库抓取 (包含 GPT, IIC, SPI, DTC 等驱动)
# =========================================================
FSP_SRC_C_ALL = $(wildcard $(FSP_DIR)/ra_gen/*.c) \
                $(wildcard $(FSP_DIR)/ra/fsp/src/bsp/mcu/all/*.c) \
                $(wildcard $(FSP_DIR)/ra/fsp/src/bsp/mcu/ra4m2/*.c) \
                $(wildcard $(FSP_DIR)/ra/fsp/src/bsp/cmsis/Device/RENESAS/Source/*.c) \
                $(wildcard $(FSP_DIR)/ra/fsp/src/r_sci_uart/*.c) \
                $(wildcard $(FSP_DIR)/ra/fsp/src/r_ioport/*.c) \
                $(wildcard $(FSP_DIR)/ra/fsp/src/r_gpt/*.c) \
                $(wildcard $(FSP_DIR)/ra/fsp/src/r_iic_master/*.c) \
                $(wildcard $(FSP_DIR)/ra/fsp/src/r_sci_spi/*.c) \
                $(wildcard $(FSP_DIR)/ra/fsp/src/r_dtc/*.c)

# 排除 FSP 生成的 main.c，使用 MicroPython 的 main.c
FSP_SRC_C = $(filter-out %/main.c, $(FSP_SRC_C_ALL))

SRC_C += $(FSP_SRC_C)

SRC_QSTR += shared/readline/readline.c shared/runtime/pyexec.c
SRC_QSTR += machine_pin.c modmachine.c modtime.c machine_pwm.c machine_timer.c machine_uart.c machine_i2c.c machine_spi.c

# 9. 对象文件定义
OBJ += $(PY_CORE_O)
OBJ += $(addprefix $(BUILD)/, $(SRC_C:.c=.o))

# 10. 构建目标
all: $(BUILD)/firmware.elf $(BUILD)/firmware.bin $(BUILD)/firmware.hex

$(BUILD)/firmware.elf: $(OBJ)
	@echo "LINK $@"
	$(Q)$(CC) $(LDFLAGS) -o $@ $^ $(LIBS)
	$(Q)$(SIZE) $@

$(BUILD)/firmware.hex: $(BUILD)/firmware.elf
	@echo "OBJCOPY $@"
	$(Q)$(OBJCOPY) -O ihex $^ $@

$(BUILD)/firmware.bin: $(BUILD)/firmware.elf
	@echo "OBJCOPY $@"
	$(Q)$(OBJCOPY) -O binary $^ $@

clean:
	rm -rf $(BUILD)

include $(TOP)/py/mkrules.mk