CC      = arm-none-eabi-gcc
OBJCOPY = arm-none-eabi-objcopy
SIZE    = arm-none-eabi-size

CFLAGS  = -mcpu=cortex-m3 -mthumb -O1 -g3 -Wall -Wextra -ffreestanding -nostdlib -Irtos -Imcal -Idrivers
LDFLAGS = -T linker.ld -nostdlib -Wl,--gc-sections

BUILD_DIR = build
TARGET    = $(BUILD_DIR)/firmware

ASMS = startup.s rtos/rtos_port.s
SRCS = main.c \
       rtos/rtos_kernel.c \
       mcal/usart_reg.c \
       mcal/i2c_reg.c \
       mcal/spi_dma_reg.c \
       mcal/pwr_iwdg_reg.c \
       drivers/ili9341.c \
       drivers/sensors_rtos.c \
       drivers/gateway_proto.c

all: $(TARGET).bin

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(TARGET).elf: $(SRCS) $(ASMS) linker.ld | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(LDFLAGS) $(ASMS) $(SRCS) -o $@
	$(SIZE) $@

$(TARGET).bin: $(TARGET).elf
	$(OBJCOPY) -O binary $< $@

flash: $(TARGET).elf
	openocd -f interface/stlink.cfg -c "set CPUTAPID 0x2ba01477" -f target/stm32f1x.cfg -c "program $< verify reset exit"

read:
	python3 read_rtos.py

clean:
	rm -rf $(BUILD_DIR)
