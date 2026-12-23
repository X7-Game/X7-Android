# X7 Android's native library: the X7 Game frontend (x7/, the console's
# sources built with X7_ANDROID) and the platform layer (android/).
cmake_minimum_required(VERSION 3.22.1)
project(x7game C)

set(X7 ${CMAKE_CURRENT_SOURCE_DIR}/x7)
set(PLAT ${CMAKE_CURRENT_SOURCE_DIR}/android)
set(REPO ${CMAKE_CURRENT_SOURCE_DIR}/../../../..)
set(GEN ${CMAKE_CURRENT_BINARY_DIR}/gen)

# The frontend's sources: the Makefile's SOURCES, read from it so the two
# never differ, without the console's screen and buttons (fb.c, input.c:
# android/ has them)
file(READ ${X7}/Makefile MK)
string(FIND "${MK}" "SOURCES = " S0)
string(FIND "${MK}" "OBJS = " S1)
math(EXPR SLEN "${S1} - ${S0}")
string(SUBSTRING "${MK}" ${S0} ${SLEN} SRC_TEXT)
string(REGEX MATCHALL "[a-z0-9_]+\\.c" SRC_LIST "${SRC_TEXT}")
# the console's framebuffer, evdev input, x7-thumb helper and Linux ports:
# Android has its own; its USB transfer and its one speaker's mono mixing:
# Android does both itself
list(REMOVE_ITEM SRC_LIST fb.c input.c thumb.c ports.c usbxfer.c audiomono.c)
# (the File Manager, a program of its own there, is a part of the app)
list(APPEND SRC_LIST arcadedb.c appsdroid.c x7files.c fileops.c x7ui_core.c)
list(TRANSFORM SRC_LIST PREPEND ${X7}/)

# ScreenScraper developer credentials: passed from Gradle (environment
# SS_DEV_ID / SS_DEV_PASSWORD) into a generated header in the build dir.
# They are never committed or printed; empty disables the ScreenScraper
# source (the others still work).
set(SS_DEV_ID "" CACHE STRING "ScreenScraper developer id")
set(SS_DEV_PASSWORD "" CACHE STRING "ScreenScraper developer password")
function(ss_c_escape out in)
	string(REPLACE "\\" "\\\\" t "${in}")
	string(REPLACE "\"" "\\\"" t "${t}")
	string(REPLACE "\n" "" t "${t}")
	string(REPLACE "\r" "" t "${t}")
	set(${out} "${t}" PARENT_SCOPE)
endfunction()
# whether they are there (never their values)
if(SS_DEV_ID AND SS_DEV_PASSWORD)
	message(STATUS "ScreenScraper: developer key present")
	set(SS_KEY_PRESENT 1)
else()
	message(STATUS "ScreenScraper: no developer key (the source is off)")
	set(SS_KEY_PRESENT 0)
endif()
ss_c_escape(SS_ID_C "${SS_DEV_ID}")
ss_c_escape(SS_PW_C "${SS_DEV_PASSWORD}")
file(MAKE_DIRECTORY ${GEN})
configure_file(${CMAKE_CURRENT_SOURCE_DIR}/scraper_credentials.h.in
	${GEN}/scraper_credentials.h @ONLY)

# the translation tables (tools/i18n/gen.py), as the Makefile makes them
find_package(Python3 REQUIRED COMPONENTS Interpreter)
file(GLOB I18N_TSV ${REPO}/assets/i18n/*.tsv)
add_custom_command(
	OUTPUT ${GEN}/i18n_data.h
	COMMAND ${CMAKE_COMMAND} -E make_directory ${GEN}
	COMMAND Python3::Interpreter -B ${REPO}/tools/i18n/gen.py
		${REPO}/assets/i18n ${GEN}/i18n_data.h
	DEPENDS ${I18N_TSV} ${REPO}/tools/i18n/gen.py
	COMMENT "i18n_data.h")
set_source_files_properties(${X7}/i18n.c PROPERTIES
	OBJECT_DEPENDS ${GEN}/i18n_data.h)

# native_app_glue, its entry point renamed: android/plat.c's wraps it
set(GLUE ${ANDROID_NDK}/sources/android/native_app_glue)
add_library(native_app_glue STATIC ${GLUE}/android_native_app_glue.c)
target_include_directories(native_app_glue PUBLIC ${GLUE})
target_compile_definitions(native_app_glue PRIVATE
	ANativeActivity_onCreate=glue_ANativeActivity_onCreate)

add_library(x7game SHARED
	${SRC_LIST}
	${X7}/scraper.c
	${X7}/scraper_db.c
	${X7}/scraper_fit.c
	${X7}/scraper_hash.c
	${X7}/scraper_json.c
	${X7}/scraper_match.c
	${X7}/scraper_page.c
	${X7}/scraper_stream.c
	${X7}/scraper_tgdb.c
	${PLAT}/plat.c
	${PLAT}/jnu.c
	${PLAT}/http_android.c
	${PLAT}/image_android.c
	${PLAT}/fb_android.c
	${PLAT}/input_android.c
	${PLAT}/emu_android.c
	${PLAT}/display_android.c
	${PLAT}/hwmon_android.c
	${PLAT}/apps_android.c
	${PLAT}/sysinfo_android.c
	${PLAT}/perm_android.c
	${PLAT}/thumb_android.c
	${PLAT}/words_android.c
	${PLAT}/ports_android.c
	${X7}/setup.c)
target_include_directories(x7game PRIVATE ${X7} ${PLAT} ${GEN})
target_compile_definitions(x7game PRIVATE X7_ANDROID)
# main.c's main() is the frontend's: the platform calls it
set_source_files_properties(${X7}/main.c PROPERTIES
	COMPILE_DEFINITIONS main=x7_main)
# the console's flags: fast float maths that keeps NaN and infinity
# (the Makefile says why)
target_compile_options(x7game PRIVATE -std=gnu11 -O2 -ffast-math
	-fno-finite-math-only -Wall -Wextra -Wno-unused-parameter
	-Wno-sign-compare -Wno-missing-field-initializers)
target_link_libraries(x7game native_app_glue android log aaudio jnigraphics m)

# The "asan" build type's test build (app/build.gradle.kts): never set by
# the normal builds, which are unchanged.
option(X7_ASAN "AddressSanitizer (the asan build type)" OFF)
option(X7_TEST_SAFE "destructive and outward actions are logged no-ops (the asan build type)" OFF)
if(X7_ASAN)
	message(STATUS "X7_ASAN: AddressSanitizer on")
	target_compile_options(x7game PRIVATE -fsanitize=address -fno-omit-frame-pointer)
	target_compile_options(native_app_glue PRIVATE -fsanitize=address -fno-omit-frame-pointer)
	target_link_options(x7game PRIVATE -fsanitize=address -fno-omit-frame-pointer)
endif()
if(X7_TEST_SAFE)
	message(STATUS "X7_TEST_SAFE: destructive and outward actions are no-ops")
	target_sources(x7game PRIVATE ${PLAT}/test_safe.c)
	target_compile_definitions(x7game PRIVATE X7_TEST_SAFE)
	# test_safe.h: plat_log() and the guard's log line, in every file
	target_compile_options(x7game PRIVATE -include ${PLAT}/test_safe.h)
	# every file-changing libc call goes through test_safe.c: on the shared
	# storage (/storage, /sdcard) it is refused and logged
	foreach(fn fopen freopen open openat creat unlink unlinkat rmdir rename
		   renameat remove mkdir mkdirat truncate symlink link)
		target_link_options(x7game PRIVATE -Wl,--wrap=${fn})
	endforeach()
endif()
# the glue's entry point must stay; 16 KB pages (Android 15+)
target_link_options(x7game PRIVATE
	-u ANativeActivity_onCreate
	-Wl,-z,max-page-size=16384
	-Wl,--gc-sections)
