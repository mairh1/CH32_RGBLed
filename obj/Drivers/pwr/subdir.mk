################################################################################
# MRS Version: 2.4.0
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Drivers/pwr/charg.c \
../Drivers/pwr/pwr.c 

C_DEPS += \
./Drivers/pwr/charg.d \
./Drivers/pwr/pwr.d 

OBJS += \
./Drivers/pwr/charg.o \
./Drivers/pwr/pwr.o 

DIR_OBJS += \
./Drivers/pwr/*.o \

DIR_DEPS += \
./Drivers/pwr/*.d \

DIR_EXPANDS += \
./Drivers/pwr/*.234r.expand \


# Each subdirectory must supply rules for building sources it contributes
Drivers/pwr/%.o: ../Drivers/pwr/%.c
	@	riscv-none-embed-gcc -march=rv32imacxw -mabi=ilp32 -msmall-data-limit=8 -msave-restore -fmax-errors=20 -O0 -fmessage-length=0 -fsigned-char -ffunction-sections -fdata-sections -fno-common -Wunused -Wuninitialized -g -I"e:/program/WS2812/CH32L103F8U/Debug" -I"e:/program/WS2812/CH32L103F8U/Core" -I"e:/program/WS2812/CH32L103F8U/User" -I"e:/program/WS2812/CH32L103F8U/Peripheral/inc" -I"e:/program/WS2812/CH32L103F8U/Drivers/key" -I"e:/program/WS2812/CH32L103F8U/Drivers/tim" -I"e:/program/WS2812/CH32L103F8U/Drivers/ws2812" -I"e:/program/WS2812/CH32L103F8U/Middleware/fsm" -I"e:/program/WS2812/CH32L103F8U/Middleware/multi_button" -I"e:/program/WS2812/CH32L103F8U/Drivers/adc" -I"e:/program/WS2812/CH32L103F8U/Drivers/led" -I"e:/program/WS2812/CH32L103F8U/Drivers/pwr" -I"e:/program/WS2812/CH32L103F8U/Middleware/Sort" -std=gnu11 -MMD -MP -MF"$(@:%.o=%.d)" -MT"$(@)" -c -o "$@" "$<"

