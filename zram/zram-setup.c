/*
 * Copyright (C) 2026 The PixelOS Project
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

/*
 * zram-setup: (re)configure /dev/block/zram0 as swap from a system property.
 *
 * Reads persist.sys.zram.size_mb (set from Settings > Developer options >
 * "ZRAM swap size") and applies it immediately:
 *   - 0      -> disable zram (swapoff + reset)
 *   - N > 0  -> enable zram with N MB (swapoff, reset, set lz4/streams,
 *               set disksize, write swap header, swapon)
 *
 * Runs as root from init (service zram-config, domain zram_config) and is
 * triggered both on boot (persist property + boot_completed) and whenever the
 * property changes, so the Settings toggle takes effect without a reboot.
 */

#define LOG_TAG "zram-setup"

#include <android/log.h>
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/swap.h>
#include <sys/system_properties.h>
#include <sys/types.h>
#include <unistd.h>

#define ZRAM_DEV    "/dev/block/zram0"
#define ZRAM_SYSFS  "/sys/block/zram0"
#define PROP_SIZE   "persist.sys.zram.size_mb"
#define MAX_SIZE_MB 8192
#define PAGE_SIZE_  4096

static int write_str(const char *path, const char *val) {
    int fd = open(path, O_WRONLY | O_CLOEXEC);
    if (fd < 0) {
        __android_log_print(ANDROID_LOG_WARN, LOG_TAG, "open(%s) failed: %s",
                            path, strerror(errno));
        return -1;
    }
    const size_t len = strlen(val);
    ssize_t n = write(fd, val, len);
    int saved = errno;
    close(fd);
    if (n != (ssize_t)len) {
        __android_log_print(ANDROID_LOG_WARN, LOG_TAG, "write(%s, %s) failed: %s",
                            path, val, strerror(saved));
        return -1;
    }
    return 0;
}

static long read_long(const char *path) {
    char buf[32] = {0};
    int fd = open(path, O_RDONLY | O_CLOEXEC);
    if (fd < 0) return -1;
    ssize_t n = read(fd, buf, sizeof(buf) - 1);
    close(fd);
    if (n <= 0) return -1;
    return strtol(buf, NULL, 10);
}

static void fill_uuid(uint8_t *uuid) {
    int fd = open("/dev/urandom", O_RDONLY | O_CLOEXEC);
    if (fd >= 0) {
        if (read(fd, uuid, 16) != 16) memset(uuid, 0, 16);
        close(fd);
    } else {
        memset(uuid, 0, 16);
    }
    /* RFC 4122 version 4 UUID bits. */
    uuid[6] = (uint8_t)((uuid[6] & 0x0f) | 0x40);
    uuid[8] = (uint8_t)((uuid[8] & 0x3f) | 0x80);
}

/*
 * Write a minimal Linux swap header onto ZRAM_DEV (same layout as mkswap(8)/
 * toybox mkswap): version/last_page/nr_badpages/uuid/label at offset 1024 and
 * the "SWAPSPACE2" magic at the end of the first page.
 */
static int format_swap(uint64_t size_bytes) {
    const unsigned int pagesize = PAGE_SIZE_;
    if (size_bytes < 2 * pagesize) return -1;
    const uint32_t last_page = (uint32_t)(size_bytes / pagesize - 1);

    uint32_t hdr[129];
    memset(hdr, 0, sizeof(hdr));
    hdr[0] = 1; /* SWAP_VERSION */
    hdr[1] = last_page;
    hdr[2] = 0; /* nr_badpages */
    fill_uuid((uint8_t *)&hdr[3]);
    memcpy(&hdr[7], "zram0", 5);

    int fd = open(ZRAM_DEV, O_RDWR | O_CLOEXEC);
    if (fd < 0) {
        __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, "open(%s) failed: %s",
                            ZRAM_DEV, strerror(errno));
        return -1;
    }
    int ret = 0;
    if (pwrite(fd, hdr, sizeof(hdr), 1024) != (ssize_t)sizeof(hdr)) {
        __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, "swap header write failed: %s",
                            strerror(errno));
        ret = -1;
    } else if (pwrite(fd, "SWAPSPACE2", 10, pagesize - 10) != 10) {
        __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, "swap magic write failed: %s",
                            strerror(errno));
        ret = -1;
    }
    if (ret == 0 && fsync(fd) != 0) {
        __android_log_print(ANDROID_LOG_WARN, LOG_TAG, "fsync(%s) failed: %s",
                            ZRAM_DEV, strerror(errno));
    }
    close(fd);
    return ret;
}

int main(void) {
    char prop[PROP_VALUE_MAX] = "0";
    const int plen = __system_property_get(PROP_SIZE, prop);
    long size_mb = (plen > 0) ? strtol(prop, NULL, 10) : 0;
    if (size_mb < 0) size_mb = 0;
    if (size_mb > MAX_SIZE_MB) size_mb = MAX_SIZE_MB;
    const uint64_t size_bytes = (uint64_t)size_mb * 1024ULL * 1024ULL;

    __android_log_print(ANDROID_LOG_INFO, LOG_TAG,
                        "requested %ld MB, current disksize=%ld", size_mb,
                        read_long(ZRAM_SYSFS "/disksize"));

    /* Tear down whatever is there: swapoff (EINVAL/ENOENT = no swap, fine) + reset. */
    if (swapoff(ZRAM_DEV) != 0 && errno != EINVAL && errno != ENOENT) {
        __android_log_print(ANDROID_LOG_WARN, LOG_TAG, "swapoff failed: %s",
                            strerror(errno));
    }
    write_str(ZRAM_SYSFS "/reset", "1");

    if (size_mb == 0) {
        __android_log_print(ANDROID_LOG_INFO, LOG_TAG, "zram disabled");
        return 0;
    }

    /* Best effort tuning (same values the vendor rc used to write). */
    write_str(ZRAM_SYSFS "/comp_algorithm", "lz4");
    write_str(ZRAM_SYSFS "/max_comp_streams", "8");

    char disksize[32];
    snprintf(disksize, sizeof(disksize), "%llu", (unsigned long long)size_bytes);
    if (write_str(ZRAM_SYSFS "/disksize", disksize) != 0) {
        __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, "failed to set disksize (%s)",
                            disksize);
        return 1;
    }

    if (format_swap(size_bytes) != 0) {
        __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, "failed to write swap header");
        return 1;
    }

    if (swapon(ZRAM_DEV, 0) != 0) {
        __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, "swapon failed: %s",
                            strerror(errno));
        return 1;
    }

    __android_log_print(ANDROID_LOG_INFO, LOG_TAG, "zram enabled: %ld MB", size_mb);
    return 0;
}
