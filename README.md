# Funboy RGUI Buildroot External

This tree is the clean RGUI baseline for the Funboy A33 handheld. It is a
Buildroot external layer, not a full Buildroot checkout.

## What is included

- U-Boot LCD bring-up and rotated console patches.
- Linux framebuffer, GPIO key, and RGB LCD pin patches used by the working RGUI build.
- RetroArch with SDL direct fbdev presentation.
- RetroArch RGUI menu configuration.
- A small built-in `2048` libretro core for smoke testing.

## What is intentionally excluded

- Buildroot source tree and build output.
- RetroArch XMB assets.
- SDL/XMB software display experiments.
- Framebuffer heartbeat and color-block debug probes.

## Build

Use the existing Docker container and Buildroot checkout:

```sh
docker cp ./funboy/. funboy-amd64:/external
docker exec funboy-amd64 sh -lc '
  cd ./funboy/buildroot &&
  make O=./funboy/output BR2_EXTERNAL=/external -j$(nproc)
'
```

The image is generated at:

```text
./funboy/output/images/sdcard.img
```

For a clean rebuild, run the relevant Buildroot `*-dirclean` targets first, or
remove the Buildroot output directory inside the container.
