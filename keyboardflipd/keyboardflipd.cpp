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

#include <android-base/logging.h>
#include <hidl/HidlTransportSupport.h>
#include "IKeyboardNanoapp.h"

#include <cstdio>
#include <string>

using android::sp;
using android::hardware::Return;
using android::hardware::Void;
using android::hardware::hidl_vec;
using vendor::xiaomi::hardware::keyboardnanoapp::V1_0::IKeyboardNanoapp;
using vendor::xiaomi::hardware::keyboardnanoapp::V1_0::INanoappCallback;

namespace {

class NanoappCallback : public INanoappCallback {
  public:
    Return<void> dataReceive(const hidl_vec<uint8_t>& data) override {
        std::string hex;
        char buf[8];
        for (uint8_t b : data) {
            snprintf(buf, sizeof(buf), "%02x ", b);
            hex += buf;
        }
        LOG(INFO) << "dataReceive: " << hex;
        return Void();
    }

    Return<void> errorReceive(int32_t err) override {
        LOG(INFO) << "errorReceive: " << err;
        return Void();
    }
};

}  // namespace

int main() {
    android::hardware::configureRpcThreadpool(1, true /* callerWillJoin */);

    sp<IKeyboardNanoapp> service = IKeyboardNanoapp::getService();
    if (service == nullptr) {
        LOG(ERROR) << "Failed to get IKeyboardNanoapp service";
        return 1;
    }

    sp<NanoappCallback> callback = new NanoappCallback();
    int32_t result = service->setCallback(callback);
    LOG(INFO) << "setCallback result: " << result << ", waiting for data...";

    android::hardware::joinRpcThreadpool();
    return 0;
}
