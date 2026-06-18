#include <errno.h>
#include <fcntl.h>
#include <linux/input.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

/*
 * The 4.14 ARM kernel emits the old 32-bit evdev layout (16 bytes).
 * Newer musl headers expose struct input_event with a 64-bit timeval
 * layout (24 bytes), so reading sizeof(struct input_event) drops keys.
 */
struct funboy_input_event {
   int32_t tv_sec;
   int32_t tv_usec;
   uint16_t type;
   uint16_t code;
   int32_t value;
};

static const char *code_name(unsigned short code)
{
   switch (code) {
   case KEY_UP: return "KEY_UP";
   case KEY_DOWN: return "KEY_DOWN";
   case KEY_LEFT: return "KEY_LEFT";
   case KEY_RIGHT: return "KEY_RIGHT";
   case BTN_A: return "BTN_A";
   case BTN_B: return "BTN_B";
   case BTN_X: return "BTN_X";
   case BTN_Y: return "BTN_Y";
   case BTN_TL: return "BTN_TL";
   case BTN_TR: return "BTN_TR";
   case BTN_SELECT: return "BTN_SELECT";
   case BTN_START: return "BTN_START";
   case BTN_MODE: return "BTN_MODE";
   case KEY_MENU: return "KEY_MENU";
   case KEY_VOLUMEUP: return "KEY_VOLUMEUP";
   case KEY_VOLUMEDOWN: return "KEY_VOLUMEDOWN";
   default: return "";
   }
}

int main(int argc, char **argv)
{
   const char *path = argc > 1 ? argv[1] : "/dev/input/event0";
   struct funboy_input_event ev;
   int fd = open(path, O_RDONLY);

   if (fd < 0) {
      fprintf(stderr, "inputdump: open %s failed: %s\n", path, strerror(errno));
      return 1;
   }

   printf("inputdump: reading %s; press keys, Ctrl-C to stop\n", path);
   fflush(stdout);

   while (1) {
      ssize_t len = read(fd, &ev, sizeof(ev));

      if (len < 0) {
         if (errno == EINTR)
            continue;
         fprintf(stderr, "inputdump: read failed: %s\n", strerror(errno));
         close(fd);
         return 1;
      }

      if (len != (ssize_t)sizeof(ev)) {
         fprintf(stderr, "inputdump: short read %zd/%zu\n", len, sizeof(ev));
         close(fd);
         return 1;
      }

      printf("type=%u code=%u value=%d %s\n",
            ev.type, ev.code, ev.value, code_name(ev.code));
      fflush(stdout);
   }
}
