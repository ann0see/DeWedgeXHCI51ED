// SPDX-FileCopyrightText: 2026 ann0see
// SPDX-License-Identifier: GPL-3.0-or-later
//
// DeWedgeXHCI51ED - set bit 15 of cap+0x81d8 on matching Intel PCH xHCI.
// AI-generated code (DeepSeek), no warranty; intentionally small for external auditability.

#include <IOKit/IOLib.h>
#include <IOKit/IOMemoryDescriptor.h>
#include <IOKit/IOService.h>
#include <IOKit/pci/IOPCIDevice.h>
#include <libkern/OSByteOrder.h>
#include <libkern/c++/OSData.h>

#ifndef DEWEDGE_VENDOR_ID
#define DEWEDGE_VENDOR_ID 0x8086
#endif
#ifndef DEWEDGE_DEVICE_ID
#define DEWEDGE_DEVICE_ID 0x51ed
#endif

// Vendor xHCI register to modify and the bit that must be set.
// Assumed based on research, not confirmed: bit 15 is prefetch-related.
static constexpr uint32_t kVendorRegisterOffset = 0x81d8;
static constexpr uint32_t kWorkaroundBit = 0x8000;
static constexpr uint32_t kVendorId = DEWEDGE_VENDOR_ID;
static constexpr uint32_t kDeviceId = DEWEDGE_DEVICE_ID;

class DeWedgeXHCI51ED : public IOService {
	OSDeclareDefaultStructors(DeWedgeXHCI51ED)
public:
	bool start(IOService *provider) override;
};

OSDefineMetaClassAndStructors(DeWedgeXHCI51ED, IOService)

// Check that the PCI device under the xHCI provider has the expected IDs.
static bool pciPropertyMatches(IOPCIDevice *pci, const char *key, uint32_t expected) {
	OSData *data = OSDynamicCast(OSData, pci->getProperty(key));
	if (!data || data->getLength() < sizeof(uint32_t)) {
		return false;
	}
	const void *bytes = data->getBytesNoCopy();
	if (!bytes) {
		return false;
	}
	uint32_t actual;
	__builtin_memcpy(&actual, bytes, sizeof(actual));
	return actual == expected;
}

// Map the controller MMIO range and set the bit, verifying the readback.
static bool setWorkaroundBit(IOService *provider) {
	IOPCIDevice *pci = OSDynamicCast(IOPCIDevice, provider);
	if (!pci || !pciPropertyMatches(pci, "vendor-id", kVendorId) || !pciPropertyMatches(pci, "device-id", kDeviceId)) {
		return false;
	}

	// BAR0 exposes the xHCI capability registers used by this workaround.
	pci->setMemoryEnable(true);
	IOMemoryMap *map = pci->mapDeviceMemoryWithRegister(kIOPCIConfigBaseAddress0);
	if (!map) {
		return false;
	}
	volatile void *mmio = (volatile void *)map->getVirtualAddress();
	if (!mmio || map->getLength() < kVendorRegisterOffset + sizeof(uint32_t)) {
		map->release();
		return false;
	}

	// 0xffffffff means the register could not be read.
	uint32_t oldValue = OSReadLittleInt32(mmio, kVendorRegisterOffset);
	if (oldValue == 0xffffffffu) {
		map->release();
		return false;
	}
	uint32_t newValue = oldValue | kWorkaroundBit;
	OSWriteLittleInt32(mmio, kVendorRegisterOffset, newValue);
	// Ensure the write reaches the device before reading it back.
	OSSynchronizeIO();
	uint32_t readback = OSReadLittleInt32(mmio, kVendorRegisterOffset);
	map->release();

	// Readback proves the bit stuck instead of trusting the write blindly.
	bool verified = (readback & kWorkaroundBit) != 0;
	IOLog("DeWedgeXHCI51ED: %04x:%04x cap+0x81d8 old=0x%08x new=0x%08x readback=0x%08x verified=%d\n", kVendorId, kDeviceId, oldValue, newValue, readback, verified ? 1 : 0);
	return verified;
}

bool DeWedgeXHCI51ED::start(IOService *provider) {
	if (!IOService::start(provider)) {
		return false;
	}
	bool ok = setWorkaroundBit(provider);
	provider->setProperty("DeWedgeStatus", ok ? "ok" : "failed");
	if (!ok) {
		IOLog("DeWedgeXHCI51ED: setup failed\n");
		// Balance the successful super::start call before failing.
		IOService::stop(provider);
		return false;
	}
	return true;
}
