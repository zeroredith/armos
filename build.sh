#!/bin/bash

# Compiler ARM64
CROSS_COMPILE="aarch64-linux-gnu"
CFLAGS="-ffreestanding -nostdlib -nostartfiles -Wall -Wextra"
LDFLAGS="-nostdlib"

# Crear carpeta de salida
mkdir -p build

# Compilar ensamblador
$CROSS_COMPILE-as -o build/boot.o src/boot.S

# Compilar C
$CROSS_COMPILE-gcc $CFLAGS -c -o build/kernel.o src/kernel.c

# Enlazar - IMPORTANTE: Sin -Tnone, usar un script de linker simple
$CROSS_COMPILE-ld $LDFLAGS \
    --entry=_start \
    -Ttext=0x40000000 \
    -o build/kernel.elf \
    build/boot.o build/kernel.o

# Extraer imagen binaria
$CROSS_COMPILE-objcopy -O binary build/kernel.elf build/kernel.bin

# Verificar que se creó correctamente
if [ -f build/kernel.elf ]; then
    $CROSS_COMPILE-objdump -d build/kernel.elf | head -20
else
    echo "✗ Error: kernel.elf no se creó"
    exit 1
fi