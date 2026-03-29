################################################################################
# MRS Version: 2.3.0
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Drivers/ws2812/归档/ws2812.c \
../Drivers/ws2812/归档/ws2812_driver.c \
../Drivers/ws2812/归档/ws2812_effects.c 

C_DEPS += \
./Drivers/ws2812/归档/ws2812.d \
./Drivers/ws2812/归档/ws2812_driver.d \
./Drivers/ws2812/归档/ws2812_effects.d 

OBJS += \
./Drivers/ws2812/归档/ws2812.o \
./Drivers/ws2812/归档/ws2812_driver.o \
./Drivers/ws2812/归档/ws2812_effects.o 

DIR_OBJS += \
./Drivers/ws2812/归档/*.o \

DIR_DEPS += \
./Drivers/ws2812/归档/*.d \

DIR_EXPANDS += \
./Drivers/ws2812/归档/*.234r.expand \


# Each subdirectory must supply rules for building sources it contributes
Drivers/ws2812/归档/%.o: ../Drivers/ws2812/归档/%.c
	@	riscv-none-embed-gcc -march=rv32imacxw -mabi=ilp32 -msmall-data-limit=8 -msave-restore -fmax-errors=20 -Os -fmessage-length=0 -fsigned-char -ffunction-sections -fdata-sections -fno-common -Wunused -Wuninitialized -g -I"/home/maiooo/文档/WS2812/CH32L103F8U/Debug" -I"/home/maiooo/文档/WS2812/CH32L103F8U/Core" -I"/home/maiooo/文档/WS2812/CH32L103F8U/User" -I"/home/maiooo/文档/WS2812/CH32L103F8U/Peripheral/inc" -std=gnu99 -MMD -MP -MF"$(@:%.o=%.d)" -MT"$(@)" -c -o "$@" "$<"

