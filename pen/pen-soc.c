/*
 * pen-soc: publish Xiaomi Smart Pen (stylus) state to system properties.
 *
 * Sources:
 *   /sys/class/power_supply/idt/reverse_pen_soc    pen state of charge (0..100; 255 = invalid)
 *   /sys/class/power_supply/idt/reverse_chg_hall3  pen-dock hall sensor (active low: 0 = attached)
 *   /sys/class/power_supply/idt/reverse_chg_hall4  pen-dock hall sensor (active low: 0 = attached)
 *   /sys/class/power_supply/idt/reverse_chg_mode   1 = reverse wireless charging active
 * Published properties:
 *   persist.sys.pen_soc       0..100 (-1 = unknown)
 *   persist.sys.pen_present   0/1  (pen attached to the tablet's side charging contacts)
 *   persist.sys.pen_charging  0/1  (reverse wireless charging active)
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

static void publish(const char *key, int val, int *last) {
    if (*last == val) return;
    char v[16];
    snprintf(v, sizeof(v), "%d", val);
    int ret = __system_property_set(key, v);
    __android_log_print(ret == 0 ? ANDROID_LOG_INFO : ANDROID_LOG_WARN, LOG_TAG,
                        "set %s=%s ret=%d", key, v, ret);
    if (ret == 0) *last = val;
}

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

int main(void) {
    int last_soc = -2, last_present = -2, last_charging = -2;
    int last_known_soc = -1;
    char prev[16];

    __android_log_print(ANDROID_LOG_INFO, LOG_TAG, "pen-soc daemon started");

    // Carry the last known state over reboots: the IDT driver resets its
    // "last valid pen soc" to 0 on boot until the pen is attached again.
    if (__system_property_get("persist.sys.pen_soc", prev) > 0) {
        int v = atoi(prev);
        // 0 means "unknown" here (see IDT semantics below); only 1..100 is a real value
        if (v > 0 && v <= 100) last_known_soc = v;
    }
    __android_log_print(ANDROID_LOG_INFO, LOG_TAG, "last known soc: %d", last_known_soc);

    for (;;) {
        int raw = read_int("reverse_pen_soc", 255);
        int hall3 = read_int("reverse_chg_hall3", 1);
        int hall4 = read_int("reverse_chg_hall4", 1);
        int rev = read_int("reverse_chg_mode", 0);
        // Both pen-dock hall sensors are active low: 0 = pen attached to the
        // tablet's charging contacts (see idtp9220_hall3/4_irq_handler).
        int present = (hall3 == 0 || hall4 == 0) ? 1 : 0;
        int charging = (rev != 0) ? 1 : 0;

        // IDT semantics: while attached/charging the value is the live pen SOC
        // (0..100, 255 = invalid); when detached the kernel reports its
        // last-valid value, which is 0 when nothing was seen since boot
        // (i.e. unknown), so keep our last known value in that case.
        int soc;
        if (raw >= 0 && raw <= 100) {
            if (!charging && raw == 0) {
                soc = last_known_soc;
            } else {
                soc = raw;
                last_known_soc = raw;
            }
        } else {
            soc = last_known_soc;
        }

        publish("persist.sys.pen_soc", soc, &last_soc);
        publish("persist.sys.pen_present", present, &last_present);
        publish("persist.sys.pen_charging", charging, &last_charging);

        sleep(POLL_INTERVAL_SEC);
    }
    return 0;
}
