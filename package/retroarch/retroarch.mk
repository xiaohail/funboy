################################################################################
#
# RetroArch
#
################################################################################

RETROARCH_VERSION = v1.22.2
RETROARCH_SITE = https://github.com/libretro/RetroArch.git
RETROARCH_SITE_METHOD = git
RETROARCH_LICENSE = GPL-3.0+
RETROARCH_LICENSE_FILES = COPYING

# Dependencies available in Buildroot
RETROARCH_DEPENDENCIES = \
	host-pkgconf \
	libdrm \
	sdl \
	freetype \
	libpng \
	zlib \
	libusb

RETROARCH_CONF_OPTS = \
	--disable-kms \
	--enable-plain_drm \
	--enable-sdl \
	--enable-floathard \
	--disable-alsa \
	--disable-udev \
	--disable-oss \
	--disable-sdl2 \
	--disable-x11 \
	--disable-wayland \
	--disable-vulkan \
	--disable-egl \
	--disable-opengl \
	--disable-opengl1 \
	--disable-opengl_core \
	--disable-videocore \
	--disable-networking \
	--disable-discord \
	--disable-cheevos \
	--disable-online_updater \
	--disable-update_cores \
	--disable-update_core_info \
	--disable-update_assets \
	--disable-ffmpeg

define RETROARCH_CONFIGURE_CMDS
	cd $(@D) && $(TARGET_CONFIGURE_OPTS) \
		CROSS_COMPILE="$(TARGET_CROSS)" \
		PKG_CONF_PATH="$(HOST_DIR)/bin/pkg-config" \
		./configure \
		--host=arm-buildroot-linux-gnueabihf \
		$(RETROARCH_CONF_OPTS)
endef

define RETROARCH_FIX_CROSS_PATHS
	$(SED) 's,-I/usr/include/libdrm,-I$(STAGING_DIR)/usr/include/libdrm,g' $(@D)/Makefile.common
endef
RETROARCH_POST_PATCH_HOOKS += RETROARCH_FIX_CROSS_PATHS

define RETROARCH_FIX_SDL_FBCON_SURFACE
	$(SED) 's,SDL_HWSURFACE | SDL_HWACCEL | SDL_DOUBLEBUF |,SDL_SWSURFACE |,g' $(@D)/gfx/drivers/sdl_gfx.c
endef
RETROARCH_POST_PATCH_HOOKS += RETROARCH_FIX_SDL_FBCON_SURFACE

define RETROARCH_FORCE_MENU_FRAME_WHILE_IDLE
	perl -0pi -e 's/if \(\s*\(menu_st->flags & MENU_ST_FLAG_ALIVE\)\s*&& !\(runloop_st->flags & RUNLOOP_FLAG_IDLE\)\)/if (menu_st->flags \& MENU_ST_FLAG_ALIVE)/s' $(@D)/runloop.c
endef
RETROARCH_POST_PATCH_HOOKS += RETROARCH_FORCE_MENU_FRAME_WHILE_IDLE

define RETROARCH_FORCE_RGUI_REDRAW
	perl -0pi -e 's/\(is_idle \|\| !GFX_DISPLAY_GET_UPDATE_PENDING\(p_anim, p_disp\)\)/false/s' $(@D)/menu/drivers/rgui.c
endef
RETROARCH_POST_PATCH_HOOKS += RETROARCH_FORCE_RGUI_REDRAW

define RETROARCH_FIX_LINUXRAW_EVDEV_TIME32
	perl -0pi -e 's/#define NUM_AXES 32/#define NUM_AXES 32\n\nstruct linuxraw_evdev_event {\n   int32_t tv_sec;\n   int32_t tv_usec;\n   uint16_t type;\n   uint16_t code;\n   int32_t value;\n};/' $(@D)/input/drivers_joypad/linuxraw_joypad.c
	$(SED) 's/struct input_event event;/struct linuxraw_evdev_event event;/' $(@D)/input/drivers_joypad/linuxraw_joypad.c
endef
RETROARCH_POST_PATCH_HOOKS += RETROARCH_FIX_LINUXRAW_EVDEV_TIME32

define RETROARCH_BUILD_CMDS
	$(TARGET_MAKE_ENV) $(MAKE) -C $(@D) -j$(PARALLEL_JOBS)
endef

define RETROARCH_INSTALL_TARGET_CMDS
	$(TARGET_MAKE_ENV) $(MAKE) -C $(@D) DESTDIR=$(TARGET_DIR) PREFIX=/usr install
endef

$(eval $(generic-package))
