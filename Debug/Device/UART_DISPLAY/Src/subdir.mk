################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (10.3-2021.10)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Device/UART_DISPLAY/Src/uart_display.c 

OBJS += \
./Device/UART_DISPLAY/Src/uart_display.o 

C_DEPS += \
./Device/UART_DISPLAY/Src/uart_display.d 


# Each subdirectory must supply rules for building sources it contributes
Device/UART_DISPLAY/Src/%.o Device/UART_DISPLAY/Src/%.su: ../Device/UART_DISPLAY/Src/%.c Device/UART_DISPLAY/Src/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m3 -std=gnu11 -g3 -DDEBUG -DARM_MATH_CM3 -DUSE_HAL_DRIVER -DSTM32F103xE -c -I"J:/NanoVNA/NanoVNA/App/Inc" -I"../Drivers/CMSIS/DSP/Include" -I../Core/Inc -I../Drivers/STM32F1xx_HAL_Driver/Inc -I../Drivers/STM32F1xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32F1xx/Include -I../Drivers/CMSIS/Include -I../Interface/Inc -I"J:/NanoVNA/NanoVNA/Device/Si5351/Inc" -I"J:/NanoVNA/NanoVNA/App" -I"J:/NanoVNA/NanoVNA/Device/LED/Inc" -I"J:/NanoVNA/NanoVNA/Device/UART_DISPLAY/Inc" -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfloat-abi=soft -mthumb -o "$@"

clean: clean-Device-2f-UART_DISPLAY-2f-Src

clean-Device-2f-UART_DISPLAY-2f-Src:
	-$(RM) ./Device/UART_DISPLAY/Src/uart_display.d ./Device/UART_DISPLAY/Src/uart_display.o ./Device/UART_DISPLAY/Src/uart_display.su

.PHONY: clean-Device-2f-UART_DISPLAY-2f-Src

