CC=arm-none-eabi-gcc
CFLAGS=-mcpu=cortex-m4 -mthumb
CPPFLAGS=-DSTM32F401xE \
         -Ivendor/STM32F4/Include \
         -Ivendor/Core/Include

LINKER_FILE=linker_script.ld
LDFLAGS=-T $(LINKER_FILE) --specs=nano.specs

all: blink.elf

blink.elf: main.o startup.o system_stm32f4xx.o usart.o syscalls.o
	$(CC) $(CFLAGS) $(CPPFLAGS) $(LDFLAGS) $^ -o blink.elf

main.o: main.c
	$(CC) $(CFLAGS) $(CPPFLAGS) main.c -c

startup.o: startup.c
	$(CC) $(CFLAGS) $(CPPFLAGS) startup.c -c

usart.o: usart.c
	$(CC) $(CFLAGS) $(CPPFLAGS) usart.c -c

syscalls.o: syscalls.c
	$(CC) $(CFLAGS) $(CPPFLAGS) syscalls.c -c

system_stm32f4xx.o: vendor/STM32F4/Source/Templates/system_stm32f4xx.c
	$(CC) $(CFLAGS) $(CPPFLAGS) vendor/STM32F4/Source/Templates/system_stm32f4xx.c -c

.PHONY: clean flash

clean:
	rm -f *.o *.elf

PROGRAMMER=openocd
PROGRAMMER_FLAGS=-f interface/stlink.cfg -f target/stm32f4x.cfg

flash: blink.elf
	$(PROGRAMMER) $(PROGRAMMER_FLAGS) -c "program blink.elf verify reset exit"