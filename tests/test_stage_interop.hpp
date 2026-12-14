#pragma once

#include "GakuStageMotionInput.h"
#include "GkGmlClient.hpp"
#include "GkStageCleanup.hpp"

namespace StageInteropHarness
{
	inline std::atomic_bool g_runtimeReady{true};
	inline GakuMotion::injection::OwnerSnapshot g_sceneOwner{
		true, 0x1234, 17, true, GakuMotion::injection::OwnerRole::Photography, false};
	inline bool g_activeSceneVerified = true;
	inline std::string g_verifiedOwnerSceneName = "Photography";
	inline bool sceneAllowed = true;
	inline int activeScene = 17;
	namespace SceneOwnerRuntime { inline std::string cachedActiveScene = "Photography"; }
	namespace StageLoader { inline GakuMotion::StageOrphanLedger orphanedStages; }
	bool ProtectionOnUnityThread() { return true; }
	void RefreshProtectedContext(bool) {}
	namespace StudioRuntime
	{
		struct Context
		{
			GakuMotion::injection::OwnerSnapshot owner;
			int activeScene;
			std::string_view activeName;
			bool allowed;
		};
		Context Current() { return {g_sceneOwner, activeScene, SceneOwnerRuntime::cachedActiveScene, sceneAllowed}; }
	}

#include "plugin/GkPluginStageInterop.inl"

	void Test()
	{
		BeginTest("Stage interop transport when Photography is the active scene");
		auto& player = GakuMotion::Core::Instance().player;
		const auto savedState = player.state;
		const auto savedTime = player.currentTime;
		const auto savedFrames = player.clip.total_frames;
		const auto savedTiming = player.timing.motion;
		player.state = GakuMotion::PlaybackState::Playing;
		player.currentTime = 2.5f;
		player.clip.total_frames = 180;
		player.timing.motion = {2.0f, .5f};
		GakuStageMotionInput sample{};
		Check(StageInterop::ReadMotionInput(&sample) && sample.hasMotion && sample.playing &&
			sample.playbackSeconds == 2.5f && sample.sourceSeconds == 4.0f,
			"the verified owning Photography scene publishes transport and track-adjusted time");
		Check(!sample.photography && !sample.session && !sample.ownerScene && !sample.backgroundScene && !sample.primaryActor,
			"transport-only reports no legacy additive background identity or actor pointer");

		sceneAllowed = false;
		Check(StageInterop::ReadMotionInput(&sample) && !sample.hasMotion && !sample.playing && sample.sourceSeconds == 0.f,
			"protected Photography does not publish transport");
		sceneAllowed = true;
		activeScene = 18;
		Check(StageInterop::ReadMotionInput(&sample) && !sample.hasMotion,
			"a non-owning Photography scene does not publish transport");
		SceneOwnerRuntime::cachedActiveScene = "env_3d_adv_studio-01-00-noon";
		Check(StageInterop::ReadMotionInput(&sample) && sample.photography && sample.session &&
			sample.ownerScene == 17 && sample.backgroundScene == 18 && sample.playing,
			"an active additive background still publishes the legacy scene and transport sample");

		// Camera handoff service contract ("gakumotion.camera-handoff")
		auto& core = GakuMotion::Core::Instance();
		const auto savedCamera = core.camera.settings;
		const bool savedOwned = core.camera.owned;
		const bool savedCapturePending = core.camera.captureRestorePending;
		auto vmdSettings = savedCamera;
		vmdSettings.enabled = true;
		vmdSettings.mode = GakuMotion::CameraMode::Track;
		core.ApplyCameraSettings(vmdSettings, false);
		core.camera.owned = true;
		core.camera.captureRestorePending = false;
		Check(StageInterop::ReadMotionInput(&sample) && sample.trackCamera,
			"trackCamera is reported when VMD camera owns the output");

		Check(GakuMotion::StageCameraHandoff::Request(1) == 1u &&
			GakuMotion::StageCameraHandoff::Requested() && !GakuMotion::StageCameraHandoff::IsReleased(),
			"request(1) marks handoff pending until the main-thread sync releases the camera");
		StageInterop::SyncCameraHandoff(core);
		Check(GakuMotion::StageCameraHandoff::IsReleased() == 1u &&
			!core.camera.settings.enabled && !core.camera.owned,
			"SyncCameraHandoff releases Motion camera and confirms release");
		Check(StageInterop::ReadMotionInput(&sample) && !sample.trackCamera,
			"trackCamera clears after camera handoff completes");

		// Re-enabling Motion camera clears any prior Stage handoff latch.
		core.ApplyCameraSettings(vmdSettings, false);
		Check(!GakuMotion::StageCameraHandoff::Requested() && !GakuMotion::StageCameraHandoff::IsReleased(),
			"re-enabling Motion camera clears pending Stage camera handoff");
		GakuMotion::StageCameraHandoff::Request(1);
		StageInterop::SyncCameraHandoff(core);
		Check(GakuMotion::StageCameraHandoff::Request(0) == 1u &&
			!GakuMotion::StageCameraHandoff::Requested() && !GakuMotion::StageCameraHandoff::IsReleased(),
			"request(0) resets camera handoff state");

		core.camera.settings = savedCamera;
		core.camera.owned = savedOwned;
		core.camera.captureRestorePending = savedCapturePending;
		player.state = savedState;
		player.currentTime = savedTime;
		player.clip.total_frames = savedFrames;
		player.timing.motion = savedTiming;
		SceneOwnerRuntime::cachedActiveScene = "Photography";
		activeScene = 17;

		// GakuStageMotionPose / gakumotion.stage-pose/v1 contract
		BeginTest("Stage interop pose ownership across solo, formation, and playback states");
		static_assert(std::is_trivially_copyable_v<GakuStageMotionPose>);
		static_assert(sizeof(void*) != 8 || sizeof(GakuStageMotionPose) == 88);
		static_assert(offsetof(GakuStageMotionPose, abiVersion) == 0);
		static_assert(offsetof(GakuStageMotionPose, structSize) == 4);
		static_assert(offsetof(GakuStageMotionPose, playbackState) == 8);
		static_assert(offsetof(GakuStageMotionPose, drivingActorCount) == 12);
		static_assert(offsetof(GakuStageMotionPose, ownsActorPose) == 16);
		static_assert(offsetof(GakuStageMotionPose, hasMotion) == 17);
		static_assert(offsetof(GakuStageMotionPose, cameraOwned) == 18);
		static_assert(offsetof(GakuStageMotionPose, trackCamera) == 19);
		static_assert(offsetof(GakuStageMotionPose, ownerScene) == 20);
		static_assert(offsetof(GakuStageMotionPose, drivingActors) == 24);
		static_assert(sizeof(GakuStageMotionPoseV1) == 16);

		Check(!StageInterop::ReadMotionPose(nullptr), "ReadMotionPose rejects null output");
		{
			GakuStageMotionPose notReadyPose{};
			notReadyPose.ownsActorPose = 1u;
			notReadyPose.drivingActorCount = 3u;
			notReadyPose.ownerScene = 99;
			g_runtimeReady.store(false, std::memory_order_release);
			Check(!StageInterop::ReadMotionPose(&notReadyPose) &&
				notReadyPose.abiVersion == kGakuStageMotionPoseVersion &&
				notReadyPose.structSize == sizeof(GakuStageMotionPose) &&
				notReadyPose.playbackState == GAKU_STAGE_MOTION_STOPPED &&
				notReadyPose.ownsActorPose == 0u &&
				notReadyPose.drivingActorCount == 0u &&
				notReadyPose.ownerScene == 0,
				"ReadMotionPose initializes output and fails closed when runtime is not ready");
			g_runtimeReady.store(true, std::memory_order_release);
		}

		const auto savedTarget = player.controller.targetActor;
		const auto savedCanDrive = player.controller.fnCanDriveActor;
		const auto savedActorEntries = core.sceneActorRegistry.Entries();
		const auto savedHostApi = GakuMotion::host::api;

		static void* s_blockedActor = nullptr;
		void* actor1 = reinterpret_cast<void*>(0x2001);
		void* actor2 = reinterpret_cast<void*>(0x2002);
		void* actor3 = reinterpret_cast<void*>(0x2003);
		s_blockedActor = nullptr;

		// PublishMotionInput registers gakumotion.stage-pose/v1 alongside stage-input/v1.
		{
			struct RegisteredPose { bool seen{false}; GakuStageMotionPoseV1 table{}; };
			static RegisteredPose s_regPose;
			s_regPose = {};
			GakuMotion::host::api.hostContext = &s_regPose;
			GakuMotion::host::api.registerService = [](void* ctx, const char* name, uint32_t size, const void* table) -> GakuStatus {
				if (ctx && name && std::string_view(name) == kGakuStageMotionPoseService &&
					size == sizeof(GakuStageMotionPoseV1) && table)
				{
					auto* reg = static_cast<RegisteredPose*>(ctx);
					reg->seen = true;
					reg->table = *static_cast<const GakuStageMotionPoseV1*>(table);
				}
				return GAKU_OK;
			};
			Check(StageInterop::PublishMotionInput() == GAKU_OK && s_regPose.seen &&
				s_regPose.table.abiVersion == kGakuStageMotionPoseVersion &&
				s_regPose.table.structSize == sizeof(GakuStageMotionPoseV1) &&
				s_regPose.table.read == StageInterop::ReadMotionPose,
				"PublishMotionInput registers gakumotion.stage-pose/v1");
			GakuMotion::host::api = savedHostApi;
		}

		// Solo mode setup: 1 drivable actor, before any BindActor (bindings.empty()).
		core.PublishSceneActors({{actor1, 201, "hski", "Saki"}});
		player.controller.SetTargetActor(actor1);
		player.controller.fnCanDriveActor = [](void* a) -> bool { return a != nullptr && a != s_blockedActor; };
		player.clip.total_frames = 180;
		core.camera.settings.enabled = true;
		core.camera.settings.mode = GakuMotion::CameraMode::Track;
		core.camera.owned = true;

		GakuStageMotionPose pose{};
		// 1) Stopped with trackCamera ON: ownsActorPose == 0, drivingActorCount == 0
		player.state = GakuMotion::PlaybackState::Stopped;
		player.currentTime = 0.0f;
		Check(StageInterop::ReadMotionPose(&pose) &&
			pose.playbackState == GAKU_STAGE_MOTION_STOPPED &&
			pose.hasMotion == 1u &&
			pose.cameraOwned == 1u &&
			pose.trackCamera == 1u &&
			pose.ownerScene == g_sceneOwner.sceneHandle &&
			pose.ownsActorPose == 0u &&
			pose.drivingActorCount == 0u &&
			pose.drivingActors[0] == nullptr,
			"Stopped leaves ownsActorPose=0 and drivingActorCount=0 even when trackCamera=1");

		// 2) Preview@0.0s before first BindActor: ownsActorPose == 1, drivingActorCount == 1
		player.state = GakuMotion::PlaybackState::Preview;
		player.currentTime = 0.0f;
		Check(player.controller.bindings.empty(), "solo actor has not bound yet before first LateUpdate");
		Check(StageInterop::ReadMotionPose(&pose) &&
			pose.playbackState == GAKU_STAGE_MOTION_PREVIEW &&
			pose.hasMotion == 1u &&
			pose.ownerScene == g_sceneOwner.sceneHandle &&
			pose.ownsActorPose == 1u &&
			pose.drivingActorCount == 1u &&
			pose.drivingActors[0] == actor1,
			"Preview@0.0s claims solo actor pose immediately before first BindActor");

		// 3) Paused@0.0s (trackCamera OFF)
		core.camera.settings.mode = GakuMotion::CameraMode::Hold;
		player.state = GakuMotion::PlaybackState::Paused;
		player.currentTime = 0.0f;
		Check(StageInterop::ReadMotionPose(&pose) &&
			pose.playbackState == GAKU_STAGE_MOTION_PAUSED &&
			pose.cameraOwned == 1u &&
			pose.trackCamera == 0u &&
			pose.ownsActorPose == 1u &&
			pose.drivingActorCount == 1u &&
			pose.drivingActors[0] == actor1,
			"Paused@0.0s with trackCamera=0 owns solo actor pose");

		// 4) Paused@>0.0s (cameraOwned OFF)
		core.camera.owned = false;
		player.state = GakuMotion::PlaybackState::Paused;
		player.currentTime = 1.25f;
		Check(StageInterop::ReadMotionPose(&pose) &&
			pose.playbackState == GAKU_STAGE_MOTION_PAUSED &&
			pose.cameraOwned == 0u &&
			pose.trackCamera == 0u &&
			pose.ownsActorPose == 1u &&
			pose.drivingActorCount == 1u &&
			pose.drivingActors[0] == actor1,
			"Paused@>0.0s with cameraOwned=0 owns solo actor pose");

		// 5) Playing with trackCamera ON and OFF
		core.camera.owned = true;
		core.camera.settings.mode = GakuMotion::CameraMode::Track;
		player.state = GakuMotion::PlaybackState::Playing;
		player.currentTime = 2.5f;
		Check(StageInterop::ReadMotionPose(&pose) &&
			pose.playbackState == GAKU_STAGE_MOTION_PLAYING &&
			pose.cameraOwned == 1u &&
			pose.trackCamera == 1u &&
			pose.ownsActorPose == 1u &&
			pose.drivingActorCount == 1u &&
			pose.drivingActors[0] == actor1,
			"Playing with trackCamera=1 owns solo actor pose");

		core.camera.settings.mode = GakuMotion::CameraMode::Hold;
		Check(StageInterop::ReadMotionPose(&pose) &&
			pose.playbackState == GAKU_STAGE_MOTION_PLAYING &&
			pose.cameraOwned == 1u &&
			pose.trackCamera == 0u &&
			pose.ownsActorPose == 1u &&
			pose.drivingActorCount == 1u &&
			pose.drivingActors[0] == actor1,
			"Playing with trackCamera=0 owns solo actor pose");

		// 6) Non-drivable solo actor -> ownsActorPose == 0
		s_blockedActor = actor1;
		Check(StageInterop::ReadMotionPose(&pose) &&
			pose.playbackState == GAKU_STAGE_MOTION_PLAYING &&
			pose.ownsActorPose == 0u &&
			pose.drivingActorCount == 0u,
			"non-drivable solo actor yields ownsActorPose=0");
		s_blockedActor = nullptr;

		// 7) Outside allowed scene -> ownsActorPose == 0, drivingActorCount == 0, ownerScene == 0
		sceneAllowed = false;
		Check(StageInterop::ReadMotionPose(&pose) &&
			pose.playbackState == GAKU_STAGE_MOTION_STOPPED &&
			pose.hasMotion == 0u &&
			pose.cameraOwned == 0u &&
			pose.trackCamera == 0u &&
			pose.ownerScene == 0 &&
			pose.ownsActorPose == 0u &&
			pose.drivingActorCount == 0u,
			"outside allowed scene resets pose ownership, ownerScene, and camera flags");
		sceneAllowed = true;
		activeScene = 18;
		Check(StageInterop::ReadMotionPose(&pose) &&
			pose.playbackState == GAKU_STAGE_MOTION_STOPPED &&
			pose.ownerScene == 0 &&
			pose.ownsActorPose == 0u &&
			pose.drivingActorCount == 0u,
			"non-owning Photography scene resets pose ownership and ownerScene");
		SceneOwnerRuntime::cachedActiveScene = "env_3d_adv_studio-01-00-noon";
		Check(StageInterop::ReadMotionPose(&pose) &&
			pose.playbackState == GAKU_STAGE_MOTION_PLAYING &&
			pose.ownerScene == g_sceneOwner.sceneHandle &&
			pose.ownsActorPose == 1u &&
			pose.drivingActorCount == 1u &&
			pose.drivingActors[0] == actor1,
			"additive env_3d_* background scene reports ownerScene and driving actor");
		SceneOwnerRuntime::cachedActiveScene = "Photography";
		activeScene = 17;

		// 8) 3-idol StageFormation mode
		core.PublishSceneActors({
			{actor1, 201, "hski", "Saki"},
			{actor2, 202, "ttmr", "Temari"},
			{actor3, 203, "fktn", "Kotone"}
		});
		Check(core.formation.active && core.formation.slots.size() >= 3,
			"3-actor PublishSceneActors activates formation");
		for (const auto& slot : core.formation.slots)
		{
			if (!slot.occupied || slot.actorToken == 0) continue;
			auto tr = std::make_unique<GakuMotion::MotionPlayer>();
			tr->controller.CopyRuntimeConfigurationFrom(player.controller);
			tr->clip.total_frames = 180;
			core.formationTracks[slot.actorToken] = std::move(tr);
		}
		player.state = GakuMotion::PlaybackState::Preview;
		player.currentTime = 0.0f;
		Check(StageInterop::ReadMotionPose(&pose) &&
			pose.playbackState == GAKU_STAGE_MOTION_PREVIEW &&
			pose.hasMotion == 1u &&
			pose.ownsActorPose == 1u &&
			pose.drivingActorCount == 3u &&
			pose.drivingActors[0] == actor1 &&
			pose.drivingActors[1] == actor2 &&
			pose.drivingActors[2] == actor3,
			"3-idol StageFormation Preview@0.0s reports all 3 driving actors");

		player.state = GakuMotion::PlaybackState::Playing;
		core.camera.owned = true;
		core.camera.settings.mode = GakuMotion::CameraMode::Track;
		s_blockedActor = actor2;
		Check(StageInterop::ReadMotionPose(&pose) &&
			pose.playbackState == GAKU_STAGE_MOTION_PLAYING &&
			pose.trackCamera == 1u &&
			pose.ownsActorPose == 1u &&
			pose.drivingActorCount == 2u &&
			pose.drivingActors[0] == actor1 &&
			pose.drivingActors[1] == actor3,
			"3-idol StageFormation filters out non-drivable actor");
		s_blockedActor = nullptr;

		// Slot without track is excluded in formation mode
		core.formationTracks.erase(core.formation.slots[1].actorToken);
		Check(StageInterop::ReadMotionPose(&pose) &&
			pose.ownsActorPose == 1u &&
			pose.drivingActorCount == 2u &&
			pose.drivingActors[0] == actor1 &&
			pose.drivingActors[1] == actor3,
			"3-idol StageFormation reports only slots with tracks");

		player.state = GakuMotion::PlaybackState::Stopped;
		Check(StageInterop::ReadMotionPose(&pose) &&
			pose.playbackState == GAKU_STAGE_MOTION_STOPPED &&
			pose.ownsActorPose == 0u &&
			pose.drivingActorCount == 0u,
			"3-idol StageFormation Stopped clears ownsActorPose and drivingActorCount");

		// Restore Core state cleanly for subsequent test suites
		core.StopAndReleaseFormationTracks(false);
		std::vector<GakuMotion::SceneActorObservation> restoreActors;
		restoreActors.reserve(savedActorEntries.size());
		for (const auto& entry : savedActorEntries) restoreActors.push_back(entry);
		core.PublishSceneActors(restoreActors);
		player.controller.fnCanDriveActor = savedCanDrive;
		player.controller.SetTargetActor(savedTarget);
		core.camera.settings = savedCamera;
		core.camera.owned = savedOwned;
		core.camera.captureRestorePending = savedCapturePending;
		player.state = savedState;
		player.currentTime = savedTime;
		player.clip.total_frames = savedFrames;
		player.timing.motion = savedTiming;
		SceneOwnerRuntime::cachedActiveScene = "Photography";
		activeScene = 17;
	}
}
