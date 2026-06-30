################################################################################
# MRS Version: 2.5.0
# Automatically-generated file. Do not edit!
################################################################################
-include ../makefile.init

RM := rm -rf

# All of the sources participating in the build are defined here
-include sources.mk
-include middleware/multi_button/subdir.mk
-include middleware/fsm/subdir.mk
-include driver/ws2812/subdir.mk
-include driver/tim/subdir.mk
-include driver/pwr/subdir.mk
-include driver/led/subdir.mk
-include driver/key/subdir.mk
-include driver/charg/subdir.mk
-include driver/adc/subdir.mk
-include bsp/subdir.mk
-include app/system/subdir.mk
-include app/power/subdir.mk
-include app/led_display/subdir.mk
-include app/key/subdir.mk
-include app/charging/subdir.mk
-include User/subdir.mk
-include Startup/subdir.mk
-include Peripheral/src/subdir.mk
-include Debug/subdir.mk
-include Core/subdir.mk
-include subdir.mk
-include objects.mk

ifneq ($(MAKECMDGOALS),clean)
ifneq ($(strip $(S_DEPS)),)
-include $(S_DEPS)
endif
ifneq ($(strip $(S_UPPER_DEPS)),)
-include $(S_UPPER_DEPS)
endif
ifneq ($(strip $(ASM_DEPS)),)
-include $(ASM_DEPS)
endif
ifneq ($(strip $(ASM_UPPER_DEPS)),)
-include $(ASM_UPPER_DEPS)
endif
ifneq ($(strip $(C_DEPS)),)
-include $(C_DEPS)
endif
endif

-include ../makefile.defs

# Add inputs and outputs from these tool invocations to the build variables 
SECONDARY_FLASH += \
CH32L103F8U.hex \

SECONDARY_LIST += \
CH32L103F8U.lst \

SECONDARY_SIZE += \
CH32L103F8U.siz \


# All Target
all: 
	$(MAKE) --no-print-directory main-build 

main-build: CH32L103F8U.elf secondary-outputs

# Tool invocations
CH32L103F8U.elf: $(OBJS) $(USER_OBJS_ESCAPE)
	@	riscv-none-embed-gcc -march=rv32imacxw -mabi=ilp32 -msmall-data-limit=8 -msave-restore -fmax-errors=20 -O0 -fmessage-length=0 -fsigned-char -ffunction-sections -fdata-sections -fno-common -Wunused -Wuninitialized -g -T "c:\Users\Mai\Desktop\CH32L103F8U\Ld\Link.ld" -nostartfiles -Xlinker --gc-sections -Wl,-Map,"CH32L103F8U.map" --specs=nano.specs --specs=nosys.specs -o "CH32L103F8U.elf" $(OBJS) $(LIBS)
CH32L103F8U.hex: CH32L103F8U.elf
	@	riscv-none-embed-objcopy -O ihex "CH32L103F8U.elf" "CH32L103F8U.hex"
CH32L103F8U.lst: CH32L103F8U.elf
	@	riscv-none-embed-objdump --all-headers --demangle --disassemble -M xw "CH32L103F8U.elf" > "CH32L103F8U.lst"
CH32L103F8U.siz: CH32L103F8U.elf
	riscv-none-embed-size --format=berkeley "CH32L103F8U.elf"

# Other Targets
clean:
	-$(RM) $(DIR_OBJS) $(SECONDARY_FLASH)$(SECONDARY_LIST)$(SECONDARY_SIZE) CH32L103F8U.elf
	-$(RM) $(DIR_EXPANDS) $(CALLGRAPH_DOT)
	-$(RM) $(DIR_DEPS)
secondary-outputs: $(SECONDARY_FLASH) $(SECONDARY_LIST) $(SECONDARY_SIZE)

.PHONY: all clean dependents

-include ../makefile.targets