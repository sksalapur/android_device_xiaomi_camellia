#
# Copyright (C) 2026 The LineageOS Project
# Copyright (C) 2026 cristidclxvi
# Copyright (C) 2026 Project Infinity X
#
# SPDX-License-Identifier: Apache-2.0
#

# Inherit from those products. Most specific first.
# core_64_bit.mk, not core_64_bit_only.mk: a 64-bit primary zygote with a
# 32-bit secondary, matching stock's ro.zygote=zygote64_32, so armeabi-v7a
# apps install and run.
TARGET_SUPPORTS_OMX_SERVICE := false

$(call inherit-product, $(SRC_TARGET_DIR)/product/core_64_bit.mk)
$(call inherit-product, $(SRC_TARGET_DIR)/product/full_base_telephony.mk)

# Project Infinity X flags
WITH_GAPPS ?= true
INFINITY_BUILD_TYPE := UNOFFICIAL
INFINITY_MAINTAINER := sksalapur

# Inherit from device makefile.
$(call inherit-product, device/xiaomi/camellia/device.mk)

# Inherit common Project Infinity X stuff.
$(call inherit-product, vendor/infinity/config/common_full_phone.mk)

# Device identifier (matches stock SKU detection: ro.boot.product.hardware.sku)
PRODUCT_NAME := infinity_camellia
PRODUCT_DEVICE := camellia
PRODUCT_MANUFACTURER := Xiaomi
PRODUCT_BRAND := Redmi
PRODUCT_MODEL := M2103K19C

PRODUCT_GMS_CLIENTID_BASE := android-xiaomi

PRODUCT_SYSTEM_PROPERTIES += \
    ro.infinity.soc="MediaTek Dimensity 700 (MT6833)" \
    ro.infinity.camera="48MP + 2MP + 2MP / 8MP"

PRODUCT_BUILD_PROP_OVERRIDES += \
    BuildDesc="camellia-user 13 TP1A.220624.014 V14.0.6.0.TKSMIXM release-keys" \
    BuildFingerprint=Redmi/camellia/camellia:13/TP1A.220624.014/V14.0.6.0.TKSMIXM:user/release-keys \
    DeviceProduct=$(PRODUCT_DEVICE)

PRODUCT_OTA_ENFORCE_VINTF_KERNEL_REQUIREMENTS := false
PRODUCT_ENABLE_UFFD_GC := false
