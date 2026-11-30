#pragma once

namespace CameraBridge
{
	struct StudioFocusAccess
	{
		void *presenter{}, *presenter3D{}, *profile{}, *componentArray{}, *dof{}, *parameter{};
		void *photography3DField{}, *profileField{}, *componentsField{}, *itemsField{}, *sizeField{}, *focusField{};
		void *list{}, *single{}, *boolean{}, *presenterType{};
		const void *activityGetter{}, *arrayItemGetter{}, *valueGetter{}, *valueSetter{};
		const void *overrideGetter{}, *overrideSetter{}, *apertureGetter{};
		bool ready{false};
	};
	inline StudioFocusAccess studioFocusAccess;

	// Only re-observed bindings are ever dereferenced. Escaping scene objects
	// are represented as identities, so no Unity object is kept alive on exit.
	struct StudioFocusBinding
	{
		void *activity{}, *model{}, *profile{}, *parameter{};
		bool operator==(const StudioFocusBinding&) const = default;
	};
	struct StudioFocusLease
	{
		GakuMotion::injection::OwnerSnapshot owner{};
		StudioFocusBinding binding{};
		float originalDepth{}, targetDepth{};
		bool originalOverride{}, modified{};
	};
	inline StudioFocusLease studioFocus;

	inline void* ExactStudioFocusField(const GroundShadowProbeBootstrap::Access& api, void* owner,
		const char* name, GakuMotion::ExactMethodMetadata::Type expected)
	{
		if (!owner) return nullptr;
		void* field = api.field(owner, name);
		return field && !(api.fieldFlags(field) & 0x10) && api.method.Matches(api.fieldType(field), expected) ? field : nullptr;
	}

	inline void ResolveStudioFocusAccess()
	{
		studioFocusAccess = {};
		const auto api = GroundShadowProbeBootstrap::Resolve(g_gameAssembly);
		const auto& methods = api.method;
		if (!api.field || !api.fieldType || !api.fieldFlags || !api.arrayClass || !methods.classFromType ||
			!methods.byRef || !methods.typeCode || !g_faceRuntime.readField || !g_faceRuntime.objectClass ||
			!g_faceRuntime.invoke || !g_safeBones.unbox || !il2cppArrayLength || !findObjectOfTypeMethod ||
			!il2cpp_class_get_type || !il2cpp_type_get_object) return;

		constexpr const char* core = "Unity.RenderPipelines.Core.Runtime.dll";
		constexpr const char* rendering = "UnityEngine.Rendering";
		auto& access = studioFocusAccess;
		access.presenter = FindClass("Assembly-CSharp.dll", "Campus.Photography", "PhotographyScenePresenter");
		access.presenter3D = FindClass("Assembly-CSharp.dll", "Campus.Photography", "Photography3DPresenter");
		access.profile = FindClass(core, rendering, "VolumeProfile");
		void* component = FindClass(core, rendering, "VolumeComponent");
		void* volumeParameter = FindClass(core, rendering, "VolumeParameter");
		access.dof = FindClass("Unity.RenderPipelines.Universal.Runtime.dll", "VL.Rendering", "VLDOF");
		access.parameter = FindClass(core, rendering, "MinFloatParameter");
		access.single = FindClass("mscorlib.dll", "System", "Single");
		access.boolean = FindClass("mscorlib.dll", "System", "Boolean");
		void* array = FindClass("mscorlib.dll", "System", "Array");
		void* object = FindClass("mscorlib.dll", "System", "Object");
		if (!actCtrlKlass || !modelKlass || !access.presenter || !access.presenter3D || !access.profile ||
			!component || !volumeParameter || !access.dof || !access.parameter || !access.single || !access.boolean ||
			!array || !object) return;

		access.componentArray = api.arrayClass(component, 1);
		access.presenterType = il2cpp_type_get_object(il2cpp_class_get_type(access.presenter));
		access.photography3DField = ExactStudioFocusField(api, access.presenter, "_3dPresenter", {0x12, access.presenter3D});
		actCtrlModelField = ExactStudioFocusField(api, actCtrlKlass, "_model", {0x12, modelKlass});
		access.profileField = ExactStudioFocusField(api, modelKlass, "_volumeProfile", {0x12, access.profile});
		access.componentsField = ExactStudioFocusField(api, access.profile, "components", {0x15});
		if (access.componentsField) access.list = methods.classFromType(api.fieldType(access.componentsField));
		access.itemsField = ExactStudioFocusField(api, access.list, "_items", {0x1d, access.componentArray});
		access.sizeField = ExactStudioFocusField(api, access.list, "_size", {0x08});
		access.focusField = ExactStudioFocusField(api, access.dof, "focalPoint", {0x12, access.parameter});

		access.activityGetter = methods.Find(access.presenter3D, "get_ActivityController", false, {0x12, actCtrlKlass}, {});
		access.arrayItemGetter = methods.Find(array, "GetValue", false, {0x1c}, {{0x08}});
		access.valueGetter = methods.Find(access.parameter, "get_value", false, {0x0c}, {});
		access.valueSetter = methods.Find(access.parameter, "set_value", false, {0x01}, {{0x0c}});
		access.overrideGetter = methods.Find(volumeParameter, "get_overrideState", false, {0x02}, {});
		access.overrideSetter = methods.Find(volumeParameter, "set_overrideState", false, {0x01}, {{0x02}});
		access.apertureGetter = methods.Find(modelKlass, "get_FNumber", false, {0x0c}, {});
		access.ready = access.presenterType && access.photography3DField && actCtrlModelField && access.profileField && access.componentsField &&
			access.list && access.componentArray && access.itemsField && access.sizeField && access.focusField &&
			access.activityGetter && access.arrayItemGetter && access.valueGetter && access.valueSetter &&
			access.overrideGetter && access.overrideSetter;
	}

	inline bool InvokeStudioFocus(const void* method, void* object, void** args = nullptr, void** output = nullptr)
	{
		if (!method || !object) return false;
		void* error = nullptr;
		void* result = g_faceRuntime.invoke(method, object, args, &error);
		if (error) return false;
		if (output) *output = result;
		return true;
	}

	inline void* FindStudioFocusPresenter()
	{
		void* args[]{studioFocusAccess.presenterType};
		void* exception = nullptr;
		void* presenter = g_faceRuntime.invoke(findObjectOfTypeMethod, nullptr, args, &exception);
		if (exception || reinterpret_cast<uintptr_t>(presenter) != g_sceneOwner.presenterIdentity ||
			!IsAlive(presenter) || g_faceRuntime.objectClass(presenter) != studioFocusAccess.presenter || !g_getGameObjectNative)
			return nullptr;
		void* go = g_getGameObjectNative(presenter, nullptr);
		if (!IsAlive(go)) return nullptr;
		int scene = 0;
		if (g_getSceneNative) g_getSceneNative(go, &scene, nullptr);
		else if (g_getSceneValueNative) scene = g_getSceneValueNative(go, nullptr);
		return scene == g_sceneOwner.sceneHandle ? presenter : nullptr;
	}

	inline void* ReadStudioFocusReference(void* owner, void* field, void* expectedClass)
	{
		void* value = nullptr;
		g_faceRuntime.readField(owner, field, &value);
		return value && g_faceRuntime.objectClass(value) == expectedClass ? value : nullptr;
	}

	template<class Value>
	inline bool ReadStudioFocusScalar(const void* getter, void* object, void* expectedClass, Value& value)
	{
		void* boxed = nullptr;
		if (!InvokeStudioFocus(getter, object, nullptr, &boxed) || !boxed ||
			g_faceRuntime.objectClass(boxed) != expectedClass) return false;
		const void* raw = g_safeBones.unbox(boxed);
		if (!raw) return false;
		value = *static_cast<const Value*>(raw);
		return true;
	}

	inline bool ResolveStudioFocusBinding(StudioFocusBinding& binding)
	{
		const auto& access = studioFocusAccess;
		if (!OnUnityThread() || !access.ready ||
			g_sceneOwner.AllowedContext() != GakuMotion::injection::Context::Photography) return false;
		void* presenter = FindStudioFocusPresenter();
		if (!presenter) return false;
		void* presenter3D = ReadStudioFocusReference(presenter, access.photography3DField, access.presenter3D);
		void* activity = nullptr;
		if (!IsAlive(presenter3D) || !InvokeStudioFocus(access.activityGetter, presenter3D, nullptr, &activity) ||
			!IsAlive(activity) || g_faceRuntime.objectClass(activity) != actCtrlKlass) return false;
		void* model = ReadStudioFocusReference(activity, actCtrlModelField, modelKlass);
		void* profile = model ? ReadStudioFocusReference(model, access.profileField, access.profile) : nullptr;
		void* components = IsAlive(profile) ? ReadStudioFocusReference(profile, access.componentsField, access.list) : nullptr;
		if (!components) return false;
		int size = 0;
		g_faceRuntime.readField(components, access.sizeField, &size);
		void* items = ReadStudioFocusReference(components, access.itemsField, access.componentArray);
		if (!items || size <= 0 || size > 64 || static_cast<uintptr_t>(size) > il2cppArrayLength(items)) return false;
		void* dof = nullptr;
		for (int index = 0; index < size; ++index)
		{
			void* args[]{&index};
			void* item = nullptr;
			if (!InvokeStudioFocus(access.arrayItemGetter, items, args, &item)) return false;
			if (!item || g_faceRuntime.objectClass(item) != access.dof) continue;
			if (dof || !IsAlive(item)) return false;
			dof = item;
		}
		void* parameter = dof ? ReadStudioFocusReference(dof, access.focusField, access.parameter) : nullptr;
		if (!parameter) return false;
		binding = {activity, model, profile, parameter};
		return true;
	}

	inline bool ReadStudioFocusValue(const StudioFocusBinding& binding, float& depth, bool& overrideState)
	{
		const auto& access = studioFocusAccess;
		return ReadStudioFocusScalar(access.valueGetter, binding.parameter, access.single, depth) &&
			std::isfinite(depth) && ReadStudioFocusScalar(access.overrideGetter, binding.parameter, access.boolean, overrideState);
	}

	inline void ClearStudioFocus() { studioFocus = {}; }

	inline GakuMotion::CaptureRestoreStatus ReleaseStudioFocusForHandoff()
	{
		if (!studioFocus.modified) { ClearStudioFocus(); return {false, true}; }
		if (!OnUnityThread() || !g_sceneOwner.SameOwner(studioFocus.owner))
		{
			ClearStudioFocus();
			return {false, true};
		}
		StudioFocusBinding binding;
		if (!ResolveStudioFocusBinding(binding) || binding != studioFocus.binding)
		{
			ClearStudioFocus();
			return {false, true};
		}
		const auto& access = studioFocusAccess;
		float nativeDepth = studioFocus.originalDepth;
		bool nativeOverride = studioFocus.originalOverride;
		void* depthArgs[]{&nativeDepth};
		void* overrideArgs[]{&nativeOverride};
		(void)InvokeStudioFocus(access.valueSetter, binding.parameter, depthArgs);
		(void)InvokeStudioFocus(access.overrideSetter, binding.parameter, overrideArgs);
		ClearStudioFocus();
		return {true, true};
	}

	inline GakuMotion::CaptureRestoreStatus ReleaseStudioFocusForCapture()
	{
		if (!studioFocus.modified) { ClearStudioFocus(); return {}; }
		if (!OnUnityThread() || !g_sceneOwner.SameOwner(studioFocus.owner)) return {true, false};
		StudioFocusBinding binding;
		if (!ResolveStudioFocusBinding(binding) || binding != studioFocus.binding) return {true, false};

		const auto& access = studioFocusAccess;
		float nativeDepth = studioFocus.originalDepth;
		bool nativeOverride = studioFocus.originalOverride;
		void* depthArgs[]{&nativeDepth};
		void* overrideArgs[]{&nativeOverride};
		if (!InvokeStudioFocus(access.valueSetter, binding.parameter, depthArgs) ||
			!InvokeStudioFocus(access.overrideSetter, binding.parameter, overrideArgs)) return {true, false};
		float actual = 0;
		bool overrideState = false;
		const bool restored = ReadStudioFocusValue(binding, actual, overrideState) &&
			std::fabs(actual - nativeDepth) <= 1e-4f && overrideState == nativeOverride;
		if (restored) ClearStudioFocus();
		return {true, restored};
	}

	inline void ApplyStudioFocus(float depth)
	{
		if (!(std::isfinite(depth) && depth > 0.05f)) { ReleaseStudioFocusForCapture(); return; }
		StudioFocusBinding binding;
		if (!ResolveStudioFocusBinding(binding)) return;
		if (studioFocus.binding.parameter &&
			(!g_sceneOwner.SameOwner(studioFocus.owner) || studioFocus.binding != binding)) return;
		float current = 0;
		bool overrideState = false;
		if (!ReadStudioFocusValue(binding, current, overrideState)) return;
		if (!studioFocus.binding.parameter) studioFocus = {g_sceneOwner, binding, current, depth, overrideState};
		studioFocus.targetDepth = depth;
		const bool changeDepth = std::fabs(current - depth) > 1e-4f;
		if (!changeDepth && overrideState) return;
		studioFocus.modified = true;
		const auto& access = studioFocusAccess;
		void* depthArgs[]{&depth};
		if (changeDepth && !InvokeStudioFocus(access.valueSetter, binding.parameter, depthArgs)) return;
		if (!overrideState)
		{
			bool enabled = true;
			void* args[]{&enabled};
			InvokeStudioFocus(access.overrideSetter, binding.parameter, args);
		}
	}

	inline bool ReadStudioFocus(void* camera, GakuMotion::CameraFocusSample& output)
	{
		const auto& core = GakuMotion::Core::Instance();
		if (!IsAlive(camera) || core.formation.active || core.sceneActorRegistry.Entries().size() != 1) return false;
		StudioFocusBinding binding;
		if (!ResolveStudioFocusBinding(binding) || !ReadStudioFocusValue(binding, output.profileDepth, output.overrideState)) return false;
		const auto& access = studioFocusAccess;
		if (!ReadStudioFocusScalar(access.apertureGetter, binding.model, access.single, output.aperture) ||
			!std::isfinite(output.aperture)) output.aperture = 0;
		if (OwnsSoloPhotographyCamera(camera) && binding == studioFocus.binding && g_sceneOwner.SameOwner(studioFocus.owner))
		{
			output.targetDepth = studioFocus.targetDepth;
			output.locked = output.overrideState && std::fabs(output.profileDepth - output.targetDepth) <= 1e-3f;
		}
		return true;
	}
}
