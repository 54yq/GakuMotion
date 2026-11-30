#pragma once

namespace CameraBridge
{
	using ReadSensorSize = void (*)(void*, float*);
	inline GetBool getPhysicalProjection = nullptr;
	inline GetFloat getFocalLength = nullptr, getGateFittedFov = nullptr;
	inline SetFloat setFocalLength = nullptr;
	inline ReadSensorSize getSensorSize = nullptr;
	inline const void* getProjectionMatrix = nullptr;

	struct StudioProjectionLease
	{
		void* camera{nullptr};
		float focalLengthMm{0};
		float fov{0};
		bool modified{false};
	};
	inline StudioProjectionLease studioProjection;

	inline void ResolveProjectionAccess(void* klass, ResolveIcall resolve)
	{
		if (!nativeSelf) return;
		const auto api = GroundShadowProbeBootstrap::Resolve(g_gameAssembly);
		const auto& metadata = api.method;
		void* vector2 = FindClass("UnityEngine.CoreModule.dll", "UnityEngine", "Vector2");
		void* matrix = FindClass("UnityEngine.CoreModule.dll", "UnityEngine", "Matrix4x4");
		if (metadata.Find(klass, "get_usePhysicalProperties_Injected", true, {0x02}, {{0x18}}))
			getPhysicalProjection = reinterpret_cast<GetBool>(ResolveCameraIcall(resolve,
				"UnityEngine.Camera::get_usePhysicalProperties_Injected(System.IntPtr)"));
		if (metadata.Find(klass, "get_focalLength_Injected", true, {0x0c}, {{0x18}}))
			getFocalLength = reinterpret_cast<GetFloat>(ResolveCameraIcall(resolve,
				"UnityEngine.Camera::get_focalLength_Injected(System.IntPtr)"));
		if (metadata.Find(klass, "set_focalLength_Injected", true, {0x01}, {{0x18}, {0x0c}}))
			setFocalLength = reinterpret_cast<SetFloat>(ResolveCameraIcall(resolve,
				"UnityEngine.Camera::set_focalLength_Injected(System.IntPtr,System.Single)"));
		if (metadata.Find(klass, "GetGateFittedFieldOfView_Injected", true, {0x0c}, {{0x18}}))
			getGateFittedFov = reinterpret_cast<GetFloat>(ResolveCameraIcall(resolve,
				"UnityEngine.Camera::GetGateFittedFieldOfView_Injected(System.IntPtr)"));
		uint32_t alignment = 0;
		if (vector2 && api.valueSize && api.valueSize(vector2, &alignment) == sizeof(float) * 2 &&
			metadata.Find(klass, "get_sensorSize_Injected", true, {0x01}, {{0x18}, {0x11, vector2, true}}))
			getSensorSize = reinterpret_cast<ReadSensorSize>(ResolveCameraIcall(resolve,
				"UnityEngine.Camera::get_sensorSize_Injected(System.IntPtr,UnityEngine.Vector2&)"));
		if (matrix && api.valueSize && api.valueSize(matrix, &alignment) == sizeof(float) * 16)
			getProjectionMatrix = metadata.Find(klass, "get_projectionMatrix", false, {0x11, matrix}, {});
	}

	inline bool ReadProjection(void* camera, GakuMotion::CameraProjectionSample& out)
	{
		if (!getPhysicalProjection || !getFocalLength || !getSensorSize || !getGateFittedFov || !IsAlive(camera)) return false;
		void* self = Self(camera);
		if (!self) return false;
		out.physical = getPhysicalProjection(self);
		out.focalLengthMm = getFocalLength(self);
		out.gateFittedFov = getGateFittedFov(self);
		float sensor[2]{};
		getSensorSize(self, sensor);
		out.sensorWidthMm = sensor[0];
		out.sensorHeightMm = sensor[1];
		if (getProjectionMatrix && g_faceRuntime.invoke && g_safeBones.unbox && !getOrthographic(self))
		{
			void* ex = nullptr;
			void* boxed = g_faceRuntime.invoke(getProjectionMatrix, camera, nullptr, &ex);
			if (const auto* matrix = boxed && !ex ? static_cast<const float*>(g_safeBones.unbox(boxed)) : nullptr)
			{
				out.projectionFov = GakuMotion::CameraVerticalFovFromScale(matrix[5]); // Unity Matrix4x4 m11
			}
		}
		return std::isfinite(out.focalLengthMm) && out.focalLengthMm > 0 && std::isfinite(out.gateFittedFov) &&
			std::isfinite(out.sensorWidthMm) && out.sensorWidthMm > 0 && std::isfinite(out.sensorHeightMm) && out.sensorHeightMm > 0;
	}

	inline bool OwnsSoloPhotographyCamera(void* camera)
	{
		const auto& core = GakuMotion::Core::Instance();
		return core.InjectionAllowed() && g_sceneOwner.AllowedContext() == GakuMotion::injection::Context::Photography &&
			!core.formation.active && core.sceneActorRegistry.Entries().size() == 1 &&
			core.camera.owned && core.camera.camera == camera &&
			core.sceneActorRegistry.Entries().front().actor == core.camera.actor;
	}

	inline void WriteStudioProjection(void* camera, void* self, float fov)
	{
		if (!getPhysicalProjection || !getFocalLength || !setFocalLength || !getGateFittedFov ||
			!getPhysicalProjection(self))
		{
			if (!authorityMode && setFov) setFov(self, fov);
			return;
		}
		const float currentFocal = getFocalLength(self);
		if (!studioProjection.camera && std::isfinite(currentFocal) && currentFocal > 0)
			studioProjection = {camera, currentFocal, Controller().saved.fov};
		if (studioProjection.camera == camera)
		{
			// Effective gate height accounts for the current Game View aspect and
			// Gate Fit without changing either the sensor or the projection mode.
			const float gateHeight = GakuMotion::CameraGateHeightMm(getGateFittedFov(self), currentFocal);
			const float focal = GakuMotion::CameraFocalLengthMm(fov, gateHeight);
			if (std::isfinite(focal) && focal > 0)
			{
				if (std::fabs(currentFocal - focal) > 1e-4f)
				{
					studioProjection.modified = true;
					setFocalLength(self, focal);
				}
				return;
			}
		}
		if (!authorityMode && setFov) setFov(self, fov);
	}

	inline GakuMotion::CaptureRestoreStatus ReleaseStudioProjectionForHandoff()
	{
		// Handoff keeps the live lens/FOV intact for the incoming leaseholder.
		studioProjection = {};
		return {false, true};
	}

	inline GakuMotion::CaptureRestoreStatus ReleaseStudioProjectionForCapture()
	{
		GakuMotion::CaptureRestoreStatus result{studioProjection.modified, true};
		if (studioProjection.modified && IsAlive(studioProjection.camera))
		{
			void* self = Self(studioProjection.camera);
			result.confirmed = false;
			if (self && setFocalLength && getFocalLength)
			{
				setFocalLength(self, studioProjection.focalLengthMm);
				if (std::fabs(getFov(self) - studioProjection.fov) > 1e-4f)
				{
					if (setFov)
					{
						setFov(self, studioProjection.fov);
					}
					else if (authorityMode && GakuMotion::host::camera.writeState)
					{
						GakuCameraStateV1 st{};
						st.abiVersion = GAKU_CAMERA_VERSION;
						st.structSize = sizeof(st);
						st.fov = studioProjection.fov;
						GakuMotion::host::camera.writeState(
							GakuMotion::host::camera.context, studioProjection.camera, &st,
							GAKU_CAMERA_RES_LENS, Controller().authorityLeaseId);
					}
				}
				result.confirmed = std::fabs(getFocalLength(self) - studioProjection.focalLengthMm) <= 1e-4f &&
					std::fabs(getFov(self) - studioProjection.fov) <= 1e-4f;
			}
		}
		if (result.confirmed) studioProjection = {};
		return result;
	}
}
