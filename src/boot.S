// arm64 tiene 31 registros generales, el registro x31 es sp que se usa como stack pointer
//


.section .text.boot // Se declara la subseccion de codigo ejecutable .boot para
										// diferenciarlo del demas codigo ejecutable
.globl _start // declarar start como simbolo global para que sea accesible.
.align 3 // Alineacion de 2^3 bits (8 bytes)

_start:
  // msr (move-system-register). Como un mov pero para registros no generales
  // daif es el registro especial que controla las interrupciones, tiene 4 bits
  // 0b1111 deshabilita todos los tipos de interrupciones.
  msr daifset, #15

  // 0x40200000 es el final de la ram, se pone ahi el stack para que no tenga conflicto con el
  // bootloader de qemu que empieza en 0x40000000. 0x40200000 es el final de una maquina virtual
  // con 2mb de RAM. Dependiendo de la ram que asignemos seria otra direccion. Con 256 seria en 0x50
  ldr x0, =0x50000000
  mov sp, x0

  // @Cleanup Inecesario quizas?
  mov x1, #0

  // Guarda en 0x30 la direccion de retorno en 0x30
  // salta a la direccion de main
  bl main

loop:
	// wait for events. Duerme el bootloader hasta siguiente evento
  wfe
  // salta a loop
  b loop

// Función simple para escribir caracteres en la UART
.globl putchar
putchar:
  // x0 contiene el carácter
  // UART está en 0x09000000 (dirección estándar en QEMU virt)
  // los registros UART son de 32 bits por lo que se usa los registros w0 en vez de x0
  ldr x1, =0x09000000
  str w0, [x1]
  ret

.section .data
msg:
  .asciz "Bootloader ARM64 ejecutándose!\n"
