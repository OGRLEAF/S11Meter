################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (10.3-2021.10)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Device/LED/Src/led.c 

OBJS += \
./Device/LED/Src/led.o 

C_DEPS += \
./Device/LED/Src/led.d 


# Each subdirectory must supply rules for building sources it contributes
Device/LED/Src/%.o Device/LED/Src/%.su: ../Device/LED/Src/%.c Device/LED/Src/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m3 -std=gnu11 -g3 -DDEBUG -DARM_MATH_CM3 -DUSE_HAL_DRIVER -DSTM32F103xE -c -I"J:/NanoVNA/NanoVNA/App/Inc" -I"../Drivers/CMSIS/DSP/Include" -I../Core/Inc -I../Drivers/STM32F1xx_HAL_Driver/Inc -I../Drivers/STM32F1xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32F1xx/Include -I../Drivers/CMSIS/Include -I../Interface/Inc -I"J:/NanoVNA/NanoVNA/Device/Si5351/Inc" -I"J:/NanoVNA/NanoVNA/App" -I"J:/NanoVNA/NanoVNA/Device/LED/Inc" -I"J:/NanoVNA/NanoVNA/Device/UART_DISPLAY" -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfloat-abi=soft -mthumb -o "$@"

clean: clean-Device-2f-LED-2f-Src

clean-Device-2f-LED-2f-Src:
	-$(RM) ./Device/LED/Src/led.d ./Device/LED/Src/led.o ./Device/LED/Src/led.su

.PHONY: clean-Device-2f-LED-2f-Src

