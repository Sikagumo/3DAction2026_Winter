#pragma once
#include "../SceneBase.h"
#include <vector>
#include <string>
#include <map>
#include <functional>

class SceneManager;

class PauseScene : public SceneBase
{
public:

	enum class MENU_PARAM
	{
		RETURN_GAME,
		KEY_CONFIG,
		CONFIG,
		INFO,
		RETURN_TITLE,
		GAME_END
	};

	PauseScene(void);
	~PauseScene(void) override = default;

	void Load(void) override;
	void Initialize(void) override;
	void Update(void) override;
	void Draw(void) override;


private:

	friend SceneManager;

	int frame_ = 0;
	int selectedIndex_ = 0;

	std::vector<int> menuHandles_;
	std::map<MENU_PARAM, std::function<void(void)>> commandTable_;

	// YES / NO ダイアログ用
	std::vector<std::string> yesNoItems_;
	std::function<void(void)> execYesFunc_;
	bool isYes_ = false;
	std::string yesNoTitle_ = "";

	using Update_t = void (PauseScene::*)(void);
	using Draw_t = void (PauseScene::*)(void);

	Update_t update_ = nullptr;
	Draw_t draw_ = nullptr;

	void AppearUpdate(void);
	void NormalUpdate(void);
	void DisappearUpdate(void);
	void YesNoUpdate(void);

	void YesNoDraw(void);
	void ExpandDraw(void);
	void NormalDraw(void);

	/// @brief 広がるメニュー枠
	/// @param rate 0.0で非表示、1.0で最大表示
	void DrawFrame(float rate);

	/// @brief メニューを表示する
	void DrawMenu(void);
};