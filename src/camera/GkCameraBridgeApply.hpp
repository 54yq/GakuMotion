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

	inline const void* ResolveFocalPointGetter()
	{
		if (!modelKlass || !g_faceRuntime.findMethod || !g_faceRuntime.returnType || !g_faceRuntime.typeCode ||
			!g_faceRuntime.methodFlags || !g_faceRuntime.invoke || !g_safeBones.unbox) return nullptr;
		const void* getter = g_faceRuntime.findMethod(modelKlass, "get_FocalPoint", 0);
		uint32_t implementation = 0;
		void* returns = getter ? g_faceRuntime.returnType(getter) : nullptr;
		if (!returns || (g_faceRuntime.methodFlags(getter, &implementation) & 0x10) ||
			g_faceRuntime.typeCode(returns) != 0x0c) return nullptr;
		return getter;
	}

	inline bool ReadFocalPoint(void* model, float& value)
	{
		if (!model || !modelGetFocalPointMethod) return false;
		void* exception=nullptr;
		void* boxed=g_faceRuntime.invoke(modelGetFocalPointMethod,model,nullptr,&exception);
		void* raw=boxed && !exception ? g_safeBones.unbox(boxed):nullptr;
		if (!raw) return false;
		value=*static_cast<float*>(raw);
		return std::isfinite(value);
	}

	inline GakuMotion::CaptureRestoreStatus ReleaseVirtualCamerasForCapture()
	{
		GakuMotion::CaptureRestoreStatus result;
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
		if (focalPointModified)
		{
			result.modified=true;
			if (!IsAlive(focalOwner)) focalPointModified = false;
			else if (actCtrlModelField && g_faceRuntime.readField && modelSetFocalPointMethod && g_faceRuntime.invoke)
			{
				void* currentModel = nullptr;
				g_faceRuntime.readField(focalOwner, actCtrlModelField, &currentModel);
				if (currentModel != focalModel) focalPointModified = false;
				else
				{
					void* args[]{&originalFocalPoint};
					void* exception = nullptr;
					g_faceRuntime.invoke(modelSetFocalPointMethod, focalModel, args, &exception);
					float actual = 0;
					focalPointModified = exception || !ReadFocalPoint(focalModel, actual) ||
						std::fabs(actual - originalFocalPoint) > 1e-4f;
				}
			}
			result.confirmed &= !focalPointModified;
		}
		if (result.confirmed)
		{
			trackedVcams.clear(); trackedBrains.clear(); focalOwner=focalModel=nullptr;
			focalPointModified=false;
			trackedActCtrl=nullptr; trackedModel=nullptr;
		}
		return result;
	}

	inline void ReleaseVirtualCameras(bool restore)
	{
		if (restore) { ReleaseVirtualCamerasForCapture(); return; }
		trackedVcams.clear(); trackedBrains.clear(); focalOwner=focalModel=nullptr;
		focalPointModified=false;
		trackedActCtrl=nullptr; trackedModel=nullptr;
	}

	inline void WritePhotographyDoFFocalPoint(float focalDistance)
	{
		if (!modelGetFocalPointMethod || !modelSetFocalPointMethod || !std::isfinite(focalDistance) || focalDistance <= 0.05f)
			return;
		ResolvePhotographyFocusController();

		if (trackedModel)
		{
			// Do not extend ownership to a replacement model while the old focus
			// mutation still needs restoration.
			if (focalPointModified && trackedModel!=focalModel) return;
			if (!focalPointModified)
			{
				if (!ReadFocalPoint(trackedModel, originalFocalPoint)) return;
				focalOwner=trackedActCtrl; focalModel=trackedModel;
			}
			focalPointModified=true;
			void* args[1] = { &focalDistance };
			void* ex = nullptr;
			g_faceRuntime.invoke(modelSetFocalPointMethod, trackedModel, args, &ex);
		}
	}

	inline void ApplyPhotographyFocus(const GakuMotion::CameraFrame& frame);

	inline void WriteFrame(void* camera, void* transform, const GakuMotion::CameraFrame& frame, bool applyOverrides)
	{
		if (!OnUnityThread() || !ready || writing || !IsAlive(camera) || !IsAlive(transform)) return;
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
		if (applyOverrides)
		{
			WriteVirtualCamerasFov(camera, frame.fov);
			ApplyPhotographyFocus(frame);
		}
		// Use icalls rather than the host's managed FOV detour.
		setOrthographic(cameraSelf, (frame.flags & 1u) != 0);
		setSize(cameraSelf, frame.orthographicSize);
		setFov(cameraSelf, frame.fov);
	}

	inline void Write(void* camera, void* transform, const GakuMotion::CameraFrame& frame)
	{
		WriteFrame(camera, transform, frame, true);
	}

	inline void RestoreOutput(void* camera, void* transform, const GakuMotion::CameraFrame& frame)
	{
		WriteFrame(camera, transform, frame, false);
	}

	inline void ApplyPhotographyFocus(const GakuMotion::CameraFrame& frame)
	{
		// Drive Photography DoF Focal Point from VMD camera distance
		float focalDistance = 0.0f;
		if ((frame.flags & 1u) == 0 && std::isfinite(frame.fov) && frame.fov > 1.0f && frame.fov < 179.0f)
		{
			constexpr float kPi = 3.14159265358979323846f;
			float tanHalfFov = std::tan(frame.fov * (kPi / 360.0f));
			if (tanHalfFov > 1e-4f && frame.orthographicSize > 0.0015f)
			{
				focalDistance = frame.orthographicSize / tanHalfFov;
			}
		}

		// Fallback to Euclidean distance to actor if distance is ~0.0 or unavailable (e.g. SOS camera)
		if (focalDistance < 0.2f)
		{
			auto& ctrl = Controller();
			if (ctrl.actor && ctrl.fnActorPose)
			{
				GakuMotion::Vector3 actorPos, hips;
				GakuMotion::Quaternion actorRot;
				if (ctrl.fnActorPose(ctrl.actor, actorPos, actorRot, hips))
				{
					GakuMotion::Vector3 delta = frame.position - actorPos;
					focalDistance = std::sqrt(delta.x * delta.x + delta.y * delta.y + delta.z * delta.z);
				}
			}
		}

		if (focalDistance >= 0.2f && focalDistance <= 50.0f)
		{
			WritePhotographyDoFFocalPoint(focalDistance);
		}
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
