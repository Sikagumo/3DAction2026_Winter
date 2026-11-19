#include "../../Lib/ImGui/imgui.h"
#include "UILayoutController.h"

void UILayoutController::Draw(void)
{
	const ImVec2 DISPLAY = ImGui::GetIO().DisplaySize;
	if (DISPLAY.x != display_.x || DISPLAY.y != display_.y || isEditMode_ != isPrevEditMode_)
	{
		// 画面サイズの変更や編集モードの切替時は、コード側の値で配置し直す
		for (auto& panel : panels_)
		{
			panel.applyPending_ = true;
		}
		display_ = DISPLAY;
		isPrevEditMode_ = isEditMode_;
	}

	for (auto& panel : panels_)
	{
		DrawPanel(panel);
	}

	if (isEditable_ && isShowEditor_)
	{
		DrawEditor();
	}
}

bool UILayoutController::Save(const std::filesystem::path& path)
{
	std::ofstream ofs(path.empty() ? saveFile_ : path);
	if (!ofs)
	{
		return false;
	}

	for (const auto& panel : panels_)
	{
		ofs << std::format("{} {} {} {} {} {} {}\n", panel.id, static_cast<int>(panel.anchor),
			panel.offset.x, panel.offset.y, panel.size.x, panel.size.y, panel.visible ? 1 : 0);
	}

	return static_cast<bool>(ofs);
}

bool UILayoutController::Load(const std::filesystem::path& path)
{
	std::ifstream ifs(path.empty() ? saveFile_ : path);
	if (!ifs)
	{
		return false;
	}

	std::string line;
	while (std::getline(ifs, line))
	{
		std::istringstream iss(line);
		std::string id;
		int anchor = 0;
		int visible = 1;
		ImVec2 offset = {};
		ImVec2 size = {};
		if (!(iss >> id >> anchor >> offset.x >> offset.y >> size.x >> size.y >> visible))
		{
			continue;
		}
		if (anchor < 0 || anchor >= static_cast<int>(ANCHOR::MAX))
		{
			continue;
		}

		Panel* panel = Find(id);
		if (panel == nullptr)
		{
			Panel placeholder;
			placeholder.id = id;
			panels_.push_back(std::move(placeholder));
			panel = &panels_.back();
		}
		panel->anchor = static_cast<ANCHOR>(anchor);
		panel->offset = offset;
		panel->size = size;
		panel->visible = (visible != 0);
		panel->applyPending_ = true;
	}

	return true;
}

void UILayoutController::SetEditable(bool isEditable)
{
	isEditable_ = isEditable;
	if (!isEditable_)
	{
		isEditMode_ = false;
	}
}

void UILayoutController::Add(Panel panel)
{
	std::ranges::replace(panel.id, ' ', '_');

	if (Panel* exist = Find(panel.id))
	{
		exist->title = std::move(panel.title);
		exist->autoResize = panel.autoResize;
		exist->noTitleBar = panel.noTitleBar;
		exist->debugOnly = panel.debugOnly;
		exist->draw = std::move(panel.draw);
		return;
	}

	panel.applyPending_ = true;
	panels_.push_back(std::move(panel));
}

void UILayoutController::Unbind(std::string_view id)
{
	if (Panel* panel = Find(id))
	{
		panel->draw = nullptr;
	}
}

UILayoutController::Panel* UILayoutController::Find(std::string_view id)
{
	for (auto& panel : panels_)
	{
		if (panel.id == id)
		{
			return &panel;
		}
	}
	return nullptr;
}

ImVec2 UILayoutController::GetAnchorPoint(ANCHOR anchor) const
{
	const ImVec2 RATIO = GetAnchorRatio(anchor);
	return ImVec2(display_.x * RATIO.x, display_.y * RATIO.y);
}

void UILayoutController::DrawPanel(Panel& panel)
{
	if (!panel.draw || !panel.visible)
	{
		return;
	}
	if (panel.debugOnly && !isEditable_)
	{
		return;
	}

	const ImVec2 RATIO = GetAnchorRatio(panel.anchor);
	const ImVec2 ANCHOR_POINT = GetAnchorPoint(panel.anchor);

	// 編集中はユーザー操作を優先し、必要な時だけコード側の値を押し込む
	const bool IS_FORCE = (!isEditMode_ || panel.applyPending_);
	if (IS_FORCE)
	{
		ImGui::SetNextWindowPos(
			ImVec2(ANCHOR_POINT.x + panel.offset.x, ANCHOR_POINT.y + panel.offset.y), ImGuiCond_Always, RATIO);
		if (!panel.autoResize)
		{
			ImGui::SetNextWindowSize(panel.size, ImGuiCond_Always);
		}
	}

	ImGuiWindowFlags flags = ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings;
	if (!isEditMode_)
	{
		flags |= ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize;
		if (panel.noTitleBar)
		{
			flags |= ImGuiWindowFlags_NoTitleBar;
		}
	}
	if (panel.autoResize)
	{
		flags |= ImGuiWindowFlags_AlwaysAutoResize;
	}

	// 「表示名###ID」にすることで、タイトルを変えてもImGui上は同じウィンドウとして扱われる
	const std::string NAME = std::format("{}###{}", panel.title, panel.id);

	// 編集モード中は×ボタンで非表示にできる(エディタのチェックで戻せる)
	if (ImGui::Begin(NAME.c_str(), isEditMode_ ? &panel.visible : nullptr, flags))
	{
		panel.draw();
	}

	const ImVec2 POS = ImGui::GetWindowPos();
	const ImVec2 SIZE = ImGui::GetWindowSize();
	panel.lastSize_ = SIZE;

	if (isEditMode_)
	{
		// ウィンドウの現在位置を、アンカー基準のオフセットへ逆変換する
		const ImVec2 PIVOT(POS.x + SIZE.x * RATIO.x, POS.y + SIZE.y * RATIO.y);
		panel.offset = ImVec2(PIVOT.x - ANCHOR_POINT.x, PIVOT.y - ANCHOR_POINT.y);
		if (!panel.autoResize)
		{
			panel.size = SIZE;
		}

		// ドラッグを離している間にグリッドへ吸着させる
		if (isSnapToGrid_ && gridSize_ > 0.0f && !ImGui::IsMouseDown(ImGuiMouseButton_Left))
		{
			const ImVec2 SNAPPED(std::round(panel.offset.x / gridSize_) * gridSize_,
				std::round(panel.offset.y / gridSize_) * gridSize_);
			if (std::abs(SNAPPED.x - panel.offset.x) > 0.01f || std::abs(SNAPPED.y - panel.offset.y) > 0.01f)
			{
				panel.offset = SNAPPED;
				panel.applyPending_ = true;
			}
		}

		if (isDrawGuides_)
		{
			// 枠・アンカー点・アンカー点からウィンドウ基準点への線
			ImDrawList* drawList = ImGui::GetForegroundDrawList();
			drawList->AddRect(POS, ImVec2(POS.x + SIZE.x, POS.y + SIZE.y), COLOR_GUIDE);
			drawList->AddCircleFilled(ANCHOR_POINT, 4.0f, COLOR_GUIDE);
			drawList->AddLine(ANCHOR_POINT, PIVOT, COLOR_GUIDE);
		}
	}

	if (IS_FORCE)
	{
		panel.applyPending_ = false;
	}

	ImGui::End();
}

void UILayoutController::ChangeAnchor(Panel& panel, ANCHOR next)
{
	const ImVec2 PREV_RATIO = GetAnchorRatio(panel.anchor);
	const ImVec2 PREV_POINT = GetAnchorPoint(panel.anchor);
	const ImVec2 SIZE = panel.lastSize_;
	const ImVec2 TOP_LEFT(PREV_POINT.x + panel.offset.x - SIZE.x * PREV_RATIO.x,
		PREV_POINT.y + panel.offset.y - SIZE.y * PREV_RATIO.y);

	const ImVec2 NEXT_RATIO = GetAnchorRatio(next);
	const ImVec2 NEXT_POINT = GetAnchorPoint(next);
	panel.anchor = next;
	panel.offset = ImVec2(TOP_LEFT.x + SIZE.x * NEXT_RATIO.x - NEXT_POINT.x,
		TOP_LEFT.y + SIZE.y * NEXT_RATIO.y - NEXT_POINT.y);
	panel.applyPending_ = true;
}

void UILayoutController::DrawEditor(void)
{
	ImGui::SetNextWindowPos(ImVec2(display_.x - 356.0f, 12.0f), ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowSize(ImVec2(340.0f, 440.0f), ImGuiCond_FirstUseEver);
	if (!ImGui::Begin("Layout Editor###LayoutEditor", &isShowEditor_, ImGuiWindowFlags_NoSavedSettings))
	{
		ImGui::End();
		return;
	}

	ImGui::Checkbox("Edit mode (drag / resize)", &isEditMode_);
	ImGui::Checkbox("Snap to grid", &isSnapToGrid_);
	ImGui::SameLine();
	ImGui::SetNextItemWidth(80.0f);
	ImGui::DragFloat("##grid", &gridSize_, 0.5f, 1.0f, 128.0f, "%.0f px");
	ImGui::Checkbox("Guides", &isDrawGuides_);

	if (ImGui::Button("Save"))
	{
		status_ = Save() ? "saved" : "save failed";
	}
	ImGui::SameLine();

	if (ImGui::Button("Load"))
	{
		status_ = Load() ? "loaded" : "load failed";
	}
	ImGui::SameLine();

	ImGui::TextDisabled("%s", status_.c_str());
	ImGui::Separator();

	for (auto& panel : panels_)
	{
		// 描画処理のないパネル(未登録のLoad分や、Unbind済み)は一覧に出さない
		if (!panel.draw)
		{
			continue;
		}

		ImGui::PushID(panel.id.c_str());
		if (ImGui::CollapsingHeader(panel.title.c_str()))
		{
			ImGui::Checkbox("Visible", &panel.visible);

			int anchor = static_cast<int>(panel.anchor);
			if (ImGui::Combo("Anchor", &anchor, ANCHOR_NAMES.data(), static_cast<int>(ANCHOR_NAMES.size())))
			{
				ChangeAnchor(panel, static_cast<ANCHOR>(anchor));
			}
			if (ImGui::DragFloat2("Offset", &panel.offset.x, 1.0f))
			{
				panel.applyPending_ = true;
			}
			if (!panel.autoResize && ImGui::DragFloat2("Size", &panel.size.x, 1.0f, 16.0f, 8192.0f))
			{
				panel.applyPending_ = true;
			}
		}

		ImGui::PopID();
	}

	ImGui::End();
}