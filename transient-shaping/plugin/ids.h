// Copyright (c) 2026 Marcus17. MIT licence.
#pragma once
#include "../../common/params.h"
#include "pluginterfaces/base/funknown.h"
#include "pluginterfaces/vst/vsttypes.h"

namespace shaping {

static const Steinberg::FUID kProcessorUID(0xAE954EFE, 0x321D43B3, 0x912AE102, 0x3C49B72D);
static const Steinberg::FUID kControllerUID(0xE3E84731, 0x0D8E41D5, 0xB767D2F1, 0x81497320);

// new ones only at the end: saved settings count on the order
enum ParamId : Steinberg::Vst::ParamID { kAmount, kOutput, kListen, kBypassed, kSaved, kLift = 100, kPeak = 110 };  // kLift: one for each band

inline constexpr tonelab::Range kRange[kSaved] = {{-5, 5, 2, 10, 1}, {-12, 0, -4, 0, 2}, {0, 1, 0, 1, 1}, {0, 1, 0, 1, 1}};
inline constexpr tonelab::Range kLiftRange = {-14, 14, 0, 0, 10}, kPeakRange = {-60, 20, -60, 0, 10};  // dB, for the display

}  // namespace shaping
