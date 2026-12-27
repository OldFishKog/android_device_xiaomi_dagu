/*
 * Copyright (C) 2026 The LineageOS Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#ifndef HIDL_GENERATED_VENDOR_XIAOMI_HARDWARE_KEYBOARDNANOAPP_V1_0_IKEYBOARDNANOAPP_H
#define HIDL_GENERATED_VENDOR_XIAOMI_HARDWARE_KEYBOARDNANOAPP_V1_0_IKEYBOARDNANOAPP_H

#include <android/hidl/base/1.0/IBase.h>
#include <hidl/HidlSupport.h>
#include <hidl/MQDescriptor.h>
#include <hidl/Status.h>
#include <utils/NativeHandle.h>
#include <utils/misc.h>

#include <string>

namespace vendor {
namespace xiaomi {
namespace hardware {
namespace keyboardnanoapp {
namespace V1_0 {

struct INanoappCallback;

struct INanoappCallback : public ::android::hidl::base::V1_0::IBase {
    typedef ::android::hardware::details::i_tag _hidl_tag;

    static const char* descriptor;

    virtual bool isRemote() const override { return false; }

    virtual ::android::hardware::Return<void> dataReceive(
            const ::android::hardware::hidl_vec<uint8_t>& data) = 0;

    virtual ::android::hardware::Return<void> errorReceive(int32_t err) = 0;

    static ::android::sp<INanoappCallback> getService(
            const std::string& serviceName = "default", bool getStub = false);
};

struct IKeyboardNanoapp : public ::android::hidl::base::V1_0::IBase {
    typedef ::android::hardware::details::i_tag _hidl_tag;

    static const char* descriptor;

    virtual bool isRemote() const override { return false; }

    virtual ::android::hardware::Return<int32_t> setCallback(
            const ::android::sp<INanoappCallback>& callback) = 0;

    static ::android::sp<IKeyboardNanoapp> getService(
            const std::string& serviceName = "default", bool getStub = false);
};

}  // namespace V1_0
}  // namespace keyboardnanoapp
}  // namespace hardware
}  // namespace xiaomi
}  // namespace vendor

#endif  // HIDL_GENERATED_VENDOR_XIAOMI_HARDWARE_KEYBOARDNANOAPP_V1_0_IKEYBOARDNANOAPP_H
