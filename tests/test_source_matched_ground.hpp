// Adapted from crested-ezios/GakuMotion 6b6633f with both supported source scales.
static void TestSourceMatchedRootY(float scale)
{
	BeginTest(("source matched root y " + std::to_string(scale)).c_str());
	MotionClip clip;
	clip.format = MotionClip::Format::kGkClip;
	clip.version = 5;
	clip.fps = 30.0f;
	clip.root_scale = scale;
	for (int hid : {0, 1, 2, 3, 4, 5, 6, 19, 20})
	{
		BoneMeta bone{};
		bone.humanoid_id = hid;
		clip.bones.push_back(bone);
	}
	clip.bone_count = static_cast<uint32_t>(clip.bones.size());
	clip.total_frames = 3;
	clip.bone_rotations.assign(clip.bone_count * 3, Quaternion::Identity());

	std::array<Vector3, 21> offsets{};
	std::array<bool, 21> present{};
	for (const auto& bone : clip.bones) present[bone.humanoid_id] = true;
	offsets[1] = {-0.08f, -0.04f, 0.0f};
	offsets[2] = {+0.08f, -0.04f, 0.0f};
	offsets[3] = {-0.3489f, 0.0f, 0.0f};
	offsets[4] = {+0.3489f, 0.0f, 0.0f};
	offsets[5] = {-0.3981f, 0.0f, 0.0f};
	offsets[6] = {+0.3981f, 0.0f, 0.0f};
	offsets[19] = {-0.085f, -0.05f, 0.0f};
	offsets[20] = {+0.085f, +0.05f, 0.0f};

	// Frame 0: standing straight; Frame 1: deep squat (70 deg forward hip flexion, 140 deg knee bend);
	// Frame 2: standing straight + 0.30 m source jump.
	const Quaternion qStandL = Quaternion::FromEulerDegreesXYZ(0, 0, 90);
	const Quaternion qStandR = Quaternion::FromEulerDegreesXYZ(0, 0, -90);
	const Quaternion qCrouchThighL = Quaternion::FromEulerDegreesXYZ(0, 70, 0);
	const Quaternion qCrouchKneeL = Quaternion::FromEulerDegreesXYZ(0, -140, 0);
	const Quaternion qCrouchThighR = Quaternion::FromEulerDegreesXYZ(0, -70, 0);
	const Quaternion qCrouchKneeR = Quaternion::FromEulerDegreesXYZ(0, 140, 0);
	for (size_t f = 0; f < 3; ++f)
	{
		clip.bone_rotations[f * clip.bone_count + 1] = (f == 1) ? (qStandL * qCrouchThighL) : qStandL;
		clip.bone_rotations[f * clip.bone_count + 3] = (f == 1) ? qCrouchKneeL : Quaternion::Identity();
		clip.bone_rotations[f * clip.bone_count + 2] = (f == 1) ? (qStandR * qCrouchThighR) : qStandR;
		clip.bone_rotations[f * clip.bone_count + 4] = (f == 1) ? qCrouchKneeR : Quaternion::Identity();
	}

	const float rs = clip.root_scale;
	const Vector3 srcHipToL{-1.1601006f * rs, -1.2341871f * rs, -0.43321398f * rs};
	const Vector3 srcHipToR{+1.1601006f * rs, -1.2341871f * rs, -0.43321398f * rs};
	const Vector3 srcThighL{-5.467764f * rs, -0.18090807f * rs, +0.47388095f * rs};
	const Vector3 srcThighR{+5.467764f * rs, +0.18090692f * rs, -0.47388098f * rs};
	const Vector3 srcShinL{-5.073365f * rs, -0.42782426f * rs, +0.08642784f * rs};
	const Vector3 srcShinR{+5.0733647f * rs, +0.42782518f * rs, -0.08642757f * rs};
	const float srcLegLen =
		std::sqrt(srcThighL.x * srcThighL.x + srcThighL.y * srcThighL.y + srcThighL.z * srcThighL.z) +
		std::sqrt(srcShinL.x * srcShinL.x + srcShinL.y * srcShinL.y + srcShinL.z * srcShinL.z);
	const float tgtLegLen = 0.3489f + 0.3981f;
	const float expectedScale = tgtLegLen / srcLegLen;

	clip.root_positions.resize(3);
	for (size_t f = 0; f < 3; ++f)
	{
		const Quaternion qLT = clip.bone_rotations[f * clip.bone_count + 1];
		const Quaternion qLK = qLT * clip.bone_rotations[f * clip.bone_count + 3];
		const Quaternion qRT = clip.bone_rotations[f * clip.bone_count + 2];
		const Quaternion qRK = qRT * clip.bone_rotations[f * clip.bone_count + 4];
		const float dSrcAnkL = srcHipToL.y + qLT.Rotate(srcThighL).y + qLK.Rotate(srcShinL).y;
		const float dSrcAnkR = srcHipToR.y + qRT.Rotate(srcThighR).y + qRK.Rotate(srcShinR).y;
		const float srcLowOffsetY = (std::min)(dSrcAnkL, dSrcAnkR);
		// Plant lowest source ankle at Y = 0.0 on frames 0..1, and jump +0.30 m on frame 2.
		clip.root_positions[f] = {0.0f, -srcLowOffsetY + (f == 2 ? 0.30f : 0.0f), 0.0f};
	}

	std::vector<float> matchedRootY;
	float matchedLift = 0.0f;
	Check(ComputeSourceMatchedRootY(clip, offsets, present, matchedRootY, matchedLift,
	                                kDefaultFootSoleClearanceM, kDefaultToeSoleClearanceM),
	      "source matched root y activates on matching Gakumas gkclip");
	Check(matchedRootY.size() == 3, "compensated root Y covers every frame");

	auto tgtLowAnkY = [&](size_t f)
	{
		const Quaternion qLT = clip.bone_rotations[f * clip.bone_count + 1];
		const Quaternion qLK = qLT * clip.bone_rotations[f * clip.bone_count + 3];
		const Quaternion qRT = clip.bone_rotations[f * clip.bone_count + 2];
		const Quaternion qRK = qRT * clip.bone_rotations[f * clip.bone_count + 4];
		const float dL = offsets[1].y + qLT.Rotate(offsets[3]).y + qLK.Rotate(offsets[5]).y;
		const float dR = offsets[2].y + qRT.Rotate(offsets[4]).y + qRK.Rotate(offsets[6]).y;
		return (std::min)(dL, dR);
	};
	const float rawAnkStand = clip.root_positions[0].y + tgtLowAnkY(0);
	const float rawAnkCrouch = clip.root_positions[1].y + tgtLowAnkY(1);
	if (scale == 0.080f)
		Check(std::fabs(rawAnkCrouch - rawAnkStand) > 0.025f,
		      "upstream 0.080 fixture reproduces >2.5 cm ankle height drift");
	else
		Check(std::fabs(rawAnkCrouch - rawAnkStand) > 0.01f, "local scale reproduces ankle drift");

	const float compAnkStand = matchedRootY[0] + matchedLift + tgtLowAnkY(0);
	const float compAnkCrouch = matchedRootY[1] + matchedLift + tgtLowAnkY(1);
	const float compAnkJump = matchedRootY[2] + matchedLift + tgtLowAnkY(2);
	std::printf("scale=%.5f drift_mm=%.5f corrected_mm=%.5f jump_mm=%.4f\n", scale,
	            1000.f * std::fabs(rawAnkCrouch - rawAnkStand), 1000.f * std::fabs(compAnkCrouch - compAnkStand),
	            1000.f * (compAnkJump - compAnkStand));
	Check(std::fabs(compAnkCrouch - compAnkStand) < 1e-5f,
	      "source-matched root Y keeps planted ankle flat across stand and crouch");
	Check(std::fabs((compAnkJump - compAnkStand) - expectedScale * 0.30f) < 1e-5f,
	      "source-matched root Y scales aerial jump height proportionally");

	// Guards: unsupported root_scale (GVHMR=1.0, custom profile=0.07184), non-gkclip, non-Gakumas leg axis.
	std::vector<float> guardRootY;
	float guardLift = 0.0f;
	MotionClip gvhmr = clip;
	gvhmr.root_scale = 1.0f;
	Check(!ComputeSourceMatchedRootY(gvhmr, offsets, present, guardRootY, guardLift) && guardRootY.empty(),
	      "GVHMR 1.0 root_scale skips MMD compensation");
	MotionClip customScale = clip;
	customScale.root_scale = 0.07184f;
	Check(!ComputeSourceMatchedRootY(customScale, offsets, present, guardRootY, guardLift) && guardRootY.empty(),
	      "custom pre-fitted 0.07184 root_scale skips MMD compensation");
	MotionClip legacyClip = clip;
	legacyClip.format = MotionClip::Format::kLegacyGkmo;
	Check(!ComputeSourceMatchedRootY(legacyClip, offsets, present, guardRootY, guardLift) && guardRootY.empty(),
	      "legacy gkmo skips MMD compensation");
	auto nonGakumasOffsets = offsets;
	nonGakumasOffsets[3] = {0.0f, -0.35f, 0.0f};
	Check(!ComputeSourceMatchedRootY(clip, nonGakumasOffsets, present, guardRootY, guardLift) && guardRootY.empty(),
	      "non-Gakumas vertical-Y leg rig skips MMD compensation");

	// Runtime IdolController integration: UpdateClipGroundAnchor stores compensatedRootY and
	// ApplyMotionToBinding linearly interpolates it between frames.
	IdolController ctrl;
	std::array<void*, 21> fakeBones{};
	for (int hid : {0, 1, 2, 3, 4, 5, 6, 19, 20})
		fakeBones[hid] = reinterpret_cast<void*>(static_cast<uintptr_t>(0x1000 + hid));
	static std::array<Vector3, 21> s_offsets;
	s_offsets = offsets;
	static Vector3 s_writtenRootPos{};
	ctrl.fnGetLocalPosition = [](void* t, float* out)
	{
		const auto hid = static_cast<int>(reinterpret_cast<uintptr_t>(t) - 0x1000);
		out[0] = s_offsets[hid].x;
		out[1] = s_offsets[hid].y;
		out[2] = s_offsets[hid].z;
	};
	ctrl.fnSetWorldPosition = [](void* t, float x, float y, float z)
	{
		if (t == reinterpret_cast<void*>(0x1000)) s_writtenRootPos = {x, y, z};
	};
	IdolBoneBinding binding;
	binding.actor = reinterpret_cast<void*>(0xA001);
	binding.actorTransform = reinterpret_cast<void*>(0xA002);
	binding.rootTransform = fakeBones[0];
	binding.bindPoseCaptured = true;
	binding.boneHids.assign({0, 1, 2, 3, 4, 5, 6, 19, 20});
	binding.boneTransforms.assign(9, nullptr);
	for (size_t i = 0; i < binding.boneHids.size(); ++i)
		binding.boneTransforms[i] = fakeBones[binding.boneHids[i]];
	binding.restRotations.assign(9, Quaternion::Identity());
	binding.restLocals.assign(9, Quaternion::Identity());
	binding.boundBoneCount = 9;
	ctrl.UpdateClipGroundAnchor(binding, clip);
	Check(binding.compensatedRootY.empty(), "default retains the original root path");
	const float originalLift = binding.groundLift;
	ctrl.SetSourceMatchedGrounding(true);
	ctrl.UpdateClipGroundAnchor(binding, clip);
	Check(binding.clipGroundAnchored && binding.compensatedRootY.size() == 3,
	      "IdolController::UpdateClipGroundAnchor populates compensatedRootY");
	ctrl.ApplyMotionToBinding(binding, clip, 0.5f / clip.fps, -1.0f);
	const float expectedMidRootY = 0.5f * (matchedRootY[0] + matchedRootY[1]) + matchedLift;
	Check(std::fabs(s_writtenRootPos.y - expectedMidRootY) < 1e-4f,
	      "ApplyMotionToBinding interpolates compensatedRootY + groundLift smoothly");
	ctrl.rootHeightCalibration.enabled = true;
	ctrl.UpdateClipGroundAnchor(binding, clip);
	Check(binding.compensatedRootY.empty() && binding.groundLift == originalLift,
	      "a recorded height profile takes precedence, including a zero height adjustment");
	ctrl.rootHeightCalibration.enabled = false;
	ctrl.UpdateClipGroundAnchor(binding, customScale);
	Check(binding.compensatedRootY.empty(), "switching to a custom clip clears the cached root path");
}
