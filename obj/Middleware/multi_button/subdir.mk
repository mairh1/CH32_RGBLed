################################################################################
# MRS Version: 2.4.0
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Middleware/multi_button/multi_button.c 

C_DEPS += \
./Middleware/multi_button/multi_button.d 

OBJS += \
./Middleware/multi_button/multi_button.o 

DIR_OBJS += \
./Middleware/multi_button/*.o \

DIR_DEPS += \
./Middleware/multi_button/*.d \

DIR_EXPANDS += \
./Middleware/multi_button/*.234r.expand \


# Each subdirectory must supply rules for building sources it contributes
Middleware/multi_button/%.o: ../Middleware/multi_button/%.c
	@	riscv-none-embed-gcc -march=rv32imacxw -mabi=ilp32 -msmall-data-limit=8 -msave-restore -fmax-errors=20 -O0 -fmessage-length=0 -fsigned-char -ffunction-sections -fdata-sections -fno-common -Wunused -Wuninitialized -g -I"e:/program/WS2812/CH32L103F8U/Debug" -I"e:/program/WS2812/CH32L103F8U/Core" -I"e:/program/WS2812/CH32L103F8U/User" -I"e:/program/WS2812/CH32L103F8U/Peripheral/inc" -I"e:/program/WS2812/CH32L103F8U/Drivers/key" -I"e:/program/WS2812/CH32L103F8U/Drivers/tim" -I"e:/program/WS2812/CH32L103F8U/Drivers/ws2812" -I"e:/program/WS2812/CH32L103F8U/Middleware/fsm" -I"e:/program/WS2812/CH32L103F8U/Middleware/multi_button" -I"e:/program/WS2812/CH32L103F8U/Drivers/adc" -I"e:/program/WS2812/CH32L103F8U/Drivers/led" -I"e:/program/WS2812/CH32L103F8U/Drivers/pwr" -I"e:/program/WS2812/CH32L103F8U/Middleware/Sort" -I"e:/program/WS2812/CH32L103F8U/Drivers/charg" -std=gnu11 -MMD -MP -MF"$(@:%.o=%.d)" -MT"$(@)" -c -o "$@" "$<"

