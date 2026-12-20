#include "../../Application.h"
#include "../../Manager/SceneManager.h"
#include "../../Manager/InputManager.h"
#include "../../Manager/ResourceManager.h"
#include "../TitleScene.h"
#include "KeyConfigScene.h"
#include <DxLib.h>
#include <memory>
#include "PauseScene.h"

namespace
{
	constexpr int MARGIN_SIZE = 50;      // 画面端からの余白
	constexpr int EXPAND_INTERVAL = 30;  // 開閉にかけるフレーム数

	constexpr float TEXT_SCALE = 0.5f;
}

PauseScene::PauseScene(void)
	: SceneBase()
{
}

void PauseScene::Load(void)
{
}

void PauseScene::Initialize(void)
{
	frame_ = 0;
	selectedIndex_ = 0;
	isYes_ = false;

	update_ = &PauseScene::AppearUpdate;
	draw_ = &PauseScene::ExpandDraw;

	yesNoItems_ = { "はい", "いいえ" };

	auto& res = ResourceManager::GetInstance();
	res.LoadHandleId(ResourceManager::SRC::IMAGES_TEXT_PAUSE);

	menuHandles_ =
	{
		 res.LoadHandleIdsOnce(ResourceManager::SRC::IMAGES_TEXT_PAUSE, 0)
		, res.LoadHandleIdsOnce(ResourceManager::SRC::IMAGES_TEXT_PAUSE, 1)
		, res.LoadHandleIdsOnce(ResourceManager::SRC::IMAGES_TEXT_PAUSE, 2)
		, res.LoadHandleIdsOnce(ResourceManager::SRC::IMAGES_TEXT_PAUSE, 3)
		, res.LoadHandleIdsOnce(ResourceManager::SRC::IMAGES_TEXT_PAUSE, 4)
		, res.LoadHandleIdsOnce(ResourceManager::SRC::IMAGES_TEXT_PAUSE, 5)
	};


	commandTable_[MENU_PARAM::RETURN_GAME] = [this](void)
		{
			update_ = &PauseScene::DisappearUpdate;
			draw_ = &PauseScene::ExpandDraw;
		};

	commandTable_[MENU_PARAM::KEY_CONFIG] = [this](void)
		{
			auto keyConfig = std::make_unique<KeyConfigScene>();
			keyConfig->Initialize();
			SceneManager::GetInstance().PushScene(std::move(keyConfig));
		};

	commandTable_[MENU_PARAM::CONFIG] = [this](void)
		{
			// TODO: 設定画面への遷移
		};

	commandTable_[MENU_PARAM::INFO] = [this](void)
		{
			// TODO: あそびかた画面への遷移
		};

	commandTable_[MENU_PARAM::RETURN_TITLE] = [this](void)
		{
			execYesFunc_ = [this](void)
				{
					SceneManager::GetInstance().PopScene();
					SceneManager::GetInstance().ChangeScene(SceneManager::SCENE_ID::TITLE);
				};
			yesNoTitle_ = "タイトルに戻る";
			isYes_ = false;
			update_ = &PauseScene::YesNoUpdate;
			draw_ = &PauseScene::YesNoDraw;
		};

	commandTable_[MENU_PARAM::GAME_END] = [this](void)
		{
			execYesFunc_ = [this](void)
				{
					Application::GetInstance().IsGameEnd();
				};
			yesNoTitle_ = "ゲーム終了";
			isYes_ = false;
			update_ = &PauseScene::YesNoUpdate;
			draw_ = &PauseScene::YesNoDraw;
		};
}

void PauseScene::Update(void)
{
	(this->*update_)();
}

void PauseScene::Draw(void)
{
	(this->*draw_)();
}

void PauseScene::AppearUpdate(void)
{
	if (++frame_ >= EXPAND_INTERVAL)
	{
		update_ = &PauseScene::NormalUpdate;
		draw_ = &PauseScene::NormalDraw;
	}
}

void PauseScene::NormalUpdate(void)
{
	auto& input = InputManager::GetInstance();

	if (input.IsTrgDown(InputManager::TYPE::PAUSE))
	{
		update_ = &PauseScene::DisappearUpdate;
		draw_ = &PauseScene::ExpandDraw;
		return;
	}

	const int menuCount = static_cast<int>(menuHandles_.size());

	if (input.IsTrgDown(InputManager::TYPE::SELECT_UP))
	{
		selectedIndex_ = (selectedIndex_ + menuCount - 1) % menuCount;
	}

	if (input.IsTrgDown(InputManager::TYPE::SELECT_DOWN))
	{
		selectedIndex_ = (selectedIndex_ + 1) % menuCount;
	}

	if (input.IsTrgDown(InputManager::TYPE::SELECT_DECISION))
	{
		commandTable_[static_cast<MENU_PARAM>(selectedIndex_)]();
	}
}

void PauseScene::DisappearUpdate(void)
{
	if (--frame_ <= 0)
	{
		SceneManager::GetInstance().PopScene();
		return;
	}
}

void PauseScene::YesNoUpdate(void)
{
	auto& input = InputManager::GetInstance();

	if (input.IsTrgDown(InputManager::TYPE::SELECT_LEFT)
		|| input.IsTrgDown(InputManager::TYPE::SELECT_RIGHT))
	{
		isYes_ = !isYes_;
	}

	if (input.IsTrgDown(InputManager::TYPE::SELECT_DECISION))
	{
		if (isYes_)
		{
			execYesFunc_();
			return;
		}
		else
		{
			update_ = &PauseScene::NormalUpdate;
			draw_ = &PauseScene::NormalDraw;
		}
	}
}

void PauseScene::YesNoDraw(void)
{
	NormalDraw();

	constexpr int FRAME_HEIGHT = 150;
	constexpr int FRAME_WIDTH = 300;
	const int top = Application::SCREEN_HALF_Y - FRAME_HEIGHT / 2;
	const int bottom = Application::SCREEN_HALF_Y + FRAME_HEIGHT / 2;
	const int left = Application::SCREEN_HALF_X - FRAME_WIDTH / 2;
	const int right = Application::SCREEN_HALF_X + FRAME_WIDTH / 2;

	DrawBox(left, top, right, bottom, 0x000000, TRUE);
	DrawBoxAA(static_cast<float>(left), static_cast<float>(top),
		static_cast<float>(right), static_cast<float>(bottom),
		0xffffff, FALSE, 3.0f);

	int x = left + 50;
	int y = top + 20;

	DrawFormatString(x, y, 0xffffff, "%s", yesNoTitle_.c_str());
	y += 40;

	const int idx = isYes_ ? 0 : 1;

	for (const auto& item : yesNoItems_)
	{
		unsigned int itemColor = 0xffffff;
		if (item == yesNoItems_[idx])
		{
			DrawString(x - 30, y, "⇒", 0xff0000);
			itemColor = 0xff00ff;
		}

		DrawFormatString(x, y, itemColor, "%s", item.c_str());
		x += 100;
	}
}

void PauseScene::ExpandDraw(void)
{
	DrawFrame(static_cast<float>(frame_) / static_cast<float>(EXPAND_INTERVAL));
}

void PauseScene::NormalDraw(void)
{
	DrawFrame(1.0f);
	DrawMenu();
}

void PauseScene::DrawFrame(float rate)
{
	const float height = static_cast<float>(Application::SCREEN_SIZE_Y - MARGIN_SIZE) / 2.0f;
	const float left = static_cast<float>(MARGIN_SIZE);
	const float right = static_cast<float>(Application::SCREEN_SIZE_X - MARGIN_SIZE);
	const float top = static_cast<float>(Application::SCREEN_HALF_Y) - height * rate;
	const float bottom = static_cast<float>(Application::SCREEN_HALF_Y) + height * rate;

	SetDrawBlendMode(DX_BLENDMODE_ALPHA, 128);
	DrawBoxAA(left, top, right, bottom, 0x000000, TRUE, 1.0f);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	DrawBoxAA(left, top, right, bottom, 0xffffff, FALSE, 3.0f);
}

void PauseScene::DrawMenu(void)
{
	constexpr int MENU_TOP_OFFSET = MARGIN_SIZE + 100;
	constexpr int MENU_LEFT_OFFSET = MARGIN_SIZE + 400;
	constexpr int MENU_ITEM_HEIGHT = 100;

	constexpr unsigned int INDICATOR_COLOR = 0xffaaaa;
	constexpr int MENU_INDENT_SIZE = 50;
	constexpr unsigned int SELECTED_COLOR = 0xffaaff;

	int y = MENU_TOP_OFFSET;

	for (const auto& item : menuHandles_)
	{
		int x = MENU_LEFT_OFFSET;

		if (menuHandles_[selectedIndex_] == item)
		{
			DrawString(x - 200, y, "⇒", INDICATOR_COLOR);
			x += MENU_INDENT_SIZE;
		}
		DrawRotaGraph(x, y, TEXT_SCALE, 0.0, item, true);

		y += MENU_ITEM_HEIGHT;
	}
}