#include <stdint.h>
#include "types.h"
#include "timer.h"

//:std

int
strcmp(char *a, char *b) {
	while (*a && (*a == *b)) a++, b++;
	return *(char*)a - *(char*)b;
}

int
strncmp(char *a, char *b, u32 count){
	while(count > 0) {
		if (*a != *b) {
			return *(char*)a - *(char*)b;
		}
		if(*a == '\0') return 0;
		a++;
		b++;
		count--;
	}
	return 0;
}

#define UART0_DR   ((volatile u32*)0x09000000)
#define UART0_FR   ((volatile u32*)0x09000018)
#define QEMU_BACKSPACE 0x7F
#define CLEAN_QEMU_CONSOLE "\x1b[2J\x1b[H"

// :commands

void putchar(char c);

void
puts(char *s) {
	while (*s) {
		putchar(*s++);
	}
}

void
put_u32(u32 value) {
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

void
put_f64_3_decimals(f64 value) {
	u32 int_part = (u32)value;
	f64 decimal = value - (f64)int_part;
	u32 frac_part = (u32)(decimal * 1000);

	put_u32(int_part);
	putchar('.');
	if(frac_part < 100) putchar('0');
	if(frac_part < 10) putchar('0');

	put_u32(frac_part);
}

char
getchar(void) {
	while((*UART0_FR & (1 << 4))); // espera hasta que encuentre dato en el registro de envio de uart
	return (char)(*UART0_DR & 0xFF); // mask ascii
}

// :ramfb

#define FIRMWARE_CONFIG_DIRECT_MEMORY_ACCESS_REGISTER  ((volatile u64*)0x09020010)
#define QEMU_CONFIG_DIRECT_MEMORY_ACCESS_CONTROL_READ    0x02
#define QEMU_CONFIG_DIRECT_MEMORY_ACCESS_CONTROL_SELECT  0x08
#define QEMU_CONFIG_DIRECT_MEMORY_ACCESS_CONTROL_WRITE   0x10
#define FIRMWARE_CONFIG_FILE_DIR 0x19

typedef struct Ram_Frame_Buffer_Config Ram_Frame_Buffer_Config;
struct Ram_Frame_Buffer_Config {
	u64 address;
	u32 fourcc;
	u32 flags;
	u32 width;
	u32 height;
	u32 stride;
};

typedef struct Firmware_Config_File Firmware_Config_File;
struct Firmware_Config_File {
	u32 size;
	u16 select;
	u16 reserved;
	char name[56];
} __packed;

typedef struct Firmware_Config_Direct_Memory_Access Firmware_Config_Direct_Memory_Access;
struct Firmware_Config_Direct_Memory_Access {
	u32 control;
	u32 length;
	u64 address;
} __packed; // Operacion de acceso a ram_frame_buffer

void
firmware_config_direct_memory_access_transfer(u32 control, u32 length, void* address) {
	Firmware_Config_Direct_Memory_Access dma;
	dma.control = __bswap32(control);
	dma.length = __bswap32(length);
	dma.address = __bswap64((u64)address);

	*FIRMWARE_CONFIG_DIRECT_MEMORY_ACCESS_REGISTER = __bswap64((u64)&dma);
	while(dma.control & __bswap32(1)) {} // Busy bit
}

#define FRAME_BUFFER_WIDTH 1024
#define FRAME_BUFFER_HEIGHT 768
// #define FRAME_BUFFER_BPP 4
// global u8 frame_buffer[FRAME_BUFFER_WIDTH * FRAME_BUFFER_HEIGHT * FRAME_BUFFER_BPP] __aligned(16);

typedef struct Video_Device Video_Device;
struct Video_Device {
	u32 width;
	u32 height;
	u32 stride;
	u8  bytes_per_pixel;
	u8* buffer;
};
global Video_Device video_device;
global u32 frame_buffer[FRAME_BUFFER_WIDTH * FRAME_BUFFER_HEIGHT];

u16
find_ram_frame_buffer() {
	u32 count = 0;
	firmware_config_direct_memory_access_transfer(
		(FIRMWARE_CONFIG_FILE_DIR << 16 | QEMU_CONFIG_DIRECT_MEMORY_ACCESS_CONTROL_READ | QEMU_CONFIG_DIRECT_MEMORY_ACCESS_CONTROL_SELECT),
		sizeof(u32),
		&count);

	count = __bswap32(count); // qemu usa big endian...

	Firmware_Config_File file;
	for (u32 i = 0; i < count; i++) {
		firmware_config_direct_memory_access_transfer(QEMU_CONFIG_DIRECT_MEMORY_ACCESS_CONTROL_READ, sizeof(file), &file);
		if (strncmp(file.name, "etc/ramfb", 9) == 0) return file.select;
	}
	return 0;
}

void
init_ram_frame_buffer() {
	u16 select = find_ram_frame_buffer();
	if (!select) {
		puts("ram_frame_buffer not found\n");
		return;
	}

	video_device.width  = FRAME_BUFFER_WIDTH;
	video_device.height = FRAME_BUFFER_HEIGHT;
	video_device.bytes_per_pixel = 4;
	video_device.stride = FRAME_BUFFER_WIDTH * 4;
	video_device.buffer = (u8*)frame_buffer;

	Ram_Frame_Buffer_Config config;
	config.address = __bswap64((u64)frame_buffer);
	config.fourcc = __bswap32(('R') | ('G' << 8) | ('2' << 16) | ('4' << 24));
	config.flags = __bswap32(0);
	config.width = __bswap32(FRAME_BUFFER_WIDTH);
	config.height = __bswap32(FRAME_BUFFER_HEIGHT);
	config.stride = __bswap32(video_device.stride);

	firmware_config_direct_memory_access_transfer(
		(select << 16) | QEMU_CONFIG_DIRECT_MEMORY_ACCESS_CONTROL_SELECT | QEMU_CONFIG_DIRECT_MEMORY_ACCESS_CONTROL_WRITE,
		sizeof(config),
		&config
	);

	puts("ram_frame_buffer inizialized \n");

}

// interfaz de usuario

void
help(void) {
	puts(
		"help          : print all available commands\n"
		"echo<input>   : print input text\n"
		"time<command> : measure the time of execution of a command\n"
		"clear | cls   : clear the screen");
}

char*
parse_command(const char* buffer) {
	while(*buffer && *buffer != ' ') buffer++;
	if (*buffer == ' ') return (char*)(buffer + 1);
	return NULL;
}

void
execute_command(char* buffer) {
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
	init_ram_frame_buffer();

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
