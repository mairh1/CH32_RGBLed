################################################################################
# MRS Version: 2.4.0
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Drivers/ws2812/ws2812.c \
../Drivers/ws2812/ws2812_effects.c \
../Drivers/ws2812/ws2812_effects_config.c \
../Drivers/ws2812/ws2812_hal.c 

C_DEPS += \
./Drivers/ws2812/ws2812.d \
./Drivers/ws2812/ws2812_effects.d \
./Drivers/ws2812/ws2812_effects_config.d \
./Drivers/ws2812/ws2812_hal.d 

OBJS += \
./Drivers/ws2812/ws2812.o \
./Drivers/ws2812/ws2812_effects.o \
./Drivers/ws2812/ws2812_effects_config.o \
./Drivers/ws2812/ws2812_hal.o 

DIR_OBJS += \
./Drivers/ws2812/*.o \

DIR_DEPS += \
./Drivers/ws2812/*.d \

DIR_EXPANDS += \
./Drivers/ws2812/*.234r.expand \


# Each subdirectory must supply rules for building sources it contributes
Drivers/ws2812/%.o: ../Drivers/ws2812/%.c
	@	riscv-none-embed-gcc -march=rv32imacxw -mabi=ilp32 -msmall-data-limit=8 -msave-restore -fmax-errors=20 -O0 -fmessage-length=0 -fsigned-char -ffunction-sections -fdata-sections -fno-common -Wunused -Wuninitialized -g -I"e:/program/WS2812/CH32L103F8U/Debug" -I"e:/program/WS2812/CH32L103F8U/Core" -I"e:/program/WS2812/CH32L103F8U/User" -I"e:/program/WS2812/CH32L103F8U/Peripheral/inc" -I"e:/program/WS2812/CH32L103F8U/Drivers/key" -I"e:/program/WS2812/CH32L103F8U/Drivers/tim" -I"e:/program/WS2812/CH32L103F8U/Drivers/ws2812" -I"e:/program/WS2812/CH32L103F8U/Middleware/fsm" -I"e:/program/WS2812/CH32L103F8U/Middleware/multi_button" -I"e:/program/WS2812/CH32L103F8U/Drivers/adc" -I"e:/program/WS2812/CH32L103F8U/Drivers/led" -I"e:/program/WS2812/CH32L103F8U/Drivers/pwr" -I"e:/program/WS2812/CH32L103F8U/Middleware/Sort" -I"e:/program/WS2812/CH32L103F8U/Drivers/charg" -std=gnu11 -MMD -MP -MF"$(@:%.o=%.d)" -MT"$(@)" -c -o "$@" "$<"

