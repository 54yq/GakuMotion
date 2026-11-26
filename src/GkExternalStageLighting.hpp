#pragma once

namespace ExternalStage
{
    inline std::array<float, 3> SampleAmbient(float frame)
    {
        const auto* begin = profile.ambientBegin;
        const auto* end = profile.ambientEnd;
        if (begin == end) return {1, 1, 1};
        const auto* next = std::upper_bound(begin, end, frame,
            [](float f, const auto& key) { return f < key.frame; });
        if (next == begin) return begin->rgb;
        if (next == end) return (end - 1)->rgb;
        const auto* previous = next - 1;
        const float t = (frame - previous->frame) / (next->frame - previous->frame);
        std::array<float, 3> rgb{};
        for (size_t i = 0; i < rgb.size(); ++i)
            rgb[i] = std::lerp(previous->rgb[i], next->rgb[i], t);
        return rgb;
    }

    inline void TickActorAmbient(GakuMotion::Core& core)
    {
        using namespace FixedActorLighting;
        static int appliedScene{};
        static int retryScene{};
        static std::chrono::steady_clock::time_point retryAt{};
        static std::string_view lastFailure;
        static Sample original{};
        static float previousFrame = -1;
        static unsigned previousGrade{};
        static float previousGradeStrength = -1;
        static float previousAmbientStrength = -1;
        if (!ProtectionOnUnityThread()) return;
        const auto ambientStrength = GakuMotion::externalStageActorAmbientStrength.load();
        const bool eligible = status.load() == 1 && mountedScene && UsingMeni() &&
            GakuMotion::externalStageActorAmbient.load() && ambientStrength > 0.0f &&
            core.injectionPolicy.Read().captureDepth == 0 && !GakuMotion::visual_handoff::Requested();
        if (appliedScene && (!eligible || appliedScene != mountedScene))
        {
            if (!Release()) return;
            appliedScene = 0;
        }
        if (!eligible)
        {
            retryScene = 0;
            retryAt = {};
            lastFailure = {};
            FixedActorLighting::Tick(core);
            return;
        }
        if (retryScene != mountedScene)
        {
            retryScene = mountedScene;
            retryAt = {};
            lastFailure = {};
        }

        const auto defer = [&](std::string_view step) {
            retryAt = std::chrono::steady_clock::now() + std::chrono::seconds(1);
            if (step != lastFailure)
                GakuMotion::host::Warn("[GakuMotion][ExternalStage] actor ambient scene=%d step=%.*s failed; retrying",
                    mountedScene, static_cast<int>(step.size()), step.data());
            lastFailure = step;
        };
        if (std::chrono::steady_clock::now() < retryAt) return;
        if (!appliedScene || !volumeObject.handle || !lastFailure.empty())
        {
            if (!Resolve()) { defer("resolve lighting API"); return; }
            const int layer = CameraLayer();
            if (layer < 0) { defer("read camera volume layer"); return; }
            if (!Release()) { defer("release previous override"); return; }
            if (!ReadNativeSample(original)) { defer("sample native actor lighting"); return; }
            if (!Create(layer, core, true))
            {
                appliedScene = Release() ? 0 : mountedScene;
                defer("create actor-lighting override");
                return;
            }
            appliedScene = mountedScene;
            previousFrame = -1;
        }
        const float frame = GakuMotion::externalStageTime.load() * 30.0f;
        const auto grade = GakuMotion::externalStageGradeColor.load();
        const auto gradeStrength = GakuMotion::externalStageGrade.load() ? GakuMotion::externalStageGradeStrength.load() : 0.0f;
        if (frame == previousFrame && grade == previousGrade &&
            gradeStrength == previousGradeStrength && ambientStrength == previousAmbientStrength) return;
        auto rgb = SampleAmbient(frame);
        const auto palette = PaletteRgb(grade);
        for (size_t i = 0; i < rgb.size(); ++i)
        {
            const float stageTint = rgb[i] * std::lerp(1.0f, palette[i], gradeStrength * 0.46f);
            rgb[i] = std::max(0.0f, std::lerp(1.0f, stageTint, ambientStrength));
        }
        const auto tint = [&](Color color) { return Color{color.r * rgb[0], color.g * rgb[1], color.b * rgb[2], color.a}; };
        const auto key = tint(original.key), shade = tint(original.shade);
        const auto fill = tint(original.fill), rim = tint(original.rim);
        if (Parameter("lightColor", {0x11, colorClass}, &key) &&
            Parameter("shadeColorMultiply", {0x11, colorClass}, &shade) &&
            Parameter("shadeColorAdditive", {0x11, colorClass}, &fill) &&
            Parameter("rimColor", {0x11, colorClass}, &rim))
        {
            if (previousFrame < 0)
                GakuMotion::host::Info("[GakuMotion][ExternalStage] actor ambient bound to stage clock scene=%d strength=%g%%",
                    mountedScene, ambientStrength * 100.0f);
            lastFailure = {};
            previousFrame = frame;
            previousGrade = grade;
            previousGradeStrength = gradeStrength;
            previousAmbientStrength = ambientStrength;
        }
        else
        {
            appliedScene = Release() ? 0 : mountedScene;
            defer("write actor-lighting colors");
        }
    }
}
