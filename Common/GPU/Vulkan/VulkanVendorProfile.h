#pragma once

#include <cstdint>
#include "Common/GPU/Vulkan/VulkanLoader.h"

namespace VulkanVendor {

enum class Architecture : uint8_t {
	Unknown = 0,
	TBDR,      // Mali, PowerVR, Apple, Adreno (tile-based)
	IMR,       // Desktop NVIDIA, AMD, Intel
};

// Lightweight capability/policy profile inspired by llama.cpp (ggml-vulkan) vendor isolation.
// Each vendor backend fills this struct in Common/GPU/Vulkan/Vendors/.
struct Profile {
	const char *vendorName = "unknown";
	Architecture arch = Architecture::Unknown;
	bool isFastForTexScaling = false;
	bool preferDeadStoreElim = false;
	bool supportsPipelineVRS = false;
	uint32_t vrsMaxRasterSamples = 0;
	bool preferFP16Compute = false;
	// Adreno kernel driver workaround: 0 disables forced mid-frame FlushSync splitting.
	size_t maxStepsPerSubmit = 1000;
	// Older Mali drivers required matching depth/stencil load actions.
	bool needsDepthStencilLoadMatch = false;
	// Disable per-sample shading with MSAA when proven prohibitively costly or broken.
	bool disableSampleRateShading = false;
};

}  // namespace VulkanVendor
