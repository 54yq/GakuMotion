#pragma once

#include "GkCameraBridgeFinder.hpp"

namespace CameraBridge
{
	inline void WriteVirtualCamerasFov(void* camera, float fov)
	{
		if (!std::isfinite(fov) || fov < 1.0f || fov > 179.0f) return;

		if (trackedVcams.empty())
		{
			ResolveAllVirtualCameras(camera);
		}

		for (auto& item : trackedVcams)
		{
			void* v = item.vcamPtr;
			if (!v || !IsAlive(v)) continue;

			// Touch each lens only after capturing a restorable value. Inactive
			// virtual cameras can have an uninitialized CameraState lens.
			if (vcamLensOffset >= 0 && (item.lensModified || ReadNativeFov(v,
				vcamLensOffset + unboxedLensFovOffset, item.originalFov)))
			{
				item.lensModified = true;
				float* pFov = reinterpret_cast<float*>(reinterpret_cast<char*>(v) + vcamLensOffset + unboxedLensFovOffset);
				*pFov = fov;
			}

			if (vcamStateOffset >= 0 && (item.stateModified || ReadNativeFov(v,
				vcamStateOffset + unboxedCameraStateLensOffset + unboxedLensFovOffset, item.originalStateFov)))
			{
				item.stateModified = true;
				float* pStateFov = reinterpret_cast<float*>(
					reinterpret_cast<char*>(v) + vcamStateOffset + unboxedCameraStateLensOffset + unboxedLensFovOffset);
				*pStateFov = fov;
			}
		}

		// Also update CinemachineBrain CurrentCameraState if brain is present
		if (camera && g_getComponentNative && brainTypeObj && brainCurrentStateOffset >= 0)
		{
			void* brain = g_getComponentNative(camera, brainTypeObj);
			if (brain && IsAlive(brain))
			{
				const int fovOffset = brainCurrentStateOffset + unboxedCameraStateLensOffset + unboxedLensFovOffset;
				auto found = std::find_if(trackedBrains.begin(),trackedBrains.end(),[&](const TrackedBrain& item) { return item.object==brain; });
				if (found==trackedBrains.end())
				{
					TrackedBrain item{brain};
					if (!ReadNativeFov(brain, fovOffset, item.fov)) return;
					trackedBrains.push_back(item);
					found = std::prev(trackedBrains.end());
				}
				found->modified = true;
				*reinterpret_cast<float*>(static_cast<char*>(brain) + fovOffset) = fov;
			}
		}
	}

	inline GakuMotion::CaptureRestoreStatus ReleaseVirtualCamerasForHandoff()
	{
		auto result = ReleaseStudioProjectionForHandoff();
		const auto focus = ReleaseStudioFocusForHandoff();
		result.modified |= focus.modified;
		for (auto& item : trackedVcams)
		{
			if (!item.lensModified && !item.stateModified) continue;
			result.modified = true;
			if (IsAlive(item.vcamPtr))
			{
				if (item.lensModified) (void)RestoreNativeFov(item.vcamPtr,
					vcamLensOffset + unboxedLensFovOffset, item.originalFov);
				if (item.stateModified) (void)RestoreNativeFov(item.vcamPtr,
					vcamStateOffset + unboxedCameraStateLensOffset + unboxedLensFovOffset, item.originalStateFov);
			}
		}
		for (auto& item : trackedBrains)
		{
			if (!item.modified) continue;
			result.modified = true;
			if (IsAlive(item.object))
			{
				(void)RestoreNativeFov(item.object,
					brainCurrentStateOffset + unboxedCameraStateLensOffset + unboxedLensFovOffset, item.fov);
			}
		}
		trackedVcams.clear();
		trackedBrains.clear();
		result.confirmed = true;
		return result;
	}

	inline GakuMotion::CaptureRestoreStatus ReleaseVirtualCamerasForCapture()
	{
		auto result = ReleaseStudioProjectionForCapture();
		const auto focus = ReleaseStudioFocusForCapture();
		result.modified |= focus.modified;
		result.confirmed &= focus.confirmed;
		for (auto& item : trackedVcams)
		{
			if (!item.lensModified && !item.stateModified) continue;
			result.modified=true;
			if (!IsAlive(item.vcamPtr)) { item.lensModified = item.stateModified = false; continue; }
			if (item.lensModified) item.lensModified = !RestoreNativeFov(item.vcamPtr,
				vcamLensOffset + unboxedLensFovOffset, item.originalFov);
			if (item.stateModified) item.stateModified = !RestoreNativeFov(item.vcamPtr,
				vcamStateOffset + unboxedCameraStateLensOffset + unboxedLensFovOffset, item.originalStateFov);
			result.confirmed &= !item.lensModified && !item.stateModified;
		}
		for (auto& item : trackedBrains)
		{
			if (!item.modified) continue;
			result.modified=true;
			item.modified = IsAlive(item.object) && !RestoreNativeFov(item.object,
				brainCurrentStateOffset + unboxedCameraStateLensOffset + unboxedLensFovOffset, item.fov);
			result.confirmed &= !item.modified;
		}
		if (result.confirmed)
		{
			trackedVcams.clear();
			trackedBrains.clear();
		}
		return result;
	}

	inline void ReleaseVirtualCameras(bool restore)
	{
		if (restore) { ReleaseVirtualCamerasForCapture(); return; }
		studioProjection = {};
		ClearStudioFocus();
		trackedVcams.clear();
		trackedBrains.clear();
	}

	inline float PhotographyFocusDepth(const GakuMotion::CameraFrame& frame, const GakuMotion::CameraSettings& settings)
	{
		if (settings.studioFocusMode == GakuMotion::StudioFocusMode::FixedDistance)
			return settings.studioFocusDistance;
		void* actor = Controller().actor;
		if (!IsAlive(actor)) return 0;
		auto readBone = [actor](int id, GakuMotion::Vector3& position)
		{
			void* bone = HelperGetBoneTransform(actor, id);
			if (!IsAlive(bone)) return false;
			const auto p = g_getWorldPosNative(bone);
			position = {p.x, p.y, p.z};
			return GakuMotion::CameraFinite(position);
		};
		GakuMotion::Vector3 left, right, head;
		if (settings.studioFocusMode == GakuMotion::StudioFocusMode::Eyes && readBone(21, left) && readBone(22, right))
			return GakuMotion::CameraSubjectDepth(frame, GakuMotion::Vector3::Lerp(left, right, 0.5f));
		return readBone(GakuMotion::CameraFollowTargetBoneId(GakuMotion::CameraFollowTarget::Head), head) ?
			GakuMotion::CameraSubjectDepth(frame, head) : 0;
	}

	inline void WriteFrame(void* camera, void* transform, const GakuMotion::CameraFrame& frame, bool applyOverrides)
	{
		if (!OnUnityThread() || !ready || writing || !IsAlive(camera) || !IsAlive(transform)) return;
		if (authorityMode && GakuMotion::host::camera.writeState)
		{
			writing = true;
			struct ResetWriting { ~ResetWriting() { writing = false; } } resetWriting;
			GakuCameraStateV1 st{};
			st.abiVersion = GAKU_CAMERA_VERSION;
			st.structSize = sizeof(st);
			st.position[0] = frame.position.x;
			st.position[1] = frame.position.y;
			st.position[2] = frame.position.z;
			st.rotation[0] = frame.rotation.x;
			st.rotation[1] = frame.rotation.y;
			st.rotation[2] = frame.rotation.z;
			st.rotation[3] = frame.rotation.w;
			st.fov = frame.fov;
			st.orthographicSize = frame.orthographicSize;
			st.stateFlags = (frame.flags & 1u) != 0 ? GAKU_CAMERA_STATE_ORTHOGRAPHIC : 0u;
			const auto stWrite = GakuMotion::host::camera.writeState(
				GakuMotion::host::camera.context, camera, &st,
				GAKU_CAMERA_RES_POSE | GAKU_CAMERA_RES_LENS,
				Controller().authorityLeaseId);
			if (stWrite != GAKU_OK) return;
			if (applyOverrides) WriteVirtualCamerasFov(camera, frame.fov);
			if (applyOverrides && (frame.flags & 1u) == 0 && OwnsSoloPhotographyCamera(camera))
			{
				if (void* cameraSelf = Self(camera)) WriteStudioProjection(camera, cameraSelf, frame.fov);
			}
			return;
		}
		void* cameraSelf = Self(camera);
		void* transformSelf = Self(transform);
		if (!cameraSelf || !transformSelf) return;
		ownedNativeCamera = applyOverrides ? cameraSelf : nullptr;
		ownedNativeTransform = applyOverrides ? transformSelf : nullptr;
		writing = true;
		struct ResetWriting { ~ResetWriting() { writing = false; } } resetWriting;
		UnityVector3 position{frame.position.x, frame.position.y, frame.position.z};
		auto q = frame.rotation;
		// The host already hooks world setters. Its free-camera detour can replace
		// our arguments, so apply through the native LOCAL pair setter instead.
		// Parent conversion makes this work for camera rigs as well as scene roots.
		if (void* parent = g_getParentNative(transform); IsAlive(parent))
		{
			UnityVector3 local{};
			void* parentSelf = Self(parent);
			if (!parentSelf) return;
			inversePoint(parentSelf, &position, &local);
			position = local;
			UnityQuaternion p = g_getWorldRotNative(parent);
			q = GakuMotion::Quaternion(p.x, p.y, p.z, p.w).Inverse() * q;
		}
		UnityQuaternion rotation{q.x, q.y, q.z, q.w};
		localPose(transformSelf, &position, &rotation);
		if (applyOverrides) WriteVirtualCamerasFov(camera, frame.fov);
		// Use icalls rather than the host's managed FOV detour.
		setOrthographic(cameraSelf, (frame.flags & 1u) != 0);
		setSize(cameraSelf, frame.orthographicSize);
		const bool soloPerspective = applyOverrides && (frame.flags & 1u) == 0 && OwnsSoloPhotographyCamera(camera);
		if (soloPerspective)
			WriteStudioProjection(camera, cameraSelf, frame.fov);
		else
			setFov(cameraSelf, frame.fov);
	}

	inline void ApplyBeforeCameraRender(void* camera)
	{
		auto& ctrl = Controller();
		ctrl.BeforeRender(camera);
		if (!ctrl.settings.enabled || !ctrl.owned || ctrl.camera != camera) return;
		if (OwnsSoloPhotographyCamera(camera) && (ctrl.desired.flags & 1u) == 0 &&
			ctrl.settings.mode == GakuMotion::CameraMode::Track && !ctrl.track.frames.empty() &&
			ctrl.settings.studioFocusMode != GakuMotion::StudioFocusMode::Native)
			ApplyStudioFocus(PhotographyFocusDepth(ctrl.desired, ctrl.settings));
		else
			ReleaseStudioFocusForCapture();
	}

	inline void WriteOverridesOnly(void* camera, void*, const GakuMotion::CameraFrame& frame)
	{
		if (!OnUnityThread() || !ready || writing || !IsAlive(camera)) return;
		writing = true;
		struct ResetWriting { ~ResetWriting() { writing = false; } } resetWriting;
		WriteVirtualCamerasFov(camera, frame.fov);
		if ((frame.flags & 1u) == 0 && OwnsSoloPhotographyCamera(camera))
		{
			if (void* cameraSelf = Self(camera)) WriteStudioProjection(camera, cameraSelf, frame.fov);
		}
	}

	inline void Write(void* camera, void* transform, const GakuMotion::CameraFrame& frame)
	{
		WriteFrame(camera, transform, frame, true);
	}

	inline void RestoreOutput(void* camera, void* transform, const GakuMotion::CameraFrame& frame)
	{
		WriteFrame(camera, transform, frame, false);
	}

	inline bool Read(void* camera, void* transform, GakuMotion::CameraFrame& frame)
	{
		if (!OnUnityThread() || !IsAlive(camera) || !IsAlive(transform)) return false;
		void* cameraSelf = Self(camera);
		if (!cameraSelf) return false;
		UnityVector3 p = g_getWorldPosNative(transform);
		UnityQuaternion q = g_getWorldRotNative(transform);
		frame.position = {p.x, p.y, p.z};
		frame.rotation = {q.x, q.y, q.z, q.w};
		frame.fov = getFov(cameraSelf);
		frame.orthographicSize = getSize(cameraSelf);
		frame.flags = getOrthographic(cameraSelf) ? 1u : 0u;
		float norm = GakuMotion::Quaternion::Dot(frame.rotation, frame.rotation);
		return GakuMotion::CameraFinite(frame.position) && std::isfinite(frame.fov) &&
			frame.fov >= 1 && frame.fov <= 179 && std::isfinite(frame.orthographicSize) &&
			frame.orthographicSize > 0 && std::isfinite(norm) && norm > 1e-8f;
	}
} // namespace CameraBridge
