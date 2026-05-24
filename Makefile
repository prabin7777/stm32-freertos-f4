TARGET    = freertos-f4
BUILD_DIR = build

CC      = arm-none-eabi-gcc
AS      = arm-none-eabi-gcc -x assembler-with-cpp
LD      = arm-none-eabi-gcc
OBJCOPY = arm-none-eabi-objcopy
SIZE    = arm-none-eabi-size

MCU = -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard

DEFS = -DSTM32F401xE

INC = \
  -ICore/Inc \
  -IFreeRTOS/include \
  -IFreeRTOS/portable/GCC/ARM_CM4F \
  -ICMSIS/Include \
  -ICMSIS/Device/ST/STM32F4xx/Include

C_SRCS = \
  Core/Src/main.c \
  Core/Src/system_stm32f4xx.c \
  Core/Src/stm32f4xx_it.c \
  FreeRTOS/tasks.c \
  FreeRTOS/queue.c \
  FreeRTOS/list.c \
  FreeRTOS/timers.c \
  FreeRTOS/event_groups.c \
  FreeRTOS/stream_buffer.c \
  FreeRTOS/portable/GCC/ARM_CM4F/port.c \
  FreeRTOS/portable/MemMang/heap_4.c

AS_SRCS = Startup/startup_stm32f401xe.s

CFLAGS = $(MCU) $(DEFS) $(INC) \
  -O0 -g3 -Wall -Wextra \
  -ffunction-sections -fdata-sections \
  -std=gnu11 \
  -specs=nano.specs

ASFLAGS = $(MCU) -g3

LDSCRIPT = STM32F401RETx_FLASH.ld
LDFLAGS  = $(MCU) -T$(LDSCRIPT) \
  -Wl,--gc-sections \
  -Wl,-Map=$(BUILD_DIR)/$(TARGET).map \
  -Wl,--print-memory-usage \
  -Wl,--no-warn-rwx-segments \
  -specs=nano.specs \
  -specs=nosys.specs \
  -lc -lm

OBJS  = $(addprefix $(BUILD_DIR)/,$(C_SRCS:.c=.o))
OBJS += $(addprefix $(BUILD_DIR)/,$(AS_SRCS:.s=.o))

.PHONY: all clean flash debug

all: $(BUILD_DIR)/$(TARGET).elf $(BUILD_DIR)/$(TARGET).bin

$(BUILD_DIR)/$(TARGET).elf: $(OBJS)
	@mkdir -p $(@D)
	$(LD) $(OBJS) $(LDFLAGS) -o $@
	$(SIZE) $@

$(BUILD_DIR)/%.o: %.c
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/%.o: %.s
	@mkdir -p $(@D)
	$(AS) $(ASFLAGS) -c $< -o $@

$(BUILD_DIR)/$(TARGET).bin: $(BUILD_DIR)/$(TARGET).elf
	$(OBJCOPY) -O binary $< $@

flash: $(BUILD_DIR)/$(TARGET).bin
	openocd -f openocd.cfg \
	  -c "program $(BUILD_DIR)/$(TARGET).bin 0x08000000 verify reset exit"

# Launch OpenOCD + attach GDB-MI
debug:
	arm-none-eabi-gdb -q \
	  --interpreter=mi2 \
	  -ex "target extended-remote :3333" \
	  $(BUILD_DIR)/$(TARGET).elf

clean:
	rm -rf $(BUILD_DIR)
