FUNBOY_EXTERNAL := $(BR2_EXTERNAL)

include $(sort $(wildcard $(BR2_EXTERNAL_Funboy_PATH)/package/*/*.mk))
