#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <format>
#include <fstream>
#include <functional>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
#include "../../Lib/ImGui/imgui.h"

/// @brief ImGuiウィンドウ(パネル)を「画面のアンカー基準」で配置・調整するコントローラ
/// @details ImGuiWrapper が1つ保持する。ImGui::NewFrame() と ImGui::Render() の間で Draw() を呼ぶこと。
///          ・配置は「アンカー(9点) + オフセット(px) + サイズ」で表すため、解像度が変わっても
///            右下のUIは右下に残る。
///          ・編集モードでは、マウスのドラッグ/リサイズで配置を調整できる(グリッド吸着あり)。
///          ・配置はテキストファイルへ保存/読込できる。
///          ・タイトルやラベルは、既定のImGuiフォントが日本語を持たないため英数字を使うこと。
class UILayoutController
{
public:

	/// @brief 画面上の9点アンカー(index = 行 * 3 + 列)
	enum class ANCHOR
	{
		TOP_LEFT,      // 左上
		TOP_CENTER,    // 中央上
		TOP_RIGHT,     // 右上
		MIDDLE_LEFT,   // 中央左
		CENTER,        // 中心
		MIDDLE_RIGHT,  // 中央右
		BOTTOM_LEFT,   // 左下
		BOTTOM_CENTER, // 中央下
		BOTTOM_RIGHT,  // 右下

		MAX
	};

	/// @brief 配置管理されるウィンドウ1枚分の情報
	struct Panel
	{
		// 一意なID(保存キー兼ImGuiのウィンドウID)。空白は '_' に置換される
		std::string id;

		// タイトルバーに出す文字列
		std::string title;

		// 画面のアンカー点と、ウィンドウ側の同じアンカー位置を合わせる
		ANCHOR anchor = ANCHOR::TOP_LEFT;

		// アンカー点からのずれ(px)。例) BOTTOM_RIGHT で (-16,-16) なら右下から16px内側
		ImVec2 offset = { 16.0f, 16.0f };

		// ウィンドウサイズ(px)
		ImVec2 size = { 240.0f, 160.0f };

		// 表示するか(編集モードの×ボタンや、エディタのチェックで切り替わる)
		bool visible = true;

		// 内容に合わせてサイズを自動調整するか
		bool autoResize = false;

		// 通常時(編集モードでない時)にタイトルバーを隠すか
		bool noTitleBar = false;

		// デバッグモード中(編集可能な時)のみ表示するか
		bool debugOnly = false;

		// ウィンドウ内に描画する処理。空の間は表示も編集もされない
		std::function<void(void)> draw;

		// --- 内部状態 ---
		ImVec2 lastSize_ = { 0.0f, 0.0f };
		bool applyPending_ = true; // 次フレームでコード側の位置を強制適用する
	};


	UILayoutController(void) = default;
	~UILayoutController(void) = default;

	/// @brief パネルを登録する
	/// @details 同じIDが既にある場合(Load済み・前回の登録済み)は、配置(アンカー/オフセット/サイズ/表示)を
	///          保持したまま、タイトルと描画処理だけ差し替える。シーン再突入時の再登録に使える。
	void Add(Panel panel);

	/// @brief パネルの描画処理を外す(配置は残る)
	/// @details draw がシーンのメンバ等を参照している場合は、そのシーンの破棄前に必ず呼ぶこと。
	void Unbind(std::string_view id);

	/// @brief IDからパネルを検索(Add/Load で配列が伸びると無効になるため、保持しないこと)
	Panel* Find(std::string_view id);

	/// @brief 毎フレーム呼ぶ
	void Draw(void);

	/// @brief 配置をテキストファイルへ保存する(1行1パネル: id anchor ox oy w h visible)
	/// @param path 空の場合は SetSaveFile で指定した既定のパス
	bool Save(const std::filesystem::path& path = {});

	/// @brief 保存した配置を読み込む
	/// @details まだ登録されていないIDも保持し、後から Add された時に配置が適用される。
	/// @param path 空の場合は SetSaveFile で指定した既定のパス
	bool Load(const std::filesystem::path& path = {});

	/// @brief 保存/読込の既定ファイルを設定する
	void SetSaveFile(const std::filesystem::path& path) { saveFile_ = path; }

	/// @brief 編集を許可するか否か切替
	void SetEditable(bool isEditable);

	/// @brief 編集を許可するか否か
	bool IsEditable(void) const { return isEditable_; }

	/// @brief 編集モード(ドラッグ/リサイズ可能)の切り替え
	void SetEditMode(bool isEditMode) { isEditMode_ = isEditMode && isEditable_; }
	bool IsEditMode(void) const { return isEditMode_; }

	/// @brief レイアウトエディタ窓の表示切り替え
	void SetShowEditor(bool isShow) { isShowEditor_ = isShow; }
	bool IsShowEditor(void) const { return isShowEditor_; }


private:

	static constexpr std::array<const char*, static_cast<size_t>(ANCHOR::MAX)> ANCHOR_NAMES =
	{
		"TopLeft",    "TopCenter",    "TopRight",
		"MiddleLeft", "Center",       "MiddleRight",
		"BottomLeft", "BottomCenter", "BottomRight",
	};

	// ガイド線の色
	static constexpr ImU32 COLOR_GUIDE = IM_COL32(255, 200, 0, 220);

	// 既定の保存ファイル(実行ファイルの作業ディレクトリ直下。Debug/Release共通)
	static constexpr const char* DEFAULT_SAVE_FILE = "UILayout.txt";


	std::vector<Panel> panels_;

	// 前回フレームの画面サイズ
	ImVec2 display_ = { 0.0f, 0.0f };

	std::filesystem::path saveFile_ = DEFAULT_SAVE_FILE;

	bool isEditable_ = false;

	bool isEditMode_ = false;

	bool isPrevEditMode_ = false;

	bool isShowEditor_ = true;

	bool isSnapToGrid_ = true;

	bool isDrawGuides_ = true;

	float gridSize_ = 8.0f;

	std::string status_;


	/// @brief アンカーの比率(0, 0.5, 1)。画面側の基準点とウィンドウ側の基準点の両方に使う
	static ImVec2 GetAnchorRatio(ANCHOR anchor)
	{
		const int INDEX = static_cast<int>(anchor);
		return ImVec2(0.5f * static_cast<float>(INDEX % 3), 0.5f * static_cast<float>(INDEX / 3));
	}

	/// @brief 画面上のアンカー点(px)
	ImVec2 GetAnchorPoint(ANCHOR anchor) const;

	void DrawPanel(Panel& panel);

	/// @brief 見た目の位置を変えずに、アンカーだけを付け替える
	void ChangeAnchor(Panel& panel, ANCHOR next);

	void DrawEditor(void);
};
