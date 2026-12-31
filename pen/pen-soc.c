/*
 * pen-soc: publish Xiaomi Smart Pen (stylus) battery state to system properties.
 *
 * Reads the IDT P9418 wireless-charger sysfs:
 *   /sys/class/power_supply/idt/reverse_pen_soc    pen state of charge (0..100; 255 = invalid)
 *   /sys/class/power_supply/idt/reverse_chg_hall4  1 = pen attached (magnetic charger)
 *   /sys/class/power_supply/idt/reverse_chg_mode   1 = reverse wireless charging active
 * and mirrors it into:
 *   persist.sys.pen_soc      0..100 (-1 = unknown)
 *   persist.sys.pen_present  0/1  (pen attached to charger)
 *   persist.sys.pen_charging 0/1  (charging pen)
 *
 * Polls every 5s and only writes properties when the value changes.
 */

#define LOG_TAG "pen-soc"

#include <android/log.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/system_properties.h>
#include <unistd.h>

#define IDT_SYSFS "/sys/class/power_supply/idt"
#define POLL_INTERVAL_SEC 5

static int read_int(const char *name, int def) {
    char path[256], buf[32];
    snprintf(path, sizeof(path), "%s/%s", IDT_SYSFS, name);
    int fd = open(path, O_RDONLY | O_CLOEXEC);
    if (fd < 0) return def;
    ssize_t n = read(fd, buf, sizeof(buf) - 1);
    int saved = errno;
    close(fd);
    if (n <= 0) {
        if (saved != ENOENT) {
            __android_log_print(ANDROID_LOG_WARN, LOG_TAG, "read %s failed: %s", path,
                                strerror(saved));
        }
        return def;
    }
    buf[n] = '\0';
    return atoi(buf);
}

static void publish(const char *key, int val, int *last) {
    if (*last == val) return;
    char v[16];
    snprintf(v, sizeof(v), "%d", val);
    int ret = __system_property_set(key, v);
    __android_log_print(ret == 0 ? ANDROID_LOG_INFO : ANDROID_LOG_WARN, LOG_TAG,
                        "set %s=%s ret=%d", key, v, ret);
    if (ret == 0) *last = val;
}

int main(void) {
    int last_soc = -2, last_present = -2, last_charging = -2;

    __android_log_print(ANDROID_LOG_INFO, LOG_TAG, "pen-soc daemon started");

    for (;;) {
        int raw = read_int("reverse_pen_soc", 255);
        int soc = (raw >= 0 && raw <= 100) ? raw : -1;
        int hall = read_int("reverse_chg_hall4", 0);
        int rev = read_int("reverse_chg_mode", 0);
        int present = (hall == 1) ? 1 : 0;
        int charging = (hall == 1 || rev != 0) ? 1 : 0;

        publish("persist.sys.pen_soc", soc, &last_soc);
        publish("persist.sys.pen_present", present, &last_present);
        publish("persist.sys.pen_charging", charging, &last_charging);

        sleep(POLL_INTERVAL_SEC);
    }
    return 0;
}
