#include <stdint.h>
#include "types.h"
#include "timer.h"

#define UART0_DR   ((volatile u32*)0x09000000)
#define UART0_FR   ((volatile u32*)0x09000018)
#define QEMU_BACKSPACE 0x7F
#define CLEAN_QEMU_CONSOLE "\x1b[2J\x1b[H"

void putchar(char c);

void puts(const char *s) {
  while (*s) {
    putchar(*s++);
  }
}

void put_u32(u32 value) {
	char buffer[11];
	u32 i = 0;

	if (value == 0) {
		putchar('0');
		return;
	}

	while(value > 0) {
		buffer[i++] = '0' + (value % 10);
		value /= 10;
	}

	while(i > 0) putchar(buffer[--i]);
}

void put_f64_3(f64 value) {
	u32 int_part = (u32)value;
	f64 decimal = value - (f64)int_part;
	u32 frac_part = (u32)(decimal * 1000); // 3 decimales

	put_u32(int_part);
	putchar('.');
	if(frac_part < 100) putchar('0');
	if(frac_part < 10) putchar('0');

	put_u32(frac_part);
}

int strcmp(const char *a, const char *b) {
  while (*a && (*a == *b)) a++, b++;
  return *(unsigned char*)a - *(unsigned char*)b;
}

int strncmp(const char *a, const char *b, u32 count){
	while(count > 0) {
		if (*a != *b) {
			return *(unsigned char*)a - *(unsigned char*)b;
		}
		if(*a == '\0') return 0;
		a++;
		b++;
		count--;
	}
	return 0;
}

char getchar(void) {
	while((*UART0_FR & (1 << 4))); // espera hasta que encuentre dato en el registro de envio de uart
	return (char)(*UART0_DR & 0xFF); // mask ascii
}

void help(void) {
	puts(
	"help          : print all available commands\n"
	"echo<input>   : print input text\n"
	"time<command> : measure the time of execution of a command\n"
	"clear | cls   : clear the screen");
}

char* parse_command(const char* buffer) {
  while(*buffer && *buffer != ' ') buffer++;
  if (*buffer == ' ') return (char*)(buffer + 1);
  return NULL;
}

void execute_command(char* buffer) {
	char* args = parse_command(buffer);
	if(0){}
	else if (strcmp(buffer, "help") == 0) {
		help();
	}
	else if (strncmp(buffer, "echo", 4) == 0) {
		if(args) puts(args);
	}
	else if (strcmp(buffer, "clear") == 0 || strcmp(buffer, "cls") == 0) {
    puts(CLEAN_QEMU_CONSOLE);
	}
	else {
		puts("command \"");
		puts(buffer);
		puts("\" doesn't exists");
	}

}


void main(void) {
  puts("Bootloader ARM64 ejecutandose!\n");
  puts("> ");

	char c;
	char command_input_buffer[1024];
	u32 command_input_count = 0;
	timer_init();
  while (1) {
    c = getchar();
    if (c == QEMU_BACKSPACE) {
    	command_input_count--;
    	putchar('\b');
    	putchar(' ');
    	putchar('\b');
    	continue;
    }
    putchar(c);

    if (c == '\n' || c == '\r') {
    	putchar('\n');
    	if (command_input_count > 0) {
    		command_input_buffer[command_input_count] = '\0';
    		if (strncmp(command_input_buffer, "time ", 5) == 0) {
					// puts("asdf\n\n");
					u64 start_time = timer_get_us();
					char *command = command_input_buffer + 5;
					execute_command(command);
					putchar('\n');
					u64 end_time = timer_get_us();
					u64 elapsed_time = end_time - start_time;
					if (elapsed_time > 1000) {
						u64 rest = elapsed_time % 1000;
						elapsed_time /= 1000;
						puts("time elapsed: ");
						put_u32(elapsed_time);
						putchar('.');
						put_u32(rest);
						puts("ms");
					}
					else {
						puts("time elapsed: ");
						put_u32(elapsed_time);
						puts("us");
					}
				}
				else execute_command(command_input_buffer);
    		command_input_count = 0;
		  	putchar('\n');
    	}
    	puts("> ");
    	continue;
    }

		if (command_input_count < sizeof(command_input_buffer)-1) {
			command_input_buffer[command_input_count++] = c;
		}

    // pausa
		// for (volatile int i = 0; i < 1000000; i++);
  }
}