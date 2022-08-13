################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (10.3-2021.10)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Device/Si5351/Src/register_config.c \
../Device/Si5351/Src/si5351.c 

OBJS += \
./Device/Si5351/Src/register_config.o \
./Device/Si5351/Src/si5351.o 

C_DEPS += \
./Device/Si5351/Src/register_config.d \
./Device/Si5351/Src/si5351.d 


# Each subdirectory must supply rules for building sources it contributes
Device/Si5351/Src/%.o Device/Si5351/Src/%.su: ../Device/Si5351/Src/%.c Device/Si5351/Src/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m3 -std=gnu11 -g3 -DDEBUG -DARM_MATH_CM3 -DUSE_HAL_DRIVER -DSTM32F103xE -c -I"J:/NanoVNA/NanoVNA/App/Inc" -I"../Drivers/CMSIS/DSP/Include" -I../Core/Inc -I../Drivers/STM32F1xx_HAL_Driver/Inc -I../Drivers/STM32F1xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32F1xx/Include -I../Drivers/CMSIS/Include -I../Interface/Inc -I"J:/NanoVNA/NanoVNA/Device/Si5351/Inc" -I"J:/NanoVNA/NanoVNA/App" -I"J:/NanoVNA/NanoVNA/Device/LED/Inc" -I"J:/NanoVNA/NanoVNA/Device/UART_DISPLAY" -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfloat-abi=soft -mthumb -o "$@"

clean: clean-Device-2f-Si5351-2f-Src

clean-Device-2f-Si5351-2f-Src:
	-$(RM) ./Device/Si5351/Src/register_config.d ./Device/Si5351/Src/register_config.o ./Device/Si5351/Src/register_config.su ./Device/Si5351/Src/si5351.d ./Device/Si5351/Src/si5351.o ./Device/Si5351/Src/si5351.su

.PHONY: clean-Device-2f-Si5351-2f-Src

