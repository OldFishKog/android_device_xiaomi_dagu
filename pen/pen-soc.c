/*
 * pen-soc: publish Xiaomi Smart Pen (stylus) state to system properties.
 *
 * Sources:
 *   /sys/class/power_supply/idt/reverse_pen_soc    pen state of charge (0..100; 255 = invalid)
 *   /sys/class/power_supply/idt/reverse_chg_hall4  1 = pen attached (magnetic charger)
 *   /sys/class/power_supply/idt/reverse_chg_mode   1 = reverse wireless charging active
 *   /dev/input/eventN (himax-stylus)               BTN_TOUCH = pen tip touching the screen
 * Published properties:
 *   persist.sys.pen_soc       0..100 (-1 = unknown)
 *   persist.sys.pen_present   0/1  (pen attached to charger)
 *   persist.sys.pen_charging  0/1  (charging pen)
 *   persist.sys.pen_touching  0/1  (pen tip in contact with the screen)
 */

#define LOG_TAG "pen-soc"

#include <android/log.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/input.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/system_properties.h>
#include <unistd.h>

#define IDT_SYSFS "/sys/class/power_supply/idt"
#define POLL_INTERVAL_SEC 5
#define STYLUS_INPUT_NAME "himax-stylus"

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

/* Locate the himax stylus input device (re-scanned when it is not present yet). */
static int find_stylus_event(char *path, size_t len) {
    for (int i = 0; i < 32; i++) {
        char namepath[128], name[64];
        snprintf(namepath, sizeof(namepath), "/sys/class/input/event%d/device/name", i);
        FILE *f = fopen(namepath, "re");
        if (!f) continue;
        char *ok = fgets(name, sizeof(name), f);
        fclose(f);
        if (!ok) continue;
        if (strncmp(name, STYLUS_INPUT_NAME, sizeof(STYLUS_INPUT_NAME) - 1) == 0) {
            snprintf(path, len, "/dev/input/event%d", i);
            return 0;
        }
    }
    return -1;
}

static void *touch_thread(void *arg) {
    int last = -1;
    (void)arg;
    for (;;) {
        char path[64];
        if (find_stylus_event(path, sizeof(path)) != 0) {
            sleep(3);
            continue;
        }
        int fd = open(path, O_RDONLY | O_CLOEXEC);
        if (fd < 0) {
            sleep(2);
            continue;
        }
        __android_log_print(ANDROID_LOG_INFO, LOG_TAG, "watching %s for pen contact", path);
        struct input_event ev;
        for (;;) {
            ssize_t n = read(fd, &ev, sizeof(ev));
            if (n != (ssize_t)sizeof(ev)) break;
            if (ev.type == EV_KEY && ev.code == BTN_TOUCH) {
                int touching = ev.value ? 1 : 0;
                if (touching != last) {
                    last = touching;
                    publish("persist.sys.pen_touching", touching, &last);
                }
            }
        }
        close(fd);
        sleep(2);
    }
    return NULL;
}

int main(void) {
    int last_soc = -2, last_present = -2, last_charging = -2, last_touching = -2;
    int last_known_soc = -1;
    char prev[16];
    pthread_t th;

    __android_log_print(ANDROID_LOG_INFO, LOG_TAG, "pen-soc daemon started");

    // Carry the last known state over reboots: the IDT driver resets its
    // "last valid pen soc" to 0 on boot until the pen is attached again.
    if (__system_property_get("persist.sys.pen_soc", prev) > 0) {
        int v = atoi(prev);
        // 0 means "unknown" here (see IDT semantics below); only 1..100 is a real value
        if (v > 0 && v <= 100) last_known_soc = v;
    }
    __android_log_print(ANDROID_LOG_INFO, LOG_TAG, "last known soc: %d", last_known_soc);

    publish("persist.sys.pen_touching", 0, &last_touching);
    if (pthread_create(&th, NULL, touch_thread, NULL) == 0) {
        pthread_detach(th);
    } else {
        __android_log_print(ANDROID_LOG_WARN, LOG_TAG, "touch thread failed to start");
    }

    for (;;) {
        int raw = read_int("reverse_pen_soc", 255);
        int hall = read_int("reverse_chg_hall4", 0);
        int rev = read_int("reverse_chg_mode", 0);
        int present = (hall == 1) ? 1 : 0;
        int charging = (hall == 1 || rev != 0) ? 1 : 0;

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
