################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (10.3-2021.10)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../App/Src/cmd.c \
../App/Src/meter.c \
../App/Src/meter_calibrate_value.c \
../App/Src/ui.c 

OBJS += \
./App/Src/cmd.o \
./App/Src/meter.o \
./App/Src/meter_calibrate_value.o \
./App/Src/ui.o 

C_DEPS += \
./App/Src/cmd.d \
./App/Src/meter.d \
./App/Src/meter_calibrate_value.d \
./App/Src/ui.d 


# Each subdirectory must supply rules for building sources it contributes
App/Src/%.o App/Src/%.su: ../App/Src/%.c App/Src/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m3 -std=gnu11 -g3 -DDEBUG -DARM_MATH_CM3 -DUSE_HAL_DRIVER -DSTM32F103xE -c -I"J:/NanoVNA/NanoVNA/App/Inc" -I"../Drivers/CMSIS/DSP/Include" -I../Core/Inc -I../Drivers/STM32F1xx_HAL_Driver/Inc -I../Drivers/STM32F1xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32F1xx/Include -I../Drivers/CMSIS/Include -I../Interface/Inc -I"J:/NanoVNA/NanoVNA/Device/Si5351/Inc" -I"J:/NanoVNA/NanoVNA/App" -I"J:/NanoVNA/NanoVNA/Device/LED/Inc" -I"J:/NanoVNA/NanoVNA/Device/UART_DISPLAY/Inc" -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfloat-abi=soft -mthumb -o "$@"

clean: clean-App-2f-Src

clean-App-2f-Src:
	-$(RM) ./App/Src/cmd.d ./App/Src/cmd.o ./App/Src/cmd.su ./App/Src/meter.d ./App/Src/meter.o ./App/Src/meter.su ./App/Src/meter_calibrate_value.d ./App/Src/meter_calibrate_value.o ./App/Src/meter_calibrate_value.su ./App/Src/ui.d ./App/Src/ui.o ./App/Src/ui.su

.PHONY: clean-App-2f-Src

