#!/bin/bash
qemu-system-aarch64 -machine virt -cpu cortex-a57 -m 256M -nographic -kernel build/kernel.elf
