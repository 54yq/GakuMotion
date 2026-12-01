#pragma once

#include "GuiLibraryHelpers.hpp"
#include <algorithm>
#include <cstdio>

#ifdef GKMOTION_GUI_ACTIVE
namespace GakuMotion
{
	inline float ImportModalScale()
	{
		const float hostScale = GakuMotion::host::GetCurrentUiScale();
		const float fontScale = ImGui::GetFontSize() > 0.0f ? (ImGui::GetFontSize() / 16.0f) : 1.0f;
		return (std::max)(1.0f, (std::max)(hostScale, fontScale));
	}

	inline void DrawImportErrorModal(GuiOverlay& overlay, float uiScale)
	{
		if (!overlay.importErrorModalOpen) return;

		ImGui::OpenPopup("导入失败##import_error_modal");
		const ImGuiViewport* vp = ImGui::GetMainViewport();
		const ImVec2 center = vp->GetWorkCenter();
		const ImVec2 workSize = vp->WorkSize;
		const auto& style = ImGui::GetStyle();

		const std::string& detail = !overlay.importErrorDetail.empty()
			? overlay.importErrorDetail
			: std::string("原生导入遇到未知错误，请查看导入日志");

		const float minWidth = (std::min)(540.0f * uiScale, (std::max)(1.0f, workSize.x - 32.0f));
		const float maxWidth = (std::max)(minWidth, (std::min)(860.0f * uiScale, workSize.x * 0.78f));
		const float textWidth = ImGui::CalcTextSize(detail.c_str()).x + 2.0f * style.WindowPadding.x + 48.0f * uiScale;
		const float errorWidth = std::clamp(textWidth, minWidth, maxWidth);

		const float wrapWidth = (std::max)(120.0f, errorWidth - 2.0f * style.WindowPadding.x - 2.0f * style.FramePadding.x - style.ScrollbarSize);
		const ImVec2 wrappedSize = ImGui::CalcTextSize(detail.c_str(), nullptr, false, wrapWidth);
		const float frameH = ImGui::GetFrameHeight();
		const float buttonH = (std::max)(28.0f * uiScale, frameH);
		const float headerAndFooter = frameH * 2.5f + buttonH + 4.0f * style.ItemSpacing.y + 2.0f * style.WindowPadding.y;
		const float minHeight = (std::min)(300.0f * uiScale, (std::max)(1.0f, workSize.y - 32.0f));
		const float maxHeight = (std::max)(minHeight, workSize.y * 0.80f);
		const float desiredHeight = wrappedSize.y + 2.0f * style.FramePadding.y + 24.0f * uiScale + headerAndFooter;
		const float errorHeight = std::clamp(desiredHeight, minHeight, maxHeight);

		ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
		ImGui::SetNextWindowSize(ImVec2(errorWidth, errorHeight), ImGuiCond_Appearing);
		ImGui::SetNextWindowSizeConstraints(
			ImVec2((std::min)(400.0f * uiScale, workSize.x * 0.9f), (std::min)(220.0f * uiScale, workSize.y * 0.9f)),
			ImVec2((std::max)(1.0f, workSize.x - 16.0f), (std::max)(1.0f, workSize.y - 16.0f)));
		ImGui::SetNextWindowFocus();

		if (ImGui::BeginPopupModal("导入失败##import_error_modal", &overlay.importErrorModalOpen, 0))
		{
			ImGui::Spacing();
			ImGui::TextColored(GuiTheme::WarningColor(), "导入遇到错误：");
			ImGui::Spacing();

			const float footerReserve = buttonH + 2.0f * style.ItemSpacing.y;
			const float boxHeight = (std::max)(80.0f * uiScale, ImGui::GetContentRegionAvail().y - footerReserve);
			ImGui::BeginChild("##import_error_box", ImVec2(-1, boxHeight), true);
			ImGui::TextWrapped("%s", detail.c_str());
			ImGui::EndChild();

			ImGui::Spacing();
			const float closeW = (std::max)(96.0f * uiScale, ImGui::CalcTextSize("关闭").x + 2.0f * style.FramePadding.x);
			if (ImGui::Button("关闭", ImVec2(closeW, buttonH)))
			{
				overlay.importErrorModalOpen = false;
				overlay.importErrorDetail.clear();
				ImGui::CloseCurrentPopup();
			}
			ImGui::EndPopup();
		}
	}

	// 导入进度条与 Spinning 弹窗（与 Core importProgress 实时绑定）
	inline void DrawImportProgressModal(GuiOverlay& overlay, const GuiContext& ctx)
	{
		const float uiScale = ImportModalScale();
		const ImGuiViewport* vp = ImGui::GetMainViewport();
		const ImVec2 center = vp->GetWorkCenter();
		const ImVec2 workSize = vp->WorkSize;
		const auto& style = ImGui::GetStyle();

		if (overlay.isImporting)
		{
			const double now = ImGui::GetTime();
			float displayProgress = 0.0f;
			std::string displayStatus = overlay.importStatusText.empty() ? "正在导入演出曲目..." : overlay.importStatusText;
			bool indeterminate = false;

			if (ctx.importProgress != nullptr)
			{
				const auto* prog = ctx.importProgress;
				if (prog->active || ctx.importBusy) overlay.awaitingImportStart = false;

				const bool staleSuccess = overlay.awaitingImportStart && prog->finished && prog->succeeded &&
					now < overlay.importStartTime + 0.25;
				if (!staleSuccess && prog->finished)
				{
					overlay.awaitingImportStart = false;
					if (prog->succeeded)
					{
						if (now >= overlay.importMinDisplayUntil)
						{
							overlay.isImporting = false;
							ImGui::OpenPopup("导入曲目中##import_progress_modal");
							if (ImGui::BeginPopupModal("导入曲目中##import_progress_modal", nullptr,
							                           ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove))
							{
								ImGui::CloseCurrentPopup();
								ImGui::EndPopup();
							}
							return;
						}
						displayProgress = 1.0f;
						displayStatus = !prog->statusText.empty() ? prog->statusText : "导入完成";
					}
					else
					{
						overlay.isImporting = false;
						overlay.importErrorDetail = !prog->errorDetail.empty()
							? prog->errorDetail
							: (!ctx.playlistNotice.empty() ? ctx.playlistNotice : "原生导入遇到未知错误，请查看导入日志");
						overlay.importErrorModalOpen = true;
						ImGui::OpenPopup("导入曲目中##import_progress_modal");
						if (ImGui::BeginPopupModal("导入曲目中##import_progress_modal", nullptr,
						                           ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove))
						{
							ImGui::CloseCurrentPopup();
							ImGui::EndPopup();
						}
						DrawImportErrorModal(overlay, uiScale);
						return;
					}
				}
				else if (!staleSuccess)
				{
					displayProgress = prog->progress;
					if (!prog->statusText.empty()) displayStatus = prog->statusText;
					else if (!prog->stage.empty()) displayStatus = prog->stage;
					else displayStatus = "正在处理演出数据...";
				}
			}
			else
			{
				if (ctx.importBusy) overlay.awaitingImportStart = false;
				if (!ctx.importBusy && (!overlay.awaitingImportStart || now >= overlay.importMinDisplayUntil))
				{
					overlay.isImporting = false;
					overlay.awaitingImportStart = false;
					ImGui::OpenPopup("导入曲目中##import_progress_modal");
					if (ImGui::BeginPopupModal("导入曲目中##import_progress_modal", nullptr,
					                           ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove))
					{
						ImGui::CloseCurrentPopup();
						ImGui::EndPopup();
					}
					return;
				}
				indeterminate = true;
				displayProgress = 0.5f;
			}

			ImGui::OpenPopup("导入曲目中##import_progress_modal");
			const float spinnerRadius = 14.0f * uiScale;
			const float spinnerThickness = (std::max)(2.5f, 3.0f * uiScale);
			const float barHeight = (std::max)(18.0f * uiScale, ImGui::GetFrameHeight() * 0.85f);
			const float modalW = (std::min)((std::max)(420.0f * uiScale, ImGui::GetFontSize() * 24.0f),
				(std::max)(1.0f, workSize.x - 32.0f));
			const float modalH = (std::min)((std::max)(155.0f * uiScale,
				spinnerRadius * 2.0f + ImGui::GetTextLineHeight() + barHeight + 5.0f * style.ItemSpacing.y +
				ImGui::GetFrameHeight() + 2.0f * style.WindowPadding.y),
				(std::max)(1.0f, workSize.y - 32.0f));

			ImGui::SetNextWindowPos(center, ImGuiCond_Always, ImVec2(0.5f, 0.5f));
			ImGui::SetNextWindowSize(ImVec2(modalW, modalH), ImGuiCond_Always);
			ImGui::SetNextWindowFocus();

			if (ImGui::BeginPopupModal("导入曲目中##import_progress_modal", nullptr,
			                           ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove))
			{
				ImGui::Spacing();
				ImGui::SetCursorPosX(ImGui::GetWindowWidth() * 0.5f - spinnerRadius);
				DrawSpinner("##import_spinner", spinnerRadius, spinnerThickness, GuiTheme::InfoColor());

				ImGui::Spacing();
				ImGui::TextColored(GuiTheme::HighlightColor(), "%s", displayStatus.c_str());

				ImGui::Spacing();
				if (indeterminate)
				{
					ImGui::ProgressBar(displayProgress, ImVec2(-1, barHeight), "处理中...");
				}
				else
				{
					char pctBuf[32];
					std::snprintf(pctBuf, sizeof(pctBuf), "%.0f%%", displayProgress * 100.0f);
					ImGui::ProgressBar(displayProgress, ImVec2(-1, barHeight), pctBuf);
				}

				ImGui::EndPopup();
			}
			return;
		}

		DrawImportErrorModal(overlay, uiScale);
	}
} // namespace GakuMotion
#endif
