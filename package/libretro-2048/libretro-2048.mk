################################################################################
#
# libretro-2048
#
################################################################################

LIBRETRO_2048_VERSION = c90437d3c3913999624deca3fb55ecfa632b72c4
LIBRETRO_2048_SITE = https://github.com/libretro/libretro-2048.git
LIBRETRO_2048_SITE_METHOD = git
LIBRETRO_2048_LICENSE = Unlicense
LIBRETRO_2048_LICENSE_FILES = COPYING

define LIBRETRO_2048_BUILD_CMDS
	$(TARGET_MAKE_ENV) $(MAKE) -C $(@D) -f Makefile.libretro \
		platform=unix \
		CC="$(TARGET_CC)" \
		AR="$(TARGET_AR)"
endef

define LIBRETRO_2048_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0755 $(@D)/2048_libretro.so \
		$(TARGET_DIR)/usr/lib/libretro/2048_libretro.so
	$(INSTALL) -D -m 0644 $(BR2_EXTERNAL_Funboy_PATH)/package/libretro-2048/2048_libretro.info \
		$(TARGET_DIR)/usr/share/libretro/info/2048_libretro.info
endef

$(eval $(generic-package))
