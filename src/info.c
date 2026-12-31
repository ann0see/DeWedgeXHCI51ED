// SPDX-FileCopyrightText: 2026 ann0see
// SPDX-License-Identifier: GPL-3.0-or-later
#include <mach/kmod.h>
#include <mach/mach_types.h>

kern_return_t DeWedgeXHCI51ED_kern_start(kmod_info_t *ki, void *data) {
	return KERN_SUCCESS;
}

kern_return_t DeWedgeXHCI51ED_kern_stop(kmod_info_t *ki, void *data) {
	return KERN_SUCCESS;
}

// Keep this version in sync with CFBundleVersion in Info.plist.
__attribute__((visibility("default"))) KMOD_EXPLICIT_DECL(com.ann0see.DeWedgeXHCI51ED, "1.0.0", DeWedgeXHCI51ED_kern_start, DeWedgeXHCI51ED_kern_stop)

__private_extern__ kmod_start_func_t *_realmain = 0;
__private_extern__ kmod_stop_func_t *_antimain = 0;
__private_extern__ int _kext_apple_cc = __APPLE_CC__;
