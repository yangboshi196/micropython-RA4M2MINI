# MicroPython Port for Renesas RA4M2 (RA4M2_MINI)

基于 Renesas RA4M2 (R7FA4M2AD3CFL) 微控制器的 MicroPython 移植，目标板为 RA4M2_MINI。

## 硬件平台

| 项目 | 说明 |
|------|------|
| MCU | R7FA4M2AD3CFL (ARM Cortex-M33, 96MHz) |
| FPU | 硬件浮点 (FPv5-SP-D16) |
| Flash | 512KB |
| RAM | 64KB (MicroPython 堆分配 32KB) |
| BSP 库 | Renesas FSP (Flexible Software Package) |

## 已实现的外设驱动

### machine.Pin — GPIO

支持引脚读写，字符串格式解析引脚名（如 `"P11"`、`"PA3"`）。

```python
from machine import Pin

led = Pin("P11", Pin.OUT)   # P1_11 配置为输出
led.value(1)                 # 点亮
led.value(0)                 # 熄灭

btn = Pin("P00", Pin.IN)    # P0_00 配置为输入
print(btn.value())           # 读取电平
```

### machine.PWM — 脉宽调制

基于 GPT (General Purpose Timer) 硬件定时器，支持调节频率和占空比。

```python
from machine import PWM

pwm = PWM(1)           # 使用 GPT 通道
pwm.freq(1000)         # 设置频率 1kHz
pwm.duty(512)          # 占空比 50% (0-1023)
pwm.deinit()           # 停止输出
```

### machine.I2C — I2C 总线

支持主机模式写操作，适用于 OLED 显示屏等 I2C 从设备。

```python
from machine import I2C

i2c = I2C(0)                              # 初始化 I2C0
i2c.writeto(0x3C, b'\x00\xAF')           # 向地址 0x3C 发送数据
```

### machine.SPI — SPI 总线

支持全双工读写，内置 1 秒超时保护和硬件错误检测。

```python
from machine import SPI

spi = SPI(0)                              # 初始化 SPI0
rx_data = spi.exchange(b'\x9F\x00\x00')  # 发送并接收数据
```

### machine.UART — 串口

基于 SCI (Serial Communications Interface)，收发均使用中断驱动 + 环形缓冲区。

```python
from machine import UART

uart = UART(4)                # 初始化 UART4
uart.write(b'Hello')         # 发送数据
data = uart.read(10)          # 读取最多 10 字节
```

### machine.Timer — 硬件定时器

支持周期性回调，回调通过 MicroPython 调度器安全执行（不在中断上下文中直接运行）。

```python
from machine import Timer

def callback(t):
    print("tick")

tim = Timer(3)
tim.init(period=1000, mode=Timer.PERIODIC, callback=callback)
tim.deinit()
```

### time — 时间模块

```python
import time

time.sleep_ms(500)                         # 延时 500ms
start = time.ticks_ms()                    # 获取当前毫秒计数
elapsed = time.ticks_diff(time.ticks_ms(), start)  # 计算时间差
```

## REPL 交互

通过 UART9 (115200 baud) 提供 MicroPython REPL，支持 Ctrl+C 中断。

## 编译环境

- **工具链**: `arm-none-eabi-gcc` (10-2020-q4-major)
- **依赖**: MicroPython 源码树、Renesas FSP 库
- **操作系统**: Windows (MSYS2)

## 编译方法

```bash
cd ports/RA4M2_minimal
make CROSS=1
```

编译产物位于 `build/` 目录：

| 文件 | 用途 |
|------|------|
| `firmware.elf` | ELF 格式固件（调试用） |
| `firmware.bin` | 二进制固件 |
| `firmware.hex` | Intel HEX 格式（烧录用） |

## 项目结构

```
RA4M2_minimal/
├── Makefile            # 构建配置
├── main.c              # 入口：硬件初始化 + MicroPython 启动
├── mpconfigport.h      # MicroPython 移植层配置
├── mphalport.h         # HAL 抽象层头文件
├── uart_core.c         # UART9 REPL 收发（环形缓冲区 + Ctrl+C 支持）
├── modmachine.c        # machine 模块注册（Pin/PWM/I2C/SPI/UART/Timer）
├── modtime.c           # time 模块（sleep_ms/ticks_ms/ticks_diff/ticks_add）
├── machine_pin.c       # GPIO 驱动
├── machine_pwm.c       # PWM 驱动（GPT 定时器）
├── machine_i2c.c       # I2C 驱动
├── machine_spi.c       # SPI 驱动
├── machine_uart.c      # UART 驱动（SCI）
├── machine_timer.c     # 硬件定时器驱动（GPT）
└── qstrdefsport.h      # QSTR 定义
```

## 许可证

本项目基于 MicroPython 移植层代码，遵循 MIT 许可证。
