################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (10.3-2021.10)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Interface/Src/i2s.c \
../Interface/Src/iic.c \
../Interface/Src/uart.c 

OBJS += \
./Interface/Src/i2s.o \
./Interface/Src/iic.o \
./Interface/Src/uart.o 

C_DEPS += \
./Interface/Src/i2s.d \
./Interface/Src/iic.d \
./Interface/Src/uart.d 


# Each subdirectory must supply rules for building sources it contributes
Interface/Src/%.o Interface/Src/%.su: ../Interface/Src/%.c Interface/Src/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m3 -std=gnu11 -g3 -DDEBUG -DARM_MATH_CM3 -DUSE_HAL_DRIVER -DSTM32F103xE -c -I"J:/NanoVNA/NanoVNA/App/Inc" -I"../Drivers/CMSIS/DSP/Include" -I../Core/Inc -I../Drivers/STM32F1xx_HAL_Driver/Inc -I../Drivers/STM32F1xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32F1xx/Include -I../Drivers/CMSIS/Include -I../Interface/Inc -I"J:/NanoVNA/NanoVNA/Device/Si5351/Inc" -I"J:/NanoVNA/NanoVNA/App" -I"J:/NanoVNA/NanoVNA/Device/LED/Inc" -I"J:/NanoVNA/NanoVNA/Device/UART_DISPLAY" -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfloat-abi=soft -mthumb -o "$@"

clean: clean-Interface-2f-Src

clean-Interface-2f-Src:
	-$(RM) ./Interface/Src/i2s.d ./Interface/Src/i2s.o ./Interface/Src/i2s.su ./Interface/Src/iic.d ./Interface/Src/iic.o ./Interface/Src/iic.su ./Interface/Src/uart.d ./Interface/Src/uart.o ./Interface/Src/uart.su

.PHONY: clean-Interface-2f-Src

