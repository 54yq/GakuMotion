// SPDX-License-Identifier: MIT
#include "GkRecordingPose.inl"
namespace
{
	template<class Function>
	GakuStatus WithRecordingCore(void* context, Function function)
	{
		if (!context) return GAKU_E_INVALID_ARGUMENT;
		auto& core = *static_cast<Core*>(context);
		std::lock_guard guard(core.stateMutex);
		return function(core);
	}

	GakuStatus PublishRecordingClock()
	{
		static const GakuMotionClockServiceV1 service{
			GAKU_MOTION_CLOCK_VERSION, sizeof(GakuMotionClockServiceV1), &Core::Instance(),
			[](void* ctx, GakuMotionClockSnapshotV1* out) -> GakuStatus {
				if (!out) return GAKU_E_INVALID_ARGUMENT;
				if (out->structSize < sizeof(*out)) return GAKU_E_SIZE;
				return WithRecordingCore(ctx, [&](Core& core) {
					const auto& player = core.player;
					const bool active = recording.active && recording.generation == core.loadedMotionGeneration;
					*out = {};
					out->abiVersion = GAKU_MOTION_CLOCK_VERSION;
					out->structSize = sizeof(*out);
					out->runMode = active ? GAKUMOTION_RUN_RECORDING : GAKUMOTION_RUN_REALTIME;
					out->configuredSource = active ? GAKUMOTION_CLOCK_FIXED_STEP : static_cast<uint32_t>(player.clockConfig.source);
					out->effectiveSource = active ? GAKUMOTION_CLOCK_FIXED_STEP :
						static_cast<uint32_t>(player.effectiveClock);
					out->lastStepDeltaSeconds = active ? recording.lastDelta
						: (player.state == PlaybackState::Playing ? player.lastClockDelta : 0.0);
					out->playbackState = static_cast<uint32_t>(player.state);
					out->fpsNumerator = recording.lease ? recording.numerator : player.clockConfig.fixedFrameRate.numerator;
					out->fpsDenominator = recording.lease ? recording.denominator : player.clockConfig.fixedFrameRate.denominator;
					out->currentTimeSeconds = player.currentTime;
					out->timelineDurationSeconds = player.TimelineDuration();
					out->fixedFrameIndex = active ? static_cast<int64_t>(recording.frame) : 0;
					out->waitingForRenderComplete = active && recording.waiting;
					out->evaluatedFrameSerial = evaluatedRecordingSerial;
					out->leaseId = recording.lease;
					out->audioOffsetSeconds = player.timing.audio.offsetSeconds;
					out->audioSpeed = player.timing.audio.speed;
					out->playbackSpeed = active ? 1.0f : player.playbackSpeedMultiplier;
					out->musicVolume = player.muted ? 0.0f : player.musicVolume;
					out->hasAudio = player.audioSourceDuration > 0 && !player.muted;
					snprintf(out->leaseOwner, sizeof(out->leaseOwner), "%s", recording.owner.c_str());
					if (out->hasAudio)
						snprintf(out->audioFilePath, sizeof(out->audioFilePath), "%s", player.AudioPath().c_str());
					if (core.currentMotionIndex >= 0 && static_cast<size_t>(core.currentMotionIndex) < core.motions.size())
						snprintf(out->trackTitle, sizeof(out->trackTitle), "%s", core.motions[core.currentMotionIndex].title.c_str());
					const auto effect = out->hasAudio && g_audioPlugin.Available() ?
						g_audioPlugin.ActivePresetId() : std::string("off");
					snprintf(out->activeAudioEffectId, sizeof(out->activeAudioEffectId), "%s", effect.c_str());
					return GAKU_OK;
				});
			},
			[](void*, uint32_t) -> GakuStatus { return GAKU_E_UNAVAILABLE; },
			[](void* ctx, uint32_t source, uint32_t num, uint32_t den) -> GakuStatus {
				if (source > GAKUMOTION_CLOCK_EXTERNAL) return GAKU_E_INVALID_ARGUMENT;
				if (source > GAKUMOTION_CLOCK_ENGINE_DELTA) return GAKU_E_UNAVAILABLE;
				return WithRecordingCore(ctx, [&](Core& core) {
					if (recording.lease || recording.touched) return GAKU_E_CONFLICT;
					core.player.ConfigureRealtimeClock(false, source == GAKUMOTION_CLOCK_ENGINE_DELTA);
					if (num && den) core.player.clockConfig.fixedFrameRate = {num, den};
					return GAKU_OK;
				});
			},
			[](void* ctx, const char* owner, uint32_t num, uint32_t den, uint64_t* id) -> GakuStatus {
				if (!owner || !*owner || !id || !num || !den || double(num) / den > 240 ||
					double(num) / den < 1) return GAKU_E_INVALID_ARGUMENT;
				*id = 0;
				return WithRecordingCore(ctx, [&](Core&) {
					if (recording.lease || recording.touched) return GAKU_E_CONFLICT;
					recording = {};
					recording.lease = ++nextRecordingLease;
					recording.numerator = num;
					recording.denominator = den;
					recording.owner.assign(owner, strnlen(owner, 63));
					*id = recording.lease;
					return GAKU_OK;
				});
			},
			[](void* ctx, uint64_t id) -> GakuStatus {
				return WithRecordingCore(ctx, [&](Core&) {
					if (!id || id != recording.lease) return GAKU_E_CONFLICT;
					recording.lease = 0;
					recording.active = recording.waiting = recording.prepared = false;
					return GAKU_OK;
				});
			},
			[](void* ctx, uint64_t id, double start) -> GakuStatus {
				if (!std::isfinite(start) || start < 0) return GAKU_E_INVALID_ARGUMENT;
				return WithRecordingCore(ctx, [&](Core& core) {
					if (!id || id != recording.lease || recording.active || recording.touched) return GAKU_E_CONFLICT;
					const double duration = core.player.TimelineDuration();
					if (!core.InjectionAllowed() || core.captureSuspended || core.player.state == PlaybackState::Stopped ||
						core.player.scrubbing || !core.player.controller.targetActor || start >= duration)
						return GAKU_E_UNAVAILABLE;
					recording.generation = core.loadedMotionGeneration;
					recording.start = start;
					recording.duration = duration;
					recording.frame = 0;
					recording.lastDelta = 0;
					recording.active = true;
					return GAKU_OK;
				});
			},
			[](void* ctx, uint64_t id) -> GakuStatus {
				return WithRecordingCore(ctx, [&](Core&) {
					if (!id || id != recording.lease) return GAKU_E_CONFLICT;
					recording.active = recording.waiting = recording.prepared = false;
					return GAKU_OK;
				});
			},
			[](void* ctx, uint64_t id, uint64_t serial, uint32_t count) -> GakuStatus {
				if (count != 1) return GAKU_E_INVALID_ARGUMENT;
				return WithRecordingCore(ctx, [&](Core&) {
					return ConfirmRecordingFrame(id, serial) ? GAKU_OK : GAKU_E_CONFLICT;
				});
			},
			[](void* ctx) -> GakuStatus {
				return WithRecordingCore(ctx, [](Core&) { ++captureDepth; return GAKU_OK; });
			},
			[](void* ctx) -> GakuStatus {
				return WithRecordingCore(ctx, [](Core&) {
					if (!captureDepth) return GAKU_E_CONFLICT;
					--captureDepth;
					return GAKU_OK;
				});
			}
		};
		auto& host = GakuMotion::host::api;
		return host.registerService(host.hostContext, GAKU_SERVICE_MOTION_CLOCK, sizeof(service), &service);
	}
	GakuStatus PublishCaptureStageState()
	{
		static const GakuMotionStageStateServiceV1 service{
			GAKU_MOTION_STAGE_STATE_VERSION, sizeof(GakuMotionStageStateServiceV1), &Core::Instance(),
			[](void* ctx, GakuMotionStageStateV1* out) -> GakuStatus {
				if (!out) return GAKU_E_INVALID_ARGUMENT;
				if (out->structSize < sizeof(*out)) return GAKU_E_SIZE;
				return WithRecordingCore(ctx, [&](Core& core) {
					std::lock_guard stageLock(core.stageManager.stageMutex);
					const auto& stage = core.stageManager.settings;
					*out = {};
					out->abiVersion = GAKU_MOTION_STAGE_STATE_VERSION;
					out->structSize = sizeof(*out);
					out->sceneAllowed = core.InjectionAllowed();
					out->injectionActive = out->sceneAllowed && !core.captureSuspended;
					out->overrideCameraClear = stage.overrideCameraClear;
					out->greenScreenActive = out->injectionActive && stage.greenScreenActive && stage.overrideCameraClear;
					out->hideBackground = stage.hideBackground;
					std::copy_n(stage.greenScreenColor, 4, out->greenScreenColor);
					return GAKU_OK;
				});
			}
		};
		auto& host = GakuMotion::host::api;
		return host.registerService(host.hostContext, GAKU_SERVICE_MOTION_STAGE_STATE, sizeof(service), &service);
	}
}
