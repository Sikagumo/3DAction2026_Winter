#include "SceneBase.h"
#include "../Application.h"
#include "../Utility/UtilityMath.h"
#include "../Manager/SceneManager.h"
#include "../Manager/ResourceManager.h"
#include "../Manager/InputManager.h"
#include "../Manager/SoundManager.h"
#include "../Camera/Camera.h"
#include "../UI/UIController.h"
#include <DxLib.h>
#include "TitleScene.h"

namespace
{
	constexpr int UI_POS_TITLE = 325;
	constexpr int UI_POS_PUSH = 750;

	constexpr float TITLE_SCALE = 0.55f;
	constexpr float PUSH_SCALE = 1.0f;
};
TitleScene::TitleScene(void)
	: SceneBase::SceneBase()
{
}

TitleScene::~TitleScene(void)
{
}

void TitleScene::Initialize(void)
{
	// ÉJÉÅÉâìoò^
	SceneManager::GetInstance().GetCamera().SetCameraMode(Camera::MODE::FIXED_POINT);

	// UIìoò^
	auto& ui = SceneManager::GetInstance().GetUIController();
	auto& res = ResourceManager::GetInstance();
	ui.AddImage("title", res.LoadHandleId(ResourceManager::SRC::IMAGE_TITLE)
		, { Application::SCREEN_HALF_X, UI_POS_TITLE }, TITLE_SCALE);

	ui.AddImage("push_space", res.LoadHandleId(ResourceManager::SRC::IMAGE_UI_PUSH_SPACE)
		, { Application::SCREEN_HALF_X, UI_POS_PUSH }, PUSH_SCALE);

	// BGMçƒê∂
	SoundManager::GetInstance().Play(SoundManager::SRC::BGM_TITLE, true);
}

void TitleScene::Update(void)
{
	// ÉVÅ[ÉìëJà⁄
	if (InputManager::GetInstance().IsTrgDown(InputManager::TYPE::SELECT_DECISION))
	{
		SceneManager::GetInstance().ChangeScene(SceneManager::SCENE_ID::GAME);
		SoundManager::GetInstance().Play(SoundManager::SRC::SE_CLICK, false);
	}
}

void TitleScene::Draw(void)
{
}
