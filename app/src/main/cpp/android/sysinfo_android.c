// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * sysinfo_android - see sysinfo_android.h.
 */
#define _GNU_SOURCE
#include <android/configuration.h>
#include <android_native_app_glue.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/utsname.h>
#include <unistd.h>

#include "jnu.h"
#include "plat.h"
#include "sysinfo_android.h"

/* a static String field of class cls; "" when it cannot be read */
static void bstr(JNIEnv *e, const char *cls, const char *name,
		 char *dst, size_t n)
{
	jclass c;
	jfieldID f;

	if (dst && n)
		dst[0] = 0;
	if (!dst || !n)
		return;
	c = jnu_class(e, cls);
	if (!c)
		return;
	f = (*e)->GetStaticFieldID(e, c, name, "Ljava/lang/String;");
	if (jnu_fail(e, name) || !f)
		return;
	jnu_cstr(e, (*e)->GetStaticObjectField(e, c, f), dst, n);
}

void sysinfo_android_locale(char *lang, size_t ln, char *country, size_t cn)
{
	JNIEnv *e;

	if (lang && ln)
		lang[0] = 0;
	if (country && cn)
		country[0] = 0;
	if (plat_app && plat_app->config) {
		char lb[8] = "", cb[8] = "";

		AConfiguration_getLanguage(plat_app->config, lb);
		AConfiguration_getCountry(plat_app->config, cb);
		lb[2] = 0;	/* two letters and NUL */
		cb[2] = 0;
		if (lang && ln)
			snprintf(lang, ln, "%s", lb);
		if (country && cn)
			snprintf(country, cn, "%s", cb);
	}
	if (lang && ln && !lang[0]) {
		e = jnu_env();
		if (!e || jnu_frame(e, 16))
			return;
		{
			jclass lc = jnu_class(e, "java/util/Locale");
			jmethodID gd = jnu_smethod(e, lc, "getDefault",
						   "()Ljava/util/Locale;");
			jobject l = gd ? (*e)->CallStaticObjectMethod(e, lc,
								      gd) :
					 NULL;

			if (!jnu_fail(e, "locale") && l) {
				jclass oc = (*e)->GetObjectClass(e, l);
				jmethodID gl = jnu_method(e, oc, "getLanguage",
							  "()Ljava/lang/String;");
				jmethodID gc = jnu_method(e, oc, "getCountry",
							  "()Ljava/lang/String;");

				if (gl)
					jnu_cstr(e, (*e)->CallObjectMethod(e, l,
									   gl),
						 lang, ln);
				if (gc && country && cn)
					jnu_cstr(e, (*e)->CallObjectMethod(e, l,
									   gc),
						 country, cn);
			}
		}
		jnu_unframe(e);
	}
}

void sysinfo_android_names(char *model, size_t mn, char *maker, size_t mk)
{
	JNIEnv *e = jnu_env();

	if (model && mn)
		model[0] = 0;
	if (maker && mk)
		maker[0] = 0;
	if (!e || jnu_frame(e, 16))
		return;
	bstr(e, "android/os/Build", "MODEL", model, mn);
	bstr(e, "android/os/Build", "MANUFACTURER", maker, mk);
	jnu_unframe(e);
}

void sysinfo_android_device_name(char *dst, size_t n)
{
	JNIEnv *e = jnu_env();

	if (!dst || !n)
		return;
	dst[0] = 0;
	if (!e || jnu_frame(e, 16))
		return;
	{
		/* the name the user gave the device (Settings > About:
		 * Settings.Global.DEVICE_NAME) */
		jclass g = jnu_class(e, "android/provider/Settings$Global");
		jmethodID m = g ? jnu_smethod(e, g, "getString",
			"(Landroid/content/ContentResolver;Ljava/lang/String;)"
			"Ljava/lang/String;") : NULL;
		jobject r = m ? jnu_resolver(e) : NULL;
		jstring s = r ? (*e)->CallStaticObjectMethod(e, g, m, r,
				jnu_str(e, "device_name")) : NULL;

		if (jnu_fail(e, "device_name") || !s || jnu_cstr(e, s, dst, n))
			dst[0] = 0;
	}
	if (!dst[0])
		bstr(e, "android/os/Build", "MODEL", dst, n);
	jnu_unframe(e);
}
/* the Hardware line of /proc/cpuinfo, "" when there is none */
static void cpuinfo_hardware(char *dst, size_t n)
{
	char line[256];
	FILE *f;

	if (dst && n)
		dst[0] = 0;
	if (!dst || !n)
		return;
	f = fopen("/proc/cpuinfo", "re");
	if (!f)
		return;
	while (fgets(line, sizeof(line), f)) {
		char *s;

		line[strcspn(line, "\r\n")] = 0;
		if (strncmp(line, "Hardware", 8) &&
		    strncmp(line, "model name", 10))
			continue;
		s = strchr(line, ':');
		if (!s)
			continue;
		s++;
		while (*s == ' ' || *s == '\t')
			s++;
		if (*s) {
			snprintf(dst, n, "%s", s);
			break;
		}
	}
	fclose(f);
}

void sysinfo_android_chipset(char *maker, size_t mn, char *model, size_t mo)
{
	JNIEnv *e = jnu_env();
	char hw[64] = "";

	if (maker && mn)
		maker[0] = 0;
	if (model && mo)
		model[0] = 0;
	if (e && !jnu_frame(e, 16)) {
		if (plat_sdk() >= 31) {
			bstr(e, "android/os/Build", "SOC_MANUFACTURER",
			     maker, mn);
			bstr(e, "android/os/Build", "SOC_MODEL", model, mo);
		}
		bstr(e, "android/os/Build", "HARDWARE", hw, sizeof(hw));
		jnu_unframe(e);
	}
	if (model && mo && !model[0] && hw[0])
		snprintf(model, mo, "%s", hw);
	if (model && mo && !model[0])
		cpuinfo_hardware(model, mo);
}

void sysinfo_android_android(char *rel, size_t rn, int *sdk,
			     char *patch, size_t pn,
			     char *build_no, size_t bn)
{
	JNIEnv *e = jnu_env();

	if (rel && rn)
		rel[0] = 0;
	if (patch && pn)
		patch[0] = 0;
	if (build_no && bn)
		build_no[0] = 0;
	if (sdk)
		*sdk = plat_sdk();
	if (!e || jnu_frame(e, 24))
		return;
	bstr(e, "android/os/Build$VERSION", "RELEASE", rel, rn);
	bstr(e, "android/os/Build$VERSION", "SECURITY_PATCH", patch, pn);
	bstr(e, "android/os/Build", "DISPLAY", build_no, bn);
	if (build_no && bn && !build_no[0])
		bstr(e, "android/os/Build", "ID", build_no, bn);
	jnu_unframe(e);
}

void sysinfo_android_cpu(int *cores, int *max_mhz)
{
	DIR *d = opendir("/sys/devices/system/cpu");
	struct dirent *de;
	int n = 0, khz = 0;

	if (cores)
		*cores = 0;
	if (max_mhz)
		*max_mhz = 0;
	if (d) {
		while ((de = readdir(d))) {
			const char *nm = de->d_name;
			char p[128], buf[64];
			FILE *f;

			if (strncmp(nm, "cpu", 3) || !nm[3] ||
			    strspn(nm + 3, "0123456789") != strlen(nm + 3))
				continue;
			n++;
			snprintf(p, sizeof(p), "/sys/devices/system/cpu/%s/"
				 "cpufreq/cpuinfo_max_freq", nm);
			f = fopen(p, "re");
			if (!f) {
				snprintf(p, sizeof(p), "/sys/devices/system/"
					 "cpu/%s/cpufreq/scaling_max_freq",
					 nm);
				f = fopen(p, "re");
			}
			if (f) {
				if (fgets(buf, sizeof(buf), f)) {
					int v = atoi(buf);

					if (v > khz)
						khz = v;
				}
				fclose(f);
			}
		}
		closedir(d);
	}
	if (!n) {
		long c = sysconf(_SC_NPROCESSORS_CONF);

		n = c > 0 ? (int)c : 1;
	}
	if (cores)
		*cores = n;
	if (max_mhz)
		*max_mhz = khz > 0 ? (khz + 500) / 1000 : 0;
}

void sysinfo_android_arch(char *dst, size_t n)
{
	struct utsname u;

	if (!dst || !n)
		return;
	if (uname(&u) == 0)
		snprintf(dst, n, "%s", u.machine);
	else
		dst[0] = 0;
}

void sysinfo_android_display(int *w, int *h, float *hz)
{
	JNIEnv *e = jnu_env();
	jobject dm, dpy, mode;
	jclass c;
	jmethodID m;

	if (w)
		*w = 0;
	if (h)
		*h = 0;
	if (hz)
		*hz = 0;
	if (!e || jnu_frame(e, 24))
		return;
	dm = jnu_service(e, "display");
	if (dm) {
		c = (*e)->GetObjectClass(e, dm);
		m = jnu_method(e, c, "getDisplay", "(I)Landroid/view/Display;");
		dpy = m ? (*e)->CallObjectMethod(e, dm, m, 0) : NULL;
		if (!jnu_fail(e, "display") && dpy) {
			jclass dc = (*e)->GetObjectClass(e, dpy);

			m = jnu_method(e, dc, "getMode",
				       "()Landroid/view/Display$Mode;");
			mode = m ? (*e)->CallObjectMethod(e, dpy, m) : NULL;
			if (!jnu_fail(e, "display mode") && mode) {
				jclass mc = (*e)->GetObjectClass(e, mode);
				jmethodID pw = jnu_method(e, mc,
					"getPhysicalWidth", "()I");
				jmethodID ph = jnu_method(e, mc,
					"getPhysicalHeight", "()I");
				jmethodID rr = jnu_method(e, mc,
					"getRefreshRate", "()F");

				if (pw && w)
					*w = (*e)->CallIntMethod(e, mode, pw);
				if (ph && h)
					*h = (*e)->CallIntMethod(e, mode, ph);
				if (rr && hz)
					*hz = (*e)->CallFloatMethod(e, mode,
								    rr);
				jnu_fail(e, "display metrics");
			}
		}
	}
	jnu_unframe(e);
}
