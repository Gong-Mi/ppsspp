# Mali Vulkan Optimization Baseline (`exp/mali-vulkan-opt`)

Reference device for this branch:
- SoC / GPU: Dimensity 9500 / **Mali-G1-Ultra MC12** (`vendorID=0x13b5`, `deviceID=0xe8800010`)
- Driver / OS: Arm proprietary Vulkan **1.3.305**, Android 17 (API 37)
- Base commit: `7b0f55fd7b` (`upstream/master`)

This branch consolidates the Mali-specific and TBDR-relevant experiments so they can be compared side-by-side against a Qualcomm **Adreno** baseline before deciding what belongs in a vendor-neutral GPU optimization framework.

## Included Patches

| Patch / Branch | Commit | Files | Purpose |
|---|---|---|---|
| `fix/vulkan-mali-g1-device-id` | `32cf8de659` | `VulkanContext.cpp` | Fix Mali-G1-Ultra misclassified as `SLOW` by reading Arm GPU ID major fields |
| `perf/vulkan-dead-store-elim` | `8e5984174d` | `VulkanQueueRunner.cpp` | Conservative backward dead-store elimination (`STORE -> DONT_CARE`) in `PreprocessSteps` |
| `exp/vulkan-vrs-2x2` | `b27f1a3e47` | `VulkanLoader.h`, `VulkanContext.h/cpp` | Capability-gated `VK_KHR_fragment_shading_rate` (`pipelineFragmentShadingRate`) + `SupportsPipelineVRS()` |
| `exp/nnedi3-single-fp16` | `8f73a9f45e` | `assets/shaders/tex_nnedi3_4x_single_fp16.csh` | Experimental pure-FP16 variant of NNEDI3 Single 4x (default FP32 shader unchanged) |

## Measured Results on Mali-G1-Ultra MC12

### 1. Dead-store elimination (`STORE_OP_STORE` vs `STORE_OP_DONT_CARE`)
Standalone ART Vulkan microbenchmark at **2880×1632 (6x)**, `RGBA8 + D24S8`:
- 4x MSAA: `CLEAR + DONT_CARE` **0.764 ms** vs `CLEAR + STORE` **9.726 ms** / `LOAD + STORE` **5.517 ms** (7.2×–12.7×)
- 8x MSAA: `CLEAR + DONT_CARE` **1.214 ms** vs `CLEAR + STORE` **5.661 ms** / `LOAD + STORE` **8.566 ms** (4.7×–7.1×)
- SAO (`NPJH50701`) 6x + 8x MSAA intro ABBA smoke: all 4 runs stable at ~30 fps (`p50 ~33.36 ms`, `errors=0`).

### 2. Pipeline VRS (`VK_KHR_fragment_shading_rate`)
- Hardware limit: `maxFragmentSize=4x4`, `maxFragmentShadingRateRasterizationSamples=SAMPLE_COUNT_4_BIT` (unavailable at 8x MSAA).
- Heavy fragment shader (64× sin ALU) at **2880×1632**:
  - 1x: `VRS 1x1` **4.130 ms** → `VRS 2x2` **1.651 ms** (**2.50×**), `VRS 4x4` 2.108 ms
  - 4x MSAA + resolve: `VRS 1x1` **5.385 ms** → `VRS 2x2` **1.657 ms** (**3.25×**), `VRS 4x4` 1.661 ms
  - 8x MSAA (no VRS): 5.172 ms

### 3. NNEDI3 Single 4x: FP32 vs Pure FP16 (`256×256 → 1024×1024`)
| Variant | `TLS / Spill` | `Arith / CVT` | `Load Store` | GPU p50 | `<= 1 LSB` | `mean_abs` | `max_abs` |
|---|---:|---:|---:|---:|---:|---:|---:|
| `ORIG_FP32_PACKED` | `120 / 116 B` | `20,545 / 10,259` | `624.38` | `64.3–65.3 ms` | baseline | baseline | baseline |
| `TRUE_FP16` (`8f73a9f45e`) | **`88 / 84 B`** | **`16,845 / 7,107`** | **`384.62`** | **`47.672 ms` (1.37×)** | `97.59%` | `0.301` | `10 / 255` |
| `MIXED_FP16_FP32` (rejected) | `888 / 886 B` | `17,112 / 7,182` | `2,908.00` | `97.738 ms` (0.66×) | `99.95%` | `0.180` | `2 / 255` |

- `spirv-dis` verified `TRUE_FP16` has 0 `%float` constants, 0 `%float` dots, and only 2 `OpFConvert` calls (input/output boundaries).
- Multi-pass `TexNNEDI3NNS16_4x` remains **13.537 ms** (`WLS=0 B`), still 3.5× faster than `TRUE_FP16` Single 4x.

## Comparison Template for Qualcomm Adreno

Fill in the same measurements on Adreno to separate universal vs vendor-specific optimizations:

| Metric | Mali-G1-Ultra MC12 | Adreno (TBD) | Universal? |
|---|---|---|---|
| `CLEAR+DONT_CARE` vs `LOAD+STORE` (4x/8x MSAA) | 0.76 vs 5.52 / 1.21 vs 8.57 ms | _TBD_ | Expected yes (TBDR/FlexRender) |
| `VRS` `maxFragmentShadingRateRasterizationSamples` | `4` (4x MSAA) | _TBD_ | Gate by limit |
| `VRS 2x2` heavy FS speedup (4x MSAA) | **3.25×** | _TBD_ | Capability-gated opt-in |
| NNEDI3 Single 4x FP32 vs FP16 speedup | **1.37×** (65.3 → 47.7 ms) | _TBD_ | Gate by `shaderFloat16` + bench |
| NNEDI3 Multi 4x vs Single 4x | Multi 5.25× faster | _TBD_ | Architecture-dependent |
