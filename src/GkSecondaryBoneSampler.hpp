#pragma once
#include "GkIdolController.hpp"
#include <cctype>
#include <unordered_set>

namespace GakuMotion
{
	// Read-only lookup shared by native diagnostics and render sampling.
	class SecondaryBoneSampler
	{
	public:
        static bool SampleHeadWorld(const IdolBoneBinding& binding, const IdolController& controller, Quaternion& rotation)
        {
            if (!controller.fnGetWorldRotation) return false;
            for (size_t i=0; i<binding.boneTransforms.size() && i<binding.boneHids.size(); ++i) {
                if (binding.boneHids[i] == 10 && binding.boneTransforms[i])
                    return CaptureRotation(controller.fnGetWorldRotation, binding.boneTransforms[i], rotation);
            }
            return false;
        }

        void* FindSampledSecondary(const IdolBoneBinding& binding, const IdolController& controller, const char* name)
        {
            if (!HasApi(controller) || !binding.actorTransform) return nullptr;
            if (!SameBinding(binding)) Bind(binding,controller);
            for (const auto& bone : bones_)
                if (bone.name == name) return bone.transform;
            return nullptr;
        }

        template<class Visit>
        void VisitBoundSecondary(const IdolBoneBinding& binding, const IdolController& controller, Visit&& visit)
        {
            if (!HasApi(controller) || !binding.actorTransform) return;
            if (!SameBinding(binding)) Bind(binding,controller);
            for (const auto& bone : bones_) visit(bone.transform,bone.name);
        }

        // Read-only sampling uses a dedicated instance, separate from the native solver.
        template<class Visit>
        void SampleSecondaryLocal(const IdolBoneBinding& binding, const IdolController& controller, Visit&& visit)
        {
            if (!HasApi(controller) || !binding.actorTransform) return;
            if (!SameBinding(binding)) Bind(binding, controller);
            unsigned hair = 0, garment = 0;
            for (const auto& bone : bones_) {
                auto& count = bone.garment ? garment : hair;
                if (count >= 4) continue;
                Quaternion rotation{};
                if (!CaptureRotation(controller.fnGetLocalRotation, bone.transform, rotation)) continue;
                Quaternion parentWorld{};
                const bool parentValid = bone.parent &&
                    CaptureRotation(controller.fnGetWorldRotation, bone.parent, parentWorld);
                visit(bone.name, rotation, parentValid ? &parentWorld : nullptr);
                ++count;
            }
        }
		static bool IsGarmentBone(const std::string& name)
		{
			return EndsWith(name, "_S") && CostumeName(name, true);
		}

		// No dereferences: safe after the old Unity objects have been destroyed.
		void Clear() noexcept
		{
			bones_.clear();
			body_.clear();
			actor_ = actorTransform_ = root_ = animator_ = nullptr;
		}

	private:
		struct Bone
		{
			std::string name;
			void* transform{};
			void* parent{};
			bool garment{};
		};

		std::vector<Bone> bones_;
		std::vector<void*> body_;
		void* actor_{};
		void* actorTransform_{};
		void* root_{};
		void* animator_{};
		static bool Finite(Vector3 v) { return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z); }

		static bool Finite(Quaternion q)
		{
			return std::isfinite(q.x) && std::isfinite(q.y) && std::isfinite(q.z) && std::isfinite(q.w);
		}

		static float Dot(Vector3 a, Vector3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
		static float Length(Vector3 v) { return std::sqrt(Dot(v, v)); }

		static bool Position(IdolController::GetPositionFn fn, void* object, Vector3& out)
		{
			try
			{
				fn(object, &out.x);
				return Finite(out);
			}
			catch (...) { return false; }
		}

		static bool Rotation(IdolController::GetRotationFn fn, void* object, Quaternion& out)
		{
			try
			{
				fn(object, &out.x);
				const float norm = Quaternion::Dot(out, out);
				if (!Finite(out) || norm < .25f || norm > 4.f) return false;
				out = out.Normalized();
				return true;
			}
			catch (...) { return false; }
		}

		static bool CaptureRotation(IdolController::GetRotationFn fn, void* object, Quaternion& out)
		{
#ifdef _MSC_VER
			__try { return Rotation(fn, object, out); }
			__except (EXCEPTION_EXECUTE_HANDLER) { return false; }
#else
			return Rotation(fn, object, out);
#endif
		}

		static bool HasApi(const IdolController& c)
		{
			return c.fnGetWorldPosition && c.fnGetWorldRotation && c.fnGetLocalRotation &&
				c.fnGetChildCount && c.fnGetChild && c.fnGetTransformName;
		}

		static bool EndsWith(const std::string& name, const char* suffix)
		{
			const size_t n = std::strlen(suffix);
			return name.size() >= n && name.compare(name.size() - n, n, suffix) == 0;
		}

		static bool CostumeName(std::string name, bool garmentOnly = false)
		{
			for (char& c : name) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
			for (const char* token : {"skirt", "jacket", "belt", "sleeve", "cloth", "dress", "coat", "ribbon"})
				if (name.find(token) != std::string::npos) return true;
			return !garmentOnly && name.find("hair") != std::string::npos;
		}

		bool SameBinding(const IdolBoneBinding& b) const
		{
			return actor_ == b.actor && actorTransform_ == b.actorTransform && root_ == b.rootTransform &&
				animator_ == b.cachedAnimator && body_ == b.boneTransforms;
		}

		void Bind(const IdolBoneBinding& binding, const IdolController& c)
		{
			Clear();


			actor_ = binding.actor;
			actorTransform_ = binding.actorTransform;
			root_ = binding.rootTransform;
			animator_ = binding.cachedAnimator;
			body_ = binding.boneTransforms;
			const std::unordered_set<void*> body(body_.begin(), body_.end());
			struct Entry
			{
				void* t;
				void* parent;
				unsigned depth;
			};
			std::vector<Entry> queue{{actorTransform_, nullptr, 0}};
			std::unordered_set<void*> seen{actorTransform_};
			// Bound both traversal cost and the retained sample list.
			for (size_t i = 0; i < queue.size() && i < 2048; ++i)
			{
				const Entry e = queue[i];
				if (e.depth > 96) continue;
				try
				{
					const int count = c.fnGetChildCount(e.t);
					if (count < 0 || count > 256)
					{
						continue;
					}
					std::vector<void*> children;
					for (int j = 0; j < count; ++j)
					{
						void* child = c.fnGetChild(e.t, j);
						if (!child || !seen.insert(child).second) continue;
						children.push_back(child);
						if (queue.size() < 2048) queue.push_back({child, e.t, e.depth + 1});
					}
					const std::string name = c.fnGetTransformName(e.t);
					if (!e.parent || body.count(e.t) || !EndsWith(name, "_S") || !CostumeName(name)) continue;
					void* tip = nullptr;
					bool ambiguous = false;
					for (void* child : children)
					{
						const std::string childName = c.fnGetTransformName(child);
						if (body.count(child) || !CostumeName(childName) ||
							(!EndsWith(childName, "_S") && !EndsWith(childName, "_S_End")))
							continue;
						if (tip)
						{
							ambiguous = true;
							break;
						}
						tip = child;
					}
					Bone b;
					b.name = name;
					b.garment = IsGarmentBone(name);
					b.transform = e.t;
					b.parent = e.parent;
					Quaternion world, local;
					Vector3 origin, end;
					if (!tip || ambiguous || bones_.size() >= 256 ||
						!Rotation(c.fnGetLocalRotation, e.t, local) || !Rotation(c.fnGetWorldRotation, e.t, world) ||
						!Position(c.fnGetWorldPosition, e.t, origin) || !Position(c.fnGetWorldPosition, tip, end))
					{
						continue;
					}
					const float length = Length(end - origin);
					if (!std::isfinite(length) || length < .002f || length > 1.f)
					{
						continue;
					}
					bones_.push_back(b);
				}
				catch (...) { continue; }
			}

		}

	};
}
