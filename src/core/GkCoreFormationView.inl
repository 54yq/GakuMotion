// Included in Core. The ensemble owns playback and restoration. This snapshot
// adapts that roster to the slot-based control and Web Panel contracts.
		StageFormation formation;
		int primarySourceIndex{0};

		MotionPlayer* PlayerForActor(void* actor)
		{
			if (actor && actor == player.controller.targetActor) return &player;
			for (const auto& follower : ensemble.Followers())
				if (follower.player && actor && actor == follower.player->controller.targetActor) return follower.player.get();
			return nullptr;
		}

		MotionPlayer* TrackForSlot(int index)
		{
			if (index == 0) return &player;
			const auto& followers = ensemble.Followers();
			return index > 0 && static_cast<size_t>(index - 1) < followers.size()
				? followers[index - 1].player.get() : nullptr;
		}

		void RefreshFormationView()
		{
			const auto* motion = CurrentMotion();
			StageFormation next;
			next.actorEpoch = sceneActorRegistry.Epoch();
			next.available = !sceneActorRegistry.Entries().empty();
			next.verified = next.available && !ensembleRestoreUnconfirmed;
			next.active = ensemble.HasFollowers();
			next.isGroupSong = motion && motion->isGroup;
			next.trackPositionCount = next.isGroupSong ? (std::max)(1, motion->positionCount) : 1;
			next.slotCount = (std::max)({1, next.trackPositionCount,
				static_cast<int>(sceneActorRegistry.Entries().size()), static_cast<int>(ensemble.Followers().size() + 1)});
			next.selectedSlotIndex = std::clamp(formation.selectedSlotIndex, 0, next.slotCount - 1);
			next.notice = ensembleNotice;
			next.slots.resize(static_cast<size_t>(next.slotCount));
			for (int i = 0; i < next.slotCount; ++i)
			{
				auto& slot = next.slots[i];
				slot.slotIndex = i;
				slot.isOverflow = i >= next.trackPositionCount;
				const auto* track = TrackForSlot(i);
				if (!track) continue;
				const auto& ctrl = track->controller;
				const auto* entry = sceneActorRegistry.Find(ctrl.targetActor);
				if (!entry) continue;
				slot.actorToken = entry->token;
				slot.actorInstanceId = entry->instanceId;
				slot.character = entry->character;
				slot.displayName = entry->displayName;
				slot.shortName = entry->character;
				slot.occupied = true;
				slot.offset = ctrl.initialPositionOffset;
				slot.yawDegrees = ctrl.initialYawDegrees;
				slot.facialWeights = ctrl.facialWeights;
				slot.sourceSlotIndex = i == 0 ? primarySourceIndex : ensemble.Followers()[i - 1].sourceSlotIndex;
				slot.placementDirty = i < static_cast<int>(formation.slots.size()) &&
					formation.slots[i].actorToken == slot.actorToken && formation.slots[i].placementDirty;
				slot.physicsBackend = i == 0 ? (physicsMonitor.actual == 2 ? "native" : physicsMonitor.actual == 1 ? "fallback" : "off")
					: static_cast<size_t>(i - 1) < followerPhysicsStatus.size() ? followerPhysicsStatus[i - 1] : "";
			}
			const auto sameSlot = [](const StageSlotState& a, const StageSlotState& b) {
				return a.actorToken == b.actorToken && a.actorInstanceId == b.actorInstanceId &&
					a.sourceSlotIndex == b.sourceSlotIndex && a.offset.x == b.offset.x && a.offset.y == b.offset.y &&
					a.offset.z == b.offset.z && a.yawDegrees == b.yawDegrees && a.placementDirty == b.placementDirty &&
					a.facialWeights.overall == b.facialWeights.overall && a.facialWeights.brow == b.facialWeights.brow &&
					a.facialWeights.eye == b.facialWeights.eye && a.facialWeights.mouth == b.facialWeights.mouth;
			};
			const bool changed = next.actorEpoch != formation.actorEpoch || next.active != formation.active ||
				next.verified != formation.verified || next.trackPositionCount != formation.trackPositionCount ||
				next.isGroupSong != formation.isGroupSong || next.selectedSlotIndex != formation.selectedSlotIndex ||
				!std::equal(next.slots.begin(), next.slots.end(), formation.slots.begin(), formation.slots.end(), sameSlot);
			next.revision = formation.revision + static_cast<uint64_t>(changed);
			formation = std::move(next);
		}

		bool HasSlot(int index) const noexcept
		{
			return index >= 0 && static_cast<size_t>(index) < formation.slots.size();
		}

		bool SelectSlot(int index)
		{
			if (!HasSlot(index)) return false;
			if (formation.selectedSlotIndex != index)
			{
				formation.selectedSlotIndex = index;
				++formation.revision;
			}
			return true;
		}

		bool SetSlotOffset(int index, const Vector3& offset, float yaw)
		{
			if (!HasSlot(index) || !CameraFinite(offset) || !std::isfinite(yaw)) return false;
			if (index == 0)
			{
				if (!player.controller.SetInitialPositionOffset(offset) || !SetInitialYaw(yaw)) return false;
			}
			else
			{
				const auto& followers = ensemble.Followers();
				const auto at = static_cast<size_t>(index - 1);
				if (at >= followers.size()) return false;
				const auto& slot = followers[at];
				if (!ensemble.SetPosition(at, slot.actorToken, formation.actorEpoch, slot.bindingGeneration, offset, sceneActorRegistry) ||
					!ensemble.SetYaw(at, slot.actorToken, formation.actorEpoch, slot.bindingGeneration, yaw, sceneActorRegistry))
					return false;
			}
			formation.slots[index].placementDirty = true;
			RefreshFormationView();
			return true;
		}

		bool ResetSlotOffset(int index)
		{
			if (!HasSlot(index)) return false;
			return SetSlotOffset(index, ComputeDefaultSlotOffset(CurrentMotion(), index, {}, formation.slots),
				ComputeDefaultSlotYaw(CurrentMotion(), index));
		}

		bool SaveSlotOffset(int index)
		{
			if (!HasSlot(index)) return false;
			const auto* motion = CurrentMotion();
			const auto& slot = formation.slots[index];
			if (motion && motion->isGroup && index < motion->positionCount)
			{
				std::string error;
				if (!UpdateTrackInfoJsonPositionPlacement(MotionPathFromUtf8(motion->dir), index + 1,
					slot.offset.x, slot.offset.y, slot.offset.z, slot.yawDegrees, error))
				{
					LogWarn("[GakuMotion][Formation] Cannot save position: " + error);
					return false;
				}
				BeginLibraryRefresh();
			}
			else if (index != 0 || !SaveInitialPosition()) return false;
			formation.slots[index].placementDirty = false;
			++formation.revision;
			return true;
		}

		bool SwapSlots(int from, int to)
		{
			if (!HasSlot(from) || !HasSlot(to) || from == to || ensembleRestoreUnconfirmed ||
				player.state == PlaybackState::Playing || player.state == PlaybackState::Paused) return false;
			// The primary is the native audio and camera anchor. Followers may
			// move or exchange their independent bindings while transport is idle.
			if (from == 0 || to == 0) return false;
			if (!formation.slots[from].occupied) std::swap(from, to);
			if (!formation.slots[from].occupied) return false;
			if (!ensemble.SwapFollowerSlots(static_cast<size_t>(from - 1), static_cast<size_t>(to - 1),
				sceneActorRegistry))
			{
				if (ensemble.RestoreUnconfirmed()) ensembleRestoreUnconfirmed = true;
				return false;
			}
			++injectionSession;
			RefreshFormationView();
			return true;
		}

		bool SetSlotSource(int index, int source)
		{
			const auto* motion = CurrentMotion();
			if (!HasSlot(index) || !motion || !motion->isGroup || source < 0 || source >= motion->positionCount ||
				player.state == PlaybackState::Playing || player.state == PlaybackState::Paused) return false;
			if (index == 0)
			{
				if (source == primarySourceIndex) return true;
				// The primary loads the track's main audio and camera alongside
				// its motion. The source directory for that role is position 1.
				return false;
			}
			const auto slot = static_cast<size_t>(index - 1);
			const auto& followers = ensemble.Followers();
			if (slot >= followers.size() || !followers[slot].player) return false;
			MotionEntry entry = *motion;
			entry.dir = motion->SlotDirectory(source + 1);
			const auto selected = std::find_if(motion->positions.begin(), motion->positions.end(),
				[&](const auto& value) { return value.slot == source + 1; });
			if (selected != motion->positions.end() && selected->hasTiming)
			{
				entry.timing.motion = selected->motionTiming;
				entry.timing.facial = selected->facialTiming;
			}
			const auto& follower = followers[slot];
			if (!ensemble.Set(slot, follower.actorToken, formation.actorEpoch, entry, follower.offsetSeconds,
				sceneActorRegistry, player, globalOverrides, masterOverridesEnabled, nullptr, source))
			{
				if (ensemble.RestoreUnconfirmed()) ensembleRestoreUnconfirmed = true;
				return false;
			}
			++injectionSession;
			RefreshFormationView();
			return true;
		}

		bool SetSlotFacialWeights(int slot, const FacialWeights& weights)
		{
			auto* track = TrackForSlot(slot);
			const auto valid = [](float value) { return std::isfinite(value) && value >= 0.0f && value <= 2.0f; };
			if (!track || !valid(weights.overall) || !valid(weights.brow) || !valid(weights.eye) || !valid(weights.mouth))
				return false;
			track->controller.facialWeights = weights;
			RefreshFormationView();
			return true;
		}
