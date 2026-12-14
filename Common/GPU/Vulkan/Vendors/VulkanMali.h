#pragma once

#include "Common/GPU/Vulkan/VulkanVendorProfile.h"

namespace VulkanVendor::Mali {

struct DeviceInputs {
	uint32_t apiVersion = 0;
	uint32_t driverVersion = 0;
	VkDriverId driverID = (VkDriverId)0;
	uint32_t deviceID = 0;
	const char *deviceName = "";
	bool hasPipelineVRS = false;
	uint32_t vrsMaxRasterSamples = 0;
	bool hasShaderFloat16 = false;
};

// True if the Arm proprietary GPU ID matches Mali-G1-Ultra (arch major 14, product major 0).
bool IsMaliG1Ultra(const DeviceInputs &in);

// Resolves Mali-specific performance classification and optimization flags.
Profile BuildProfile(const DeviceInputs &in);

// Emits a structured one-line profile log for cross-vendor comparison (Mali vs Adreno).
void LogProfile(const DeviceInputs &in, const Profile &profile);

}  // namespace VulkanVendor::Mali
