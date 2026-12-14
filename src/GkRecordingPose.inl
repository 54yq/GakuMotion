// SPDX-License-Identifier: MIT
namespace
{
	using GakuMotion::Core;
	using GakuMotion::PlaybackState;

	struct RecordingSession
	{
		uint64_t lease{};
		uint64_t generation{};
		uint32_t numerator{}, denominator{};
		std::string owner;
		bool active{}, waiting{}, touched{}, prepared{};
		uint64_t frame{};
		double start{}, duration{}, lastDelta{};
		float originalTime{};
		PlaybackState originalState{};
	};

	RecordingSession recording;
	uint64_t nextRecordingLease{};
	uint64_t evaluatedRecordingSerial{};
	unsigned captureDepth{};

	void ResetRecording()
	{
		recording = {};
		captureDepth = 0;
	}

	bool PrepareRecordingPose(Core& core, bool newFrame, float& delta)
	{
		auto& player = core.player;
		if (recording.generation != core.loadedMotionGeneration ||
			(recording.touched && player.state != PlaybackState::Paused && player.state != PlaybackState::Preview))
		{
			recording.active = false;
			recording.touched = false;
		}
		if (!recording.active)
		{
			if (recording.touched)
			{
				recording.touched = false;
				player.Seek(recording.originalTime);
				if (recording.originalState == PlaybackState::Playing) player.Resume();
			}
			return captureDepth != 0;
		}
		if (!recording.touched)
		{
			recording.touched = true;
			recording.originalTime = player.currentTime;
			recording.originalState = player.state;
			player.Pause();
			player.Seek(static_cast<float>(recording.start));
		}
		if (newFrame && !recording.waiting && captureDepth == 0)
		{
			const double step = static_cast<double>(recording.denominator) / recording.numerator;
			player.currentTime = static_cast<float>(recording.start + static_cast<double>(recording.frame) * step);
			recording.prepared = true;
			recording.lastDelta = recording.frame ? step : 0.0;
			delta = static_cast<float>(recording.lastDelta);
		}
		else delta = 0.0f;
		return true;
	}

	void FinishRecordingPose(Core& core)
	{
		if (!recording.active || !recording.prepared || recording.waiting || captureDepth != 0 || !core.InjectionAllowed()) return;
		const auto binding = core.player.controller.bindings.find(core.player.controller.targetActor);
		if (binding == core.player.controller.bindings.end() || !binding->second.bindPoseCaptured ||
			binding->second.boundBoneCount == 0) return;
		recording.prepared = false;
		recording.waiting = true;
		++evaluatedRecordingSerial;
	}

	bool ConfirmRecordingFrame(uint64_t lease, uint64_t serial)
	{
		if (!lease || lease != recording.lease || !recording.active || !recording.waiting ||
			serial != evaluatedRecordingSerial) return false;
		++recording.frame;
		recording.waiting = false;
		if (recording.start + static_cast<double>(recording.frame) * recording.denominator /
			recording.numerator >= recording.duration) recording.active = false;
		return true;
	}
}
