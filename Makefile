# stm32-tests-baremetal
#   make test        host unit tests for the pure C modules (gcc, ASan + UBSan)
#   make firmware    cross-compile every project's .c to an object (arm-none-eabi-gcc)
#   make hal         fetch the HAL/CMSIS headers into third_party/ (done by `firmware`)
#
# Objects only, no link: each project was an Eclipse "GNU MCU" project whose
# startup code, linker script and newlib glue (the template's system/ folder)
# were never committed. See docs/LEARNING.md, "What is not here".

PROJECTS := Button_to_Led Temp_Hum_Sensor Timer_Helloworld UART_IT_to_Led Uart_IT
BUILD    := build

# ---- host tests ------------------------------------------------------------
HOST_CC     ?= gcc
HOST_CFLAGS := -std=c11 -Wall -Wextra -Werror -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer

TESTS := si7021_conv timer_math debounce ringbuf
test_si7021_conv_SRC := Temp_Hum_Sensor/si7021_conv.c
test_si7021_conv_INC := -ITemp_Hum_Sensor
test_timer_math_SRC  := Timer_Helloworld/timer_math.c
test_timer_math_INC  := -ITimer_Helloworld
test_debounce_SRC    := Button_to_Led/debounce.c
test_debounce_INC    := -IButton_to_Led
test_ringbuf_SRC     := common/src/ringbuf.c
test_ringbuf_INC     := -Icommon/include

test: $(addprefix $(BUILD)/host/test_,$(TESTS))
	@set -e; for t in $^; do ./$$t; done

$(BUILD)/host/test_%: tests/test_%.c tests/check.h
	@mkdir -p $(dir $@)
	$(HOST_CC) $(HOST_CFLAGS) $(test_$*_INC) $< $(test_$*_SRC) -o $@

# ---- firmware (objects) ----------------------------------------------------
CC      := arm-none-eabi-gcc
HAL_DIR ?= third_party/Drivers
MCU     := -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard
DEFS    := -DUSE_HAL_DRIVER -DSTM32F407xx -DHSE_VALUE=8000000
INCS    := -Icommon/include \
           -I$(HAL_DIR)/STM32F4xx_HAL_Driver/Inc \
           -I$(HAL_DIR)/STM32F4xx_HAL_Driver/Inc/Legacy \
           -I$(HAL_DIR)/CMSIS/Device/ST/STM32F4xx/Include \
           -I$(HAL_DIR)/CMSIS/Include
CFLAGS  := $(MCU) $(DEFS) $(INCS) -std=gnu11 -Os -Wall -Wextra -Werror -ffunction-sections -fdata-sections

# The fetched HAL has no I2C driver: build Temp_Hum_Sensor's I2C files only if one is there.
HAVE_I2C := $(wildcard $(HAL_DIR)/STM32F4xx_HAL_Driver/Inc/stm32f4xx_hal_i2c.h)
ifneq ($(HAVE_I2C),)
  CFLAGS += -DHAVE_HAL_I2C
  SKIP :=
else
  SKIP := Temp_Hum_Sensor/main.c Temp_Hum_Sensor/si7021.c
endif

SRCS := $(filter-out $(SKIP),$(foreach p,$(PROJECTS),$(wildcard $(p)/*.c))) common/src/ringbuf.c
OBJS := $(patsubst %.c,$(BUILD)/arm/%.o,$(SRCS))

firmware: hal $(OBJS)
	@echo "compiled $(words $(OBJS)) objects for Cortex-M4"
ifneq ($(SKIP),)
	@echo "skipped (no stm32f4xx_hal_i2c.h in $(HAL_DIR)): $(SKIP)"
endif

hal:
	@[ "$(HAL_DIR)" != "third_party/Drivers" ] || ./scripts/fetch-hal.sh

$(BUILD)/arm/%.o: %.c | hal
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -I$(firstword $(subst /, ,$*)) -c $< -o $@

clean:
	rm -rf $(BUILD)

.PHONY: test firmware hal clean
