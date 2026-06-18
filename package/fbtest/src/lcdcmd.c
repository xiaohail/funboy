#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#define PIO_BASE 0x01c20800UL
#define PIO_SIZE 0x400UL
#define PORT_STRIDE 0x24UL
#define PORT_G 6
#define PORT_H 7
#define PIN_SDA 6
#define PIN_SCL 7
#define PIN_CS 10
#define PIN_RST 1

static volatile uint32_t *pio;
static void *map_base;
static size_t map_size;

static volatile uint32_t *reg_ptr(unsigned port, unsigned offset)
{
   return (volatile uint32_t *)((volatile uint8_t *)pio + port * PORT_STRIDE + offset);
}

static void pin_func(unsigned port, unsigned pin, unsigned func)
{
   volatile uint32_t *cfg = reg_ptr(port, (pin / 8) * 4);
   unsigned shift = (pin % 8) * 4;
   uint32_t val = *cfg;

   val &= ~(0xfu << shift);
   val |= (func & 0xfu) << shift;
   *cfg = val;
}

static void pin_set(unsigned port, unsigned pin, int high)
{
   volatile uint32_t *dat = reg_ptr(port, 0x10);
   uint32_t val = *dat;

   if (high)
      val |= 1u << pin;
   else
      val &= ~(1u << pin);

   *dat = val;
}

static void bit_delay(void)
{
   usleep(2);
}

static void spi_write9(int data, uint8_t value)
{
   int bit;

   pin_set(PORT_G, PIN_CS, 0);
   pin_set(PORT_G, PIN_SDA, data ? 1 : 0);
   pin_set(PORT_G, PIN_SCL, 0);
   bit_delay();
   pin_set(PORT_G, PIN_SCL, 1);
   bit_delay();

   for (bit = 7; bit >= 0; bit--) {
      pin_set(PORT_G, PIN_SDA, (value >> bit) & 1);
      pin_set(PORT_G, PIN_SCL, 0);
      bit_delay();
      pin_set(PORT_G, PIN_SCL, 1);
      bit_delay();
   }

   pin_set(PORT_G, PIN_CS, 1);
   bit_delay();
}

static void lcd_cmd(uint8_t cmd, const uint8_t *data, int len)
{
   int i;

   spi_write9(0, cmd);
   for (i = 0; i < len; i++)
      spi_write9(1, data[i]);
}

static int map_gpio(void)
{
   int fd;
   long page_size = sysconf(_SC_PAGESIZE);
   off_t page_base = PIO_BASE & ~(off_t)(page_size - 1);
   off_t page_off = PIO_BASE - page_base;

   fd = open("/dev/mem", O_RDWR | O_SYNC);
   if (fd < 0) {
      fprintf(stderr, "lcdcmd: open /dev/mem failed: %s\n", strerror(errno));
      return -1;
   }

   map_size = page_off + PIO_SIZE;
   map_base = mmap(NULL, map_size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, page_base);
   close(fd);

   if (map_base == MAP_FAILED) {
      fprintf(stderr, "lcdcmd: mmap GPIO failed: %s\n", strerror(errno));
      return -1;
   }

   pio = (volatile uint32_t *)((volatile uint8_t *)map_base + page_off);
   return 0;
}

static void unmap_gpio(void)
{
   if (map_base && map_base != MAP_FAILED)
      munmap(map_base, map_size);
}

static void init_pins(void)
{
   pin_func(PORT_G, PIN_SDA, 1);
   pin_func(PORT_G, PIN_SCL, 1);
   pin_func(PORT_G, PIN_CS, 1);
   pin_set(PORT_G, PIN_CS, 1);
   pin_set(PORT_G, PIN_SCL, 1);
   pin_set(PORT_G, PIN_SDA, 1);
}

static int parse_hex(const char *s, uint8_t *out)
{
   char *end;
   unsigned long value;

   errno = 0;
   value = strtoul(s, &end, 16);
   if (errno || *end || value > 0xff)
      return -1;

   *out = (uint8_t)value;
   return 0;
}

static void usage(const char *argv0)
{
   fprintf(stderr,
      "usage:\n"
      "  %s <cmd-hex> [data-hex ...]\n"
      "  %s invon|invoff|bank0|bank1|madctl <hex>|vcom <b0> <b1>\n"
      "\n"
      "examples:\n"
      "  %s 21              # display inversion on\n"
      "  %s 20              # display inversion off\n"
      "  %s ff 77 01 00 00 00\n"
      "  %s vcom 4d 3e\n",
      argv0, argv0, argv0, argv0, argv0, argv0);
}

int main(int argc, char **argv)
{
   uint8_t bytes[32];
   int i;
   int ret = 0;

   if (argc < 2) {
      usage(argv[0]);
      return 1;
   }

   if (argc - 1 > (int)sizeof(bytes)) {
      fprintf(stderr, "lcdcmd: too many bytes\n");
      return 1;
   }

   if (map_gpio() < 0)
      return 1;

   init_pins();

   if (!strcmp(argv[1], "invon")) {
      lcd_cmd(0x21, NULL, 0);
      printf("lcdcmd: sent inversion on (0x21)\n");
   } else if (!strcmp(argv[1], "invoff")) {
      lcd_cmd(0x20, NULL, 0);
      printf("lcdcmd: sent inversion off (0x20)\n");
   } else if (!strcmp(argv[1], "bank0")) {
      const uint8_t data[] = { 0x77, 0x01, 0x00, 0x00, 0x00 };
      lcd_cmd(0xff, data, sizeof(data));
      printf("lcdcmd: switched to bank0\n");
   } else if (!strcmp(argv[1], "bank1")) {
      const uint8_t data[] = { 0x77, 0x01, 0x00, 0x00, 0x11 };
      lcd_cmd(0xff, data, sizeof(data));
      printf("lcdcmd: switched to bank1\n");
   } else if (!strcmp(argv[1], "madctl")) {
      if (argc != 3 || parse_hex(argv[2], &bytes[0]) < 0) {
         usage(argv[0]);
         ret = 1;
      } else {
         lcd_cmd(0x36, bytes, 1);
         printf("lcdcmd: sent madctl 0x%02x\n", bytes[0]);
      }
   } else if (!strcmp(argv[1], "vcom")) {
      if (argc != 4 || parse_hex(argv[2], &bytes[0]) < 0 ||
            parse_hex(argv[3], &bytes[1]) < 0) {
         usage(argv[0]);
         ret = 1;
      } else {
         const uint8_t bank1[] = { 0x77, 0x01, 0x00, 0x00, 0x11 };
         lcd_cmd(0xff, bank1, sizeof(bank1));
         lcd_cmd(0xb0, &bytes[0], 1);
         lcd_cmd(0xb1, &bytes[1], 1);
         printf("lcdcmd: sent bank1 b0=0x%02x b1=0x%02x\n", bytes[0], bytes[1]);
      }
   } else {
      for (i = 1; i < argc; i++) {
         if (parse_hex(argv[i], &bytes[i - 1]) < 0) {
            fprintf(stderr, "lcdcmd: invalid hex byte: %s\n", argv[i]);
            ret = 1;
            break;
         }
      }

      if (!ret) {
         lcd_cmd(bytes[0], &bytes[1], argc - 2);
         printf("lcdcmd: sent cmd=0x%02x data_len=%d\n", bytes[0], argc - 2);
      }
   }

   unmap_gpio();
   return ret;
}
