# Makefile for kacchiOS (32-bit x86 MinGW/PE objects converted to ELF)
CC = gcc
LD = ld
AS = as
OBJCOPY = objcopy

CFLAGS = -m32 -ffreestanding -O2 -Wall -Wextra \
         -nostdinc -fno-builtin -fno-stack-protector \
         -fno-leading-underscore -fno-pic -fno-pie -I. \
         -mno-sse -mno-sse2 -mno-mmx -msoft-float
ASFLAGS = --32
LDFLAGS = -m i386pe --image-base 0

# QEMU executable used by `make run`. On Windows, fall back to the common
# winget/official installer location when QEMU is not on PATH. Override with
#   mingw32-make run QEMU="path/to/qemu-system-i386.exe"
ifeq ($(OS),Windows_NT)
QEMU_LOCAL := $(wildcard C:/Program\ Files/QEMU/qemu-system-i386.exe)
QEMU ?= $(if $(QEMU_LOCAL),$(QEMU_LOCAL),qemu-system-i386)
else
QEMU ?= qemu-system-i386
endif

OBJS = boot.o kernel.o serial.o string.o memory.o stack.o process.o scheduler.o \
       context.o interrupt.o interrupt_stubs.o timer.o shell.o tests.o

all: kernel.elf

kernel.elf: $(OBJS) link.ld
	$(LD) $(LDFLAGS) -T link.ld -o kernel.pe $(OBJS)
	$(OBJCOPY) -O elf32-i386 kernel.pe $@

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

%.o: %.S
	$(AS) $(ASFLAGS) $< -o $@

context.o: context.S
	$(CC) -m32 -fno-pic -fno-pie -c context.S -o context.o

run: kernel.elf
	"$(QEMU)" -kernel kernel.elf -m 64M -serial stdio -display none

clean:
	rm -f *.o kernel.pe kernel.elf

.PHONY: all run clean
