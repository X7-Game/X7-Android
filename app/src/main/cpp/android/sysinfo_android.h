// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * sysinfo_android - the real device's facts and the system language, for
 * the About page and the language setting. Everything Android's Build,
 * Display, PackageManager and /sys, /proc say; called from the frontend's
 * own thread (the JNI env is attached on first use by jnu_env()).
 */
#ifndef X7_SYSINFO_ANDROID_H
#define X7_SYSINFO_ANDROID_H

#include <stddef.h>

/* The system locale: lowercase language ("zh", "pt") and country ("TW",
 * "BR"). From the activity's configuration, java.util.Locale as fallback. */
void sysinfo_android_locale(char *lang, size_t ln, char *country, size_t cn);

/* Build.MODEL and Build.MANUFACTURER */
void sysinfo_android_names(char *model, size_t mn, char *maker, size_t mk);
/* the device's name: the one given in Android's settings
 * (Settings.Global.DEVICE_NAME), else Build.MODEL */
void sysinfo_android_device_name(char *dst, size_t n);

/* Chipset maker and model: Build.SOC_MANUFACTURER/SOC_MODEL on API 31+,
 * else Build.HARDWARE, else /proc/cpuinfo's Hardware line. Empty when
 * unknown. */
void sysinfo_android_chipset(char *maker, size_t mn, char *model, size_t mo);

/* Build.VERSION.RELEASE ("14"), SDK_INT (*sdk), SECURITY_PATCH, and the
 * build number (Build.DISPLAY, else Build.ID) */
void sysinfo_android_android(char *rel, size_t rn, int *sdk,
			     char *patch, size_t pn,
			     char *build_no, size_t bn);

/* CPU cores and the highest cpuinfo_max_freq in MHz (0 when unknown) */
void sysinfo_android_cpu(int *cores, int *max_mhz);

/* uname's machine ("aarch64") */
void sysinfo_android_arch(char *dst, size_t n);

/* Screen resolution in pixels and refresh rate in Hz (0 when unknown) */
void sysinfo_android_display(int *w, int *h, float *hz);

#endif
