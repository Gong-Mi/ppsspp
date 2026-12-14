#include "Common/GPU/Vulkan/Vendors/VulkanMali.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "Common/Log.h"

namespace VulkanVendor::Mali {

bool IsMaliG1Ultra(const DeviceInputs &in) {
	if (in.apiVersion < VK_API_VERSION_1_2)
		return false;
	if (in.driverID != VK_DRIVER_ID_ARM_PROPRIETARY)
		return false;
	// 32-bit Arm GPU ID layout: architecture major (bits 31:28) == 14, product major (bits 19:16) == 0.
	return ((in.deviceID >> 16) & 0xF00F) == 0xE000;
}

static bool ParseMaliNameIsFast(const char *deviceName) {
	if (!deviceName)
		return false;
	if (!strncmp(deviceName, "Mali-G", 6)) {
		char *endPtr = nullptr;
		long model = strtol(deviceName + 6, &endPtr, 10);
		return model >= 72;
	}
	return false;
}

Profile BuildProfile(const DeviceInputs &in) {
	Profile p{};
	p.vendorName = "ARM-Mali";
	p.arch = Architecture::TBDR;
	p.isFastForTexScaling = IsMaliG1Ultra(in) || ParseMaliNameIsFast(in.deviceName);
	// On Mali TBDR, avoiding STORE_OP_STORE for dead attachments saves substantial DRAM bandwidth.
	p.preferDeadStoreElim = true;
	p.supportsPipelineVRS = in.hasPipelineVRS;
	p.vrsMaxRasterSamples = in.vrsMaxRasterSamples;
	// Pure FP16 NNEDI3 Single 4x measured 1.37x faster on Mali-G1-Ultra when shaderFloat16 is available.
	p.preferFP16Compute = in.hasShaderFloat16;
	// Mali does not hit the Adreno ENOMEM contiguous-submit kernel bug (1500 passes verified in 1 submit).
	p.maxStepsPerSubmit = 0;
	// Older Mali drivers needed matching depth/stencil load actions; verified unnecessary on r54+ (0x3600000+).
	uint32_t maliMajor = VK_API_VERSION_MAJOR(in.driverVersion);
	p.needsDepthStencilLoadMatch = (maliMajor < 54);
	// ART bench on Mali-G1-Ultra MC12 measured sampleRateShading=ON 2.14x slower (4x MSAA) / 2.93x slower (8x MSAA).
	p.disableSampleRateShading = true;
	return p;
}

void LogProfile(const DeviceInputs &in, const Profile &p) {
	INFO_LOG(Log::G3D,
		"VULKAN_VENDOR_PROFILE vendor=%s arch=TBDR api=%u.%u.%u driverID=%d driverVer=0x%x deviceID=0x%08x fast=%d dead_store=%d vrs=%d vrs_max=0x%x fp16=%d max_steps=%zu ds_match=%d srs_off=%d",
		p.vendorName,
		VK_VERSION_MAJOR(in.apiVersion), VK_VERSION_MINOR(in.apiVersion), VK_VERSION_PATCH(in.apiVersion),
		(int)in.driverID, in.driverVersion, in.deviceID,
		(int)p.isFastForTexScaling, (int)p.preferDeadStoreElim,
		(int)p.supportsPipelineVRS, p.vrsMaxRasterSamples, (int)p.preferFP16Compute,
		p.maxStepsPerSubmit, (int)p.needsDepthStencilLoadMatch, (int)p.disableSampleRateShading);
}

}  // namespace VulkanVendor::Mali
