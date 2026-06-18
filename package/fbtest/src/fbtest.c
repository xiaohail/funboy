#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <linux/fb.h>
#include <sys/ioctl.h>

static uint32_t pack_color(const struct fb_var_screeninfo *v,
      uint8_t r, uint8_t g, uint8_t b)
{
   uint32_t pixel = 0;

   pixel |= ((uint32_t)(r >> (8 - v->red.length))) << v->red.offset;
   pixel |= ((uint32_t)(g >> (8 - v->green.length))) << v->green.offset;
   pixel |= ((uint32_t)(b >> (8 - v->blue.length))) << v->blue.offset;

   if (v->transp.length)
      pixel |= ((1U << v->transp.length) - 1U) << v->transp.offset;

   return pixel;
}

static int write_all(int fd, const void *buf, size_t count)
{
   const uint8_t *p = (const uint8_t *)buf;

   while (count) {
      ssize_t written = write(fd, p, count);

      if (written < 0) {
         if (errno == EINTR)
            continue;
         return -1;
      }

      if (!written) {
         errno = EIO;
         return -1;
      }

      p += written;
      count -= written;
   }

   return 0;
}

int main(int argc, char **argv)
{
   const char *fbdev = argc > 1 ? argv[1] : "/dev/fb0";
   int hold_seconds = argc > 2 ? atoi(argv[2]) : 10;
   const char *mode = argc > 3 ? argv[3] : "diag";
   struct fb_fix_screeninfo finfo;
   struct fb_var_screeninfo vinfo;
   uint32_t colors[8];
   uint8_t *line;
   int fd;
   unsigned x;
   unsigned y;
   unsigned bytes_per_pixel;

   fd = open(fbdev, O_RDWR);
   if (fd < 0) {
      fprintf(stderr, "fbtest: open %s failed: %s\n", fbdev, strerror(errno));
      return 1;
   }

   if (ioctl(fd, FBIOGET_FSCREENINFO, &finfo) < 0 ||
         ioctl(fd, FBIOGET_VSCREENINFO, &vinfo) < 0) {
      fprintf(stderr, "fbtest: ioctl failed: %s\n", strerror(errno));
      close(fd);
      return 1;
   }

   bytes_per_pixel = (vinfo.bits_per_pixel + 7) / 8;
   if (vinfo.bits_per_pixel != 32 || bytes_per_pixel != 4) {
      fprintf(stderr, "fbtest: unsupported mode %ux%u %u bpp\n",
            vinfo.xres, vinfo.yres, vinfo.bits_per_pixel);
      close(fd);
      return 1;
   }

   line = calloc(1, finfo.line_length);
   if (!line) {
      fprintf(stderr, "fbtest: calloc failed\n");
      close(fd);
      return 1;
   }

   colors[0] = pack_color(&vinfo, 255, 255, 255);
   colors[1] = pack_color(&vinfo, 255, 255, 0);
   colors[2] = pack_color(&vinfo, 0, 255, 255);
   colors[3] = pack_color(&vinfo, 0, 255, 0);
   colors[4] = pack_color(&vinfo, 255, 0, 255);
   colors[5] = pack_color(&vinfo, 255, 0, 0);
   colors[6] = pack_color(&vinfo, 0, 0, 255);
   colors[7] = pack_color(&vinfo, 0, 0, 0);

   printf("fbtest: %s %ux%u stride=%u bpp=%u R%u:%u G%u:%u B%u:%u hold=%ds mode=%s\n",
         fbdev, vinfo.xres, vinfo.yres, finfo.line_length,
         vinfo.bits_per_pixel, vinfo.red.offset, vinfo.red.length,
         vinfo.green.offset, vinfo.green.length, vinfo.blue.offset,
         vinfo.blue.length, hold_seconds, mode);

   for (y = 0; y < vinfo.yres; y++) {
      uint32_t *pixels = (uint32_t *)line;

      for (x = 0; x < vinfo.xres; x++) {
         unsigned bar = x * 8 / vinfo.xres;
         uint32_t pixel;

         if (!strcmp(mode, "diag")) {
            unsigned half = vinfo.xres / 2;
            unsigned local_x = x < half ? x : x - half;
            unsigned local_w = half ? half : vinfo.xres;
            uint8_t gray = (uint8_t)((local_x * 8 / local_w) * 32);

            if (x >= half)
               gray += 2;

            if (x >= half - 2 && x < half + 2)
               pixel = pack_color(&vinfo, 0, 255, 0);
            else
               pixel = pack_color(&vinfo, gray, gray, gray);
         } else if (!strcmp(mode, "gray6") || !strcmp(mode, "gray8")) {
            uint8_t gray = (uint8_t)(bar * 32);

            if (!strcmp(mode, "gray8"))
               gray += 2;

            pixel = pack_color(&vinfo, gray, gray, gray);
         } else {
            pixel = colors[bar];
         }

         pixels[x] = pixel;
      }

      if (lseek(fd, (off_t)y * finfo.line_length, SEEK_SET) < 0 ||
            write_all(fd, line, finfo.line_length) < 0) {
         fprintf(stderr, "fbtest: write failed at line %u: %s\n",
               y, strerror(errno));
         free(line);
         close(fd);
         return 1;
      }
   }

   fsync(fd);
   if (hold_seconds > 0)
      sleep(hold_seconds);

   free(line);
   close(fd);
   return 0;
}
