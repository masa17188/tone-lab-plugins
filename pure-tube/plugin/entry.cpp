// Copyright (c) 2026 Marcus17. MIT licence.
#include "controller.h"
#include "processor.h"
#include "public.sdk/source/main/pluginfactory.h"
#include "version.h"

BEGIN_FACTORY_DEF(PLUGIN_VENDOR, PLUGIN_URL, "")
	DEF_CLASS2(INLINE_UID_FROM_FUID(puretube::kProcessorUID), PClassInfo::kManyInstances, kVstAudioEffectClass, PLUGIN_NAME, Vst::kDistributable, "Fx|Distortion|Stereo", FULL_VERSION_STR, kVstVersionString, puretube::Processor::create)
	DEF_CLASS2(INLINE_UID_FROM_FUID(puretube::kControllerUID), PClassInfo::kManyInstances, kVstComponentControllerClass, PLUGIN_NAME " Controller", 0, "", FULL_VERSION_STR, kVstVersionString, puretube::Controller::create)
END_FACTORY
