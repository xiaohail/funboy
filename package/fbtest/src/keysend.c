#include <errno.h>
#include <fcntl.h>
#include <linux/input.h>
#include <linux/uinput.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/ioctl.h>
#include <unistd.h>

struct key_name {
   const char *name;
   unsigned code;
};

static const struct key_name key_names[] = {
   { "up", KEY_UP },
   { "down", KEY_DOWN },
   { "left", KEY_LEFT },
   { "right", KEY_RIGHT },
   { "enter", KEY_ENTER },
   { "ok", KEY_ENTER },
   { "esc", KEY_ESC },
   { "back", KEY_BACK },
   { "menu", KEY_MENU },
   { "a", BTN_A },
   { "b", BTN_B },
   { "x", BTN_X },
   { "y", BTN_Y },
   { "l", BTN_TL },
   { "r", BTN_TR },
   { "select", BTN_SELECT },
   { "start", BTN_START },
   { "home", BTN_MODE },
   { "volup", KEY_VOLUMEUP },
   { "voldown", KEY_VOLUMEDOWN },
};

static int parse_key(const char *arg, unsigned *code)
{
   unsigned i;
   char *end = NULL;
   long value;

   for (i = 0; i < sizeof(key_names) / sizeof(key_names[0]); i++) {
      if (!strcmp(arg, key_names[i].name)) {
         *code = key_names[i].code;
         return 0;
      }
   }

   value = strtol(arg, &end, 0);
   if (end && *end == '\0' && value >= 0 && value <= KEY_MAX) {
      *code = (unsigned)value;
      return 0;
   }

   return -1;
}

static int write_event(int fd, unsigned short type, unsigned short code, int value)
{
   struct input_event event;

   memset(&event, 0, sizeof(event));
   event.type = type;
   event.code = code;
   event.value = value;

   if (write(fd, &event, sizeof(event)) != (ssize_t)sizeof(event))
      return -1;

   return 0;
}

static int setup_uinput(int fd)
{
   struct uinput_user_dev dev;
   unsigned i;

   if (ioctl(fd, UI_SET_EVBIT, EV_KEY) < 0 ||
         ioctl(fd, UI_SET_EVBIT, EV_SYN) < 0)
      return -1;

   for (i = 0; i <= KEY_MAX; i++) {
      if (ioctl(fd, UI_SET_KEYBIT, i) < 0)
         return -1;
   }

   memset(&dev, 0, sizeof(dev));
   snprintf(dev.name, sizeof(dev.name), "funboy-keysend");
   dev.id.bustype = BUS_VIRTUAL;
   dev.id.vendor = 0x1209;
   dev.id.product = 0xf00d;
   dev.id.version = 1;

   if (write(fd, &dev, sizeof(dev)) != (ssize_t)sizeof(dev))
      return -1;

   if (ioctl(fd, UI_DEV_CREATE) < 0)
      return -1;

   usleep(200000);
   return 0;
}

static int send_key(int fd, unsigned code)
{
   if (write_event(fd, EV_KEY, (unsigned short)code, 1) < 0 ||
         write_event(fd, EV_SYN, SYN_REPORT, 0) < 0 ||
         write_event(fd, EV_KEY, (unsigned short)code, 0) < 0 ||
         write_event(fd, EV_SYN, SYN_REPORT, 0) < 0)
      return -1;

   return 0;
}

static int send_tokens(int fd, char *line)
{
   char *token = strtok(line, " \t\r\n");

   while (token) {
      unsigned code;

      if (parse_key(token, &code) < 0) {
         fprintf(stderr, "keysend: unknown key: %s\n", token);
         return -1;
      }

      if (send_key(fd, code) < 0) {
         fprintf(stderr, "keysend: send %s failed: %s\n", token, strerror(errno));
         return -1;
      }

      usleep(100000);
      token = strtok(NULL, " \t\r\n");
   }

   return 0;
}

static int daemon_loop(int fd, const char *fifo_path)
{
   FILE *fifo;
   char line[256];
   int fifo_fd;

   unlink(fifo_path);
   if (mkfifo(fifo_path, 0666) < 0 && errno != EEXIST) {
      fprintf(stderr, "keysend: mkfifo %s failed: %s\n", fifo_path, strerror(errno));
      return 1;
   }

   fifo_fd = open(fifo_path, O_RDWR);
   if (fifo_fd < 0) {
      fprintf(stderr, "keysend: open fifo %s failed: %s\n", fifo_path, strerror(errno));
      return 1;
   }

   fifo = fdopen(fifo_fd, "r");
   if (!fifo) {
      fprintf(stderr, "keysend: fdopen fifo failed: %s\n", strerror(errno));
      close(fifo_fd);
      return 1;
   }

   printf("keysend: ready on %s\n", fifo_path);
   fflush(stdout);

   while (fgets(line, sizeof(line), fifo))
      send_tokens(fd, line);

   fclose(fifo);
   return 0;
}

static void usage(const char *argv0)
{
   fprintf(stderr,
         "Usage: %s [-d /dev/uinput] key [key...]\n"
         "       %s --daemon [/tmp/keysend.fifo]\n"
         "Keys: up down left right enter ok esc back menu a b x y l r select start home volup voldown\n",
         argv0, argv0);
}

int main(int argc, char **argv)
{
   const char *dev = "/dev/uinput";
   const char *fifo_path = NULL;
   int fd;
   int i;

   if (argc >= 2 && !strcmp(argv[1], "--daemon")) {
      fifo_path = argc >= 3 ? argv[2] : "/tmp/keysend.fifo";
      argv += argc - 1;
      argc = 1;
   }

   if (argc >= 3 && !strcmp(argv[1], "-d")) {
      dev = argv[2];
      argv += 2;
      argc -= 2;
   }

   if (!fifo_path && argc < 2) {
      usage(argv[0]);
      return 1;
   }

   fd = open(dev, O_WRONLY | O_NONBLOCK);
   if (fd < 0) {
      fprintf(stderr, "keysend: open %s failed: %s\n", dev, strerror(errno));
      return 1;
   }

   if (setup_uinput(fd) < 0) {
      fprintf(stderr, "keysend: setup %s failed: %s\n", dev, strerror(errno));
      close(fd);
      return 1;
   }

   if (fifo_path) {
      int ret = daemon_loop(fd, fifo_path);

      ioctl(fd, UI_DEV_DESTROY);
      close(fd);
      return ret;
   }

   for (i = 1; i < argc; i++) {
      unsigned code;

      if (parse_key(argv[i], &code) < 0) {
         fprintf(stderr, "keysend: unknown key: %s\n", argv[i]);
         ioctl(fd, UI_DEV_DESTROY);
         close(fd);
         return 1;
      }

      if (send_key(fd, code) < 0) {
         fprintf(stderr, "keysend: send %s failed: %s\n", argv[i], strerror(errno));
         ioctl(fd, UI_DEV_DESTROY);
         close(fd);
         return 1;
      }

      usleep(100000);
   }

   usleep(100000);
   ioctl(fd, UI_DEV_DESTROY);
   close(fd);
   return 0;
}
