################################################################################
#
# fbtest
#
################################################################################

FBTEST_SITE = $(BR2_EXTERNAL_Funboy_PATH)/package/fbtest/src
FBTEST_SITE_METHOD = local

define FBTEST_BUILD_CMDS
	$(TARGET_CC) $(TARGET_CFLAGS) $(TARGET_LDFLAGS) \
		$(@D)/fbtest.c -o $(@D)/fbtest
	$(TARGET_CC) $(TARGET_CFLAGS) $(TARGET_LDFLAGS) \
		$(@D)/lcdcmd.c -o $(@D)/lcdcmd
	$(TARGET_CC) $(TARGET_CFLAGS) $(TARGET_LDFLAGS) \
		$(@D)/keysend.c -o $(@D)/keysend
	$(TARGET_CC) $(TARGET_CFLAGS) $(TARGET_LDFLAGS) \
		$(@D)/inputdump.c -o $(@D)/inputdump
endef

define FBTEST_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0755 $(@D)/fbtest $(TARGET_DIR)/usr/local/bin/fbtest
	$(INSTALL) -D -m 0755 $(@D)/lcdcmd $(TARGET_DIR)/usr/local/bin/lcdcmd
	$(INSTALL) -D -m 0755 $(@D)/keysend $(TARGET_DIR)/usr/local/bin/keysend
	$(INSTALL) -D -m 0755 $(@D)/inputdump $(TARGET_DIR)/usr/local/bin/inputdump
endef

$(eval $(generic-package))
