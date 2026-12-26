// SPDX-License-Identifier: MIT
#pragma once

#include "GakuStageCapture.h"
#include "GkWebPanelBridge.hpp"
#include <chrono>
#include <cstring>
#include <mutex>

namespace GakuMotion::webpanel
{
	// Only a ticket crosses ticks. Never hold Core's mutex across a call
	// into another DLL, and never retain a Loader service table.
	class StageCaptureClient
	{
		using Service = GakuStageCaptureServiceV1;
		using State = GakuStageCaptureStateV1;
		using Time = std::chrono::steady_clock;
		bool (*resolve_)(Service&);
		std::mutex mutex_;
		uint64_t ticket_{};
		bool whole_{}, photo_{}, playing_{}, stopping_{}, draining_{};
		Time::time_point lastContact_{};
		std::string notice_;

		bool Resolve(Service& api) const
		{
			return resolve_(api) && api.abiVersion == GAKU_STAGE_CAPTURE_VERSION &&
				api.structSize >= sizeof(api) && api.command && api.update;
		}

		static bool Options(const jsonlite::Value& params, bool whole, std::string& result)
		{
			result = "{\"op\":\"start\",\"whole\":" + JBool(whole);
			for (const auto key : {"size", "encoder", "format", "audioCodec", "rateControl"})
			{
				const auto* v = params.Find(key);
				if (!v) continue;
				if (!v->IsString() || v->stringValue.size() > 32) return false;
				result += "," + JString(key) + ":" + JString(v->stringValue);
			}
			for (const auto key : {"fps", "width", "height", "audioKbps", "bitrateMbps", "peakMbps", "customCq"})
			{
				const auto* v = params.Find(key);
				if (!v) continue;
				if (!v->IsNumber() || !std::isfinite(v->numberValue) || v->numberValue < 0 ||
					v->numberValue > 4096 || std::floor(v->numberValue) != v->numberValue) return false;
				result += "," + JString(key) + ":" + JNum(v->numberValue);
			}
			if (const auto* v = params.Find("audio"); v && !v->IsBool()) return false;
			result += ",\"audio\":" + JBool(params.BoolPath("audio", true)) + "}";
			return true;
		}

		void Release(Core& core)
		{
			if (ticket_) core.ReleaseCapture();
			ticket_ = 0;
			playing_ = whole_ = photo_ = stopping_ = draining_ = false;
		}

		CmdResult View(Core& core, const State& state, bool available)
		{
			const bool own = ticket_ && state.ticket == ticket_;
			const bool busy = state.busy || ticket_;
			const bool showWhole = own && whole_;
			double duration = 0;
			{
				std::lock_guard lock(core.stateMutex);
				duration = core.player.TimelineDuration();
			}
			const std::string phase = own && (draining_ || stopping_) ? "finishing" :
				(ticket_ && !own && !state.busy) ? "finishing" : state.phase[0] ? state.phase : "idle";
			return CmdResult::Ok("{\"available\":" + JBool(available) +
				",\"busy\":" + JBool(busy) + ",\"owned\":" + JBool(own) +
				",\"whole\":" + JBool(showWhole) + ",\"phase\":" + JString(phase) +
				",\"message\":" + JString(state.message[0] ? state.message : notice_) +
				",\"path\":" + JString(state.path) + ",\"photoPath\":" + JString(state.photoPath) +
				",\"elapsed\":" + JNum(state.elapsed) + ",\"duration\":" + JNum(duration) +
				",\"canPlay\":" + JBool(available && !busy && core.CanStartCapture()) +
				",\"encoded\":" + std::to_string(state.encoded) + ",\"repeats\":" + std::to_string(state.repeats) + "}");
		}

		void Drain(Core& core, const Service& api)
		{
			core.EndCapturePlayback();
			playing_ = false;
			State state{};
			const auto status = api.command("status", ticket_, "{}", &state);
			if (status == GAKU_E_UNAVAILABLE) return;
			if (status != GAKU_OK || !state.busy || state.ticket != ticket_) Release(core);
			else lastContact_ = Time::now();
		}

	public:
		explicit StageCaptureClient(bool (*resolve)(Service&)) : resolve_(resolve) {}

		CmdResult Command(Core& core, const jsonlite::Value& params)
		{
			const auto op = params.StringPath("op", "");
			const bool start = op == "start", photo = op == "photo";
			if (!start && !photo && op != "status" && op != "stop" && op != "openMovie" && op != "openPhoto")
				return CmdResult::Err("invalid_params", "未知拍摄操作");
			if (const auto* v = params.Find("whole"); start && v && !v->IsBool())
				return CmdResult::Err("invalid_params", "录制方式无效");
			const bool whole = start && params.BoolPath("whole", true);
			std::string options = photo ? "{\"op\":\"take\",\"save\":true}" : "{}";
			if (start && !Options(params, whole, options))
				return CmdResult::Err("invalid_params", "请检查拍摄参数");

			std::lock_guard lock(mutex_);
			Service api{};
			State state{};
			if (!Resolve(api))
			{
				constexpr auto missing = "未连接拍摄服务，请启用支持拍摄接口的 GakuStage";
				if (op != "status") return CmdResult::Err("unavailable", missing);
				std::snprintf(state.message, sizeof(state.message), "%s", missing);
				return View(core, state, false);
			}
			if (op == "stop" && (!ticket_ || photo_))
				return CmdResult::Err("not_allowed", "没有由 Motion 启动的录像");
			if (start || photo)
			{
				if (ticket_ || !core.ReserveCapture(whole))
					return CmdResult::Err("busy", whole ? "请载入动作并确认当前场景和实时播放时钟可用" : "已有拍摄或录制时钟正在使用");
			}
			const auto status = api.command(op.c_str(), ticket_, options.c_str(), &state);
			if (start || photo)
			{
				if (status == GAKU_OK && state.ticket && state.busy)
				{
					ticket_ = state.ticket;
					photo_ = photo;
					whole_ = whole;
					lastContact_ = Time::now();
					notice_.clear();
				}
				else
				{
					core.ReleaseCapture();
					if (status == GAKU_OK) return CmdResult::Err("failed", "拍摄服务未返回有效凭据");
				}
			}
			if (status != GAKU_OK)
			{
				if (op == "stop" && status == GAKU_E_UNAVAILABLE) stopping_ = true;
				return CmdResult::Err(status == GAKU_E_CONFLICT ? "busy" : "failed",
					state.message[0] ? state.message : "拍摄服务暂忙，请稍后重试");
			}
			if (op == "stop") draining_ = true;
			return View(core, state, true);
		}

		// Invoked once per game tick, even with the Web panel closed.
		void Tick(Core& core)
		{
			std::unique_lock lock(mutex_, std::try_to_lock);
			if (!lock || !ticket_) return;
			Service api{};
			const bool connected = Resolve(api);
			if (!connected || Time::now() - lastContact_ > std::chrono::seconds(15))
			{
				notice_ = "与拍摄服务的连接已中断";
				if (connected && !photo_) {
					State state{};
					api.command("stop", ticket_, "{}", &state);
				}
				Release(core);
				return;
			}
			if (!photo_ && !draining_ && (stopping_ || core.CaptureShouldStop()))
			{
				State state{};
				stopping_ = true;
				if (api.command("stop", ticket_, "{}", &state) == GAKU_E_UNAVAILABLE) return;
				draining_ = true;
			}
			if (draining_) return Drain(core, api);

			uint32_t requestPlay = 0;
			auto status = api.update(ticket_, playing_, &requestPlay);
			if (status == GAKU_OK && requestPlay && !playing_ && whole_)
			{
				if (!core.StartCapturePlayback())
				{
					notice_ = "动作或场景已改变，已取消整曲录制";
					stopping_ = true;
					return;
				}
				playing_ = true;
				status = api.update(ticket_, 1, &requestPlay);
			}
			if (status == GAKU_E_UNAVAILABLE) return;
			if (status != GAKU_OK)
			{
				draining_ = true;
				Drain(core, api);
			}
			else lastContact_ = Time::now();
		}

		bool BlocksCover()
		{
			std::lock_guard lock(mutex_);
			if (ticket_) return true;
			Service api{};
			State state{};
			return Resolve(api) && (api.command("status", 0, "{}", &state) != GAKU_OK || state.busy);
		}

		void Shutdown(Core& core)
		{
			std::lock_guard lock(mutex_);
			Service api{};
			State state{};
			if (ticket_ && !photo_ && Resolve(api)) api.command("stop", ticket_, "{}", &state);
			Release(core);
		}
	};
}
