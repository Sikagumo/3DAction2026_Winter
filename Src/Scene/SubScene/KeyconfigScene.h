#pragma once
#include "../SceneBase.h"
#include "../../Manager/InputManager.h"
#include <array>
#include <functional>
#include <map>
#include <string>
#include <vector>

class KeyConfigScene : public SceneBase
{
public:

	KeyConfigScene(void);
	~KeyConfigScene(void) override = default;

	void Load(void) override;
	void Initialize(void) override;
	void Update(void) override;
	void Draw(void) override;


private:

	// 変更対象の入力情報（キーボードID / パッドビット）
	struct ConfigItem
	{
		InputManager::TYPE type;
		std::string label;
		int keyCode = -1;
		int padBit = 0;
	};

	int frame_ = 0;
	int selectedIndex_ = 0;

	std::array<char, 256> lastKeyState_{};
	int lastPadState_ = 0;

	std::vector<ConfigItem> configItems_;
	std::vector<std::string> keyConfMenus_;
	std::map<std::string, std::function<void(void)>> keyConfExecTable_;

	std::map<int, std::string> keyBoardNameTable_;
	std::map<int, std::string> padInputNameTable_;

	using UpdateFunc_t = void (KeyConfigScene::*)(void);
	using DrawFunc_t = void (KeyConfigScene::*)(void);

	UpdateFunc_t update_ = nullptr;
	DrawFunc_t draw_ = nullptr;

	void InitKeyBoardNames(void);
	void InitPadNames(void);
	void LoadTempConfig(void);
	void ApplyConfig(void);

	void AppearUpdate(void);       // 枠表示時の更新
	void NormalUpdate(void);       // 通常選択時の更新
	void IntermediateUpdate(void); // 編集開始前の入力クリア用更新
	void EditingUpdate(void);      // キー入力待ちの更新
	void DisappearUpdate(void);    // 枠を閉じる更新

	void ExpandDraw(void);         // 広がり表示
	void NormalDraw(void);         // 通常表示
	void EditingDraw(void);        // 編集中表示
	void DrawRows(bool isEditing);
	void DrawFrame(float rate);
};