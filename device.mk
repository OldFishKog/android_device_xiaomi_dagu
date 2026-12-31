#
# SPDX-FileCopyrightText: The LineageOS Project
# SPDX-License-Identifier: Apache-2.0
#

# A/B
TARGET_IS_VAB := true

# Is tablet
TARGET_IS_TABLET := true

# Inherit from sm8250-common
$(call inherit-product, device/xiaomi/sm8250-common/kona.mk)

# AAPT
PRODUCT_AAPT_CONFIG := normal
PRODUCT_AAPT_PREF_CONFIG := xxxhdpi
PRODUCT_AAPT_PREBUILT_DPI := xxxhdpi xxhdpi xhdpi hdpi

# Audio configs
PRODUCT_COPY_FILES += \
    $(call find-copy-subdir-files,*,$(LOCAL_PATH)/audio/,$(TARGET_COPY_OUT_VENDOR)/etc)

# Boot animation
TARGET_SCREEN_HEIGHT := 2560
TARGET_SCREEN_WIDTH := 1600

# Camera
PRODUCT_PACKAGES += \
    libMegviiFacepp-0.5.2 \
    libmegface \
    libpiex_shim

# Fingerprint
TARGET_SUPPORTS_FINGERPRINT := true

# Rootdir
PRODUCT_PACKAGES += \
    init.dagu.rc \
    zram-setup \
    pen-soc

# Stylus battery UI (Settings page / status bar icon / widget / QS tile / notifications)
PRODUCT_PACKAGES += \
    PenSoc

# Default-grant POST_NOTIFICATIONS to PenSoc (stylus battery notifications)
PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/configs/default-permissions/pensoc.xml:system/etc/default-permissions/pensoc.xml

# RRO Overlays
PRODUCT_PACKAGES += \
    FrameworkResOverlayDagu \
    WifiResOverlayDagu \
    SystemUIOverlayDagu \
    SettingsProviderOverlayDagu \
    SettingsOverlayDagu



# Missing firmware (cs35l41 tuning, GPU, etc.) from HyperOS 1
PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/prebuilts/firmware/BL-misc.txt:$(TARGET_COPY_OUT_VENDOR)/firmware/BL-misc.txt \
    $(LOCAL_PATH)/prebuilts/firmware/BL-music.txt:$(TARGET_COPY_OUT_VENDOR)/firmware/BL-music.txt \
    $(LOCAL_PATH)/prebuilts/firmware/BL-voice.txt:$(TARGET_COPY_OUT_VENDOR)/firmware/BL-voice.txt \
    $(LOCAL_PATH)/prebuilts/firmware/BR-misc.txt:$(TARGET_COPY_OUT_VENDOR)/firmware/BR-misc.txt \
    $(LOCAL_PATH)/prebuilts/firmware/BR-music.txt:$(TARGET_COPY_OUT_VENDOR)/firmware/BR-music.txt \
    $(LOCAL_PATH)/prebuilts/firmware/BR-voice.txt:$(TARGET_COPY_OUT_VENDOR)/firmware/BR-voice.txt \
    $(LOCAL_PATH)/prebuilts/firmware/TL-misc.txt:$(TARGET_COPY_OUT_VENDOR)/firmware/TL-misc.txt \
    $(LOCAL_PATH)/prebuilts/firmware/TL-music.txt:$(TARGET_COPY_OUT_VENDOR)/firmware/TL-music.txt \
    $(LOCAL_PATH)/prebuilts/firmware/TL-voice.txt:$(TARGET_COPY_OUT_VENDOR)/firmware/TL-voice.txt \
    $(LOCAL_PATH)/prebuilts/firmware/TR-misc.txt:$(TARGET_COPY_OUT_VENDOR)/firmware/TR-misc.txt \
    $(LOCAL_PATH)/prebuilts/firmware/TR-music.txt:$(TARGET_COPY_OUT_VENDOR)/firmware/TR-music.txt \
    $(LOCAL_PATH)/prebuilts/firmware/TR-voice.txt:$(TARGET_COPY_OUT_VENDOR)/firmware/TR-voice.txt \
    $(LOCAL_PATH)/prebuilts/firmware/a615_zap.b00:$(TARGET_COPY_OUT_VENDOR)/firmware/a615_zap.b00 \
    $(LOCAL_PATH)/prebuilts/firmware/a615_zap.b01:$(TARGET_COPY_OUT_VENDOR)/firmware/a615_zap.b01 \
    $(LOCAL_PATH)/prebuilts/firmware/a615_zap.b02:$(TARGET_COPY_OUT_VENDOR)/firmware/a615_zap.b02 \
    $(LOCAL_PATH)/prebuilts/firmware/a615_zap.elf:$(TARGET_COPY_OUT_VENDOR)/firmware/a615_zap.elf \
    $(LOCAL_PATH)/prebuilts/firmware/a615_zap.mdt:$(TARGET_COPY_OUT_VENDOR)/firmware/a615_zap.mdt \
    $(LOCAL_PATH)/prebuilts/firmware/a619_gmu.bin:$(TARGET_COPY_OUT_VENDOR)/firmware/a619_gmu.bin \
    $(LOCAL_PATH)/prebuilts/firmware/a620_zap.b00:$(TARGET_COPY_OUT_VENDOR)/firmware/a620_zap.b00 \
    $(LOCAL_PATH)/prebuilts/firmware/a620_zap.b01:$(TARGET_COPY_OUT_VENDOR)/firmware/a620_zap.b01 \
    $(LOCAL_PATH)/prebuilts/firmware/a620_zap.b02:$(TARGET_COPY_OUT_VENDOR)/firmware/a620_zap.b02 \
    $(LOCAL_PATH)/prebuilts/firmware/a620_zap.elf:$(TARGET_COPY_OUT_VENDOR)/firmware/a620_zap.elf \
    $(LOCAL_PATH)/prebuilts/firmware/a620_zap.mdt:$(TARGET_COPY_OUT_VENDOR)/firmware/a620_zap.mdt \
    $(LOCAL_PATH)/prebuilts/firmware/a630_sqe.fw:$(TARGET_COPY_OUT_VENDOR)/firmware/a630_sqe.fw \
    $(LOCAL_PATH)/prebuilts/firmware/a650_gmu.bin:$(TARGET_COPY_OUT_VENDOR)/firmware/a650_gmu.bin \
    $(LOCAL_PATH)/prebuilts/firmware/a650_sqe.fw:$(TARGET_COPY_OUT_VENDOR)/firmware/a650_sqe.fw \
    $(LOCAL_PATH)/prebuilts/firmware/a650_zap.b00:$(TARGET_COPY_OUT_VENDOR)/firmware/a650_zap.b00 \
    $(LOCAL_PATH)/prebuilts/firmware/a650_zap.b01:$(TARGET_COPY_OUT_VENDOR)/firmware/a650_zap.b01 \
    $(LOCAL_PATH)/prebuilts/firmware/a650_zap.b02:$(TARGET_COPY_OUT_VENDOR)/firmware/a650_zap.b02 \
    $(LOCAL_PATH)/prebuilts/firmware/a650_zap.elf:$(TARGET_COPY_OUT_VENDOR)/firmware/a650_zap.elf \
    $(LOCAL_PATH)/prebuilts/firmware/a650_zap.mdt:$(TARGET_COPY_OUT_VENDOR)/firmware/a650_zap.mdt \
    $(LOCAL_PATH)/prebuilts/firmware/hx_criteria.csv:$(TARGET_COPY_OUT_VENDOR)/firmware/hx_criteria.csv

# VINTF fragments
PRODUCT_PACKAGES += \
    vendor.xiaomi.hardware.touchfeature@1.0_manifest \
    vendor.xiaomi.hardware.citsensorservice@1.1_manifest \
    vendor.xiaomi.hardware.displayfeature@1.0_manifest

# Permissions
PRODUCT_COPY_FILES += \
    frameworks/native/data/etc/tablet_core_hardware.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/tablet_core_hardware.xml

# 2-pane layout
PRODUCT_PACKAGES += \
    androidx.window.extensions

# Default zram size property (0 = off); lets init expand
# ${persist.sys.zram.size_mb} for the zram-config service even before it is set.
PRODUCT_SYSTEM_PROPERTIES += persist.sys.zram.size_mb=0

# Shipping API level
PRODUCT_SHIPPING_API_LEVEL := 31

# Soong namespaces
PRODUCT_SOONG_NAMESPACES += \
    $(LOCAL_PATH)

# Inherit from vendor blobs
$(call inherit-product, vendor/xiaomi/dagu/dagu-vendor.mk)
