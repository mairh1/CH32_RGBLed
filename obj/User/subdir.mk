################################################################################
# MRS Version: 2.5.0
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../User/ch32l103_it.c \
../User/main.c \
../User/system_ch32l103.c 

C_DEPS += \
./User/ch32l103_it.d \
./User/main.d \
./User/system_ch32l103.d 

OBJS += \
./User/ch32l103_it.o \
./User/main.o \
./User/system_ch32l103.o 

DIR_OBJS += \
./User/*.o \

DIR_DEPS += \
./User/*.d \

DIR_EXPANDS += \
./User/*.234r.expand \


# Each subdirectory must supply rules for building sources it contributes
User/%.o: ../User/%.c
	@	riscv-none-embed-gcc -march=rv32imacxw -mabi=ilp32 -msmall-data-limit=8 -msave-restore -fmax-errors=20 -O0 -fmessage-length=0 -fsigned-char -ffunction-sections -fdata-sections -fno-common -Wunused -Wuninitialized -g -I"c:/Users/Mai/Desktop/CH32L103F8U/Debug" -I"c:/Users/Mai/Desktop/CH32L103F8U/Core" -I"c:/Users/Mai/Desktop/CH32L103F8U/User" -I"c:/Users/Mai/Desktop/CH32L103F8U/Peripheral/inc" -I"c:/Users/Mai/Desktop/CH32L103F8U/config" -I"c:/Users/Mai/Desktop/CH32L103F8U/bsp" -I"c:/Users/Mai/Desktop/CH32L103F8U/app" -I"c:/Users/Mai/Desktop/CH32L103F8U/driver/adc" -I"c:/Users/Mai/Desktop/CH32L103F8U/driver/key" -I"c:/Users/Mai/Desktop/CH32L103F8U/driver/led" -I"c:/Users/Mai/Desktop/CH32L103F8U/driver/charg" -I"c:/Users/Mai/Desktop/CH32L103F8U/driver/pwr" -I"c:/Users/Mai/Desktop/CH32L103F8U/driver/tim" -I"c:/Users/Mai/Desktop/CH32L103F8U/driver/ws2812" -I"c:/Users/Mai/Desktop/CH32L103F8U/Middleware/fsm" -I"c:/Users/Mai/Desktop/CH32L103F8U/Middleware/multi_button" -I"c:/Users/Mai/Desktop/CH32L103F8U/app/charging" -I"c:/Users/Mai/Desktop/CH32L103F8U/app/key" -I"c:/Users/Mai/Desktop/CH32L103F8U/app/led_display" -I"c:/Users/Mai/Desktop/CH32L103F8U/app/power" -I"c:/Users/Mai/Desktop/CH32L103F8U/app/system" -std=gnu11 -MMD -MP -MF"$(@:%.o=%.d)" -MT"$(@)" -c -o "$@" "$<"

