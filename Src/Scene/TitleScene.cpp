#include "SceneBase.h"
#include "../Application.h"
#include "../Utility/UtilityMath.h"
#include "../Manager/SceneManager.h"
#include "../Manager/ResourceManager.h"
#include "../Manager/InputManager.h"
#include "../Manager/SoundManager.h"
#include "../Camera/Camera.h"
#include "../UI/UIController.h"
#include "../Renderer/Vertex/TitleSwordAura.h"
#include "../Renderer/Vertex/TitleStageBlood.h"
#include "../Renderer/TitleFogEffect.h"
#ifdef _DEBUG
#include "../../Lib/ImGui/imgui.h"
#endif
#include <DxLib.h>
#include "TitleScene.h"

namespace
{
	constexpr int UI_POS_TITLE = 325;
	constexpr int UI_POS_PUSH = 750;

	constexpr float TITLE_SCALE = 0.55f;
	constexpr float PUSH_SCALE = 1.0f;

	// タイトル画面の固定カメラ・剣配置パラメータ
	constexpr VECTOR CAMERA_POS = { 0.0f, 0.0f, -100.0f };
	constexpr VECTOR CAMERA_TARGET = { 0.0f, 0.0f, 0.0f };

	constexpr VECTOR SWORD_POS = { 12.5f, 7.5f, -81.0f };
	constexpr VECTOR LOCAL_ROT_SWORD = { 120.0f, 270.0f, 0.0f };
	constexpr float SWORD_SCALE = 1.0f;

	constexpr VECTOR STAGE_POS = { 0.0f, -100.0f, 250.0f };
	constexpr VECTOR STAGE_LOCAL_ROT = { 0.0f, 0.0f, 0.0f };
	constexpr float STAGE_SCALE = 1.0f;
};

TitleScene::TitleScene(void)
	: SceneBase::SceneBase()
{
}

TitleScene::~TitleScene(void)
{
}

void TitleScene::Load(void)
{
	// UI登録
	auto& ui = SceneManager::GetInstance().GetUIController();
	auto& res = ResourceManager::GetInstance();
	ui.AddImage("title", res.LoadHandleId(ResourceManager::SRC::IMAGE_TITLE)
		, { Application::SCREEN_HALF_X, UI_POS_TITLE }, TITLE_SCALE);

	ui.AddImage("push_space", res.LoadHandleId(ResourceManager::SRC::IMAGE_UI_PUSH_SPACE)
		, { Application::SCREEN_HALF_X, UI_POS_PUSH }, PUSH_SCALE);

	// 剣モデルとオーラシェーダ用テクスチャの事前読み込み
	res.LoadHandleId(ResourceManager::SRC::MODEL_PLAYER_SWORD);
	res.LoadHandleId(ResourceManager::SRC::MODEL_STAGE_TITLE);
	res.LoadHandleId(ResourceManager::SRC::IMAGE_AURA_NOISE);
	res.LoadHandleId(ResourceManager::SRC::IMAGE_AURA_VEIN);
}

void TitleScene::Initialize(void)
{
	// カメラ登録
	auto& camera = SceneManager::GetInstance().GetCamera();
	camera.SetCameraMode(Camera::MODE::FIXED_POINT);
	camera.SetFixedPoint(CAMERA_POS, CAMERA_TARGET);

	// 剣モデル初期化(非同期ロード完了後に複製)
	auto& res = ResourceManager::GetInstance();
	swordPos_ = SWORD_POS;
	swordRot_ = LOCAL_ROT_SWORD;
	swordScale_ = SWORD_SCALE;
	swordTransform_.SetModel(res.LoadModelDuplicate(ResourceManager::SRC::MODEL_PLAYER_SWORD));
	swordTransform_.InitTransform(swordScale_
		, Quaternion::Identity()
		, Quaternion::Euler(UtilityMath::Deg2Rad(swordRot_))
		, swordPos_);

	stagePos_ = STAGE_POS;
	stageRot_ = STAGE_LOCAL_ROT;
	stageScale_ = STAGE_SCALE;
	stage_.SetModel(res.LoadModelDuplicate(ResourceManager::SRC::MODEL_STAGE_TITLE));
	stage_.InitTransform(stageScale_
		, Quaternion::Identity()
		, Quaternion::Euler(UtilityMath::Deg2Rad(stageRot_))
		, stagePos_);

	// タイトルステージ専用の血飛沫頂点シェーダ初期化
	stageBlood_ = std::make_unique<TitleStageBlood>();
	stageBlood_->Initialize(stage_.modelId, stagePos_);

	// タイトル専用の高解像度刀身＆呪いオーラシェーダ初期化
	swordAura_ = std::make_unique<TitleSwordAura>();
	swordAura_->Initialize(swordTransform_.modelId);

	// タイトル画面全体の赤黒い霧ピクセルシェーダ初期化
	fogEffect_ = std::make_unique<TitleFogEffect>();
	fogEffect_->Initialize();

	// BGM再生
	SoundManager::GetInstance().Play(SoundManager::SRC::BGM_TITLE, true);
}

void TitleScene::Update(void)
{
	// 剣とステージのパラメータ反映
	swordTransform_.pos = swordPos_;
	swordTransform_.quaRotLocal = Quaternion::Euler(UtilityMath::Deg2Rad(swordRot_));
	swordTransform_.scl = VGet(swordScale_, swordScale_, swordScale_);
	swordTransform_.Update();

	stage_.pos = stagePos_;
	stage_.quaRotLocal = Quaternion::Euler(UtilityMath::Deg2Rad(stageRot_));
	stage_.scl = VGet(stageScale_, stageScale_, stageScale_);
	stage_.Update();

	// シーン遷移
	if (InputManager::GetInstance().IsTrgDown(InputManager::TYPE::SELECT_DECISION))
	{
		SceneManager::GetInstance().ChangeScene(SceneManager::SCENE_ID::GAME);
		SoundManager::GetInstance().Play(SoundManager::SRC::SE_CLICK, false);
	}
}

void TitleScene::Draw(void)
{
	// タイトルステージの描画(頂点シェーダによる血飛沫表現)
	if (stageBlood_)
	{
		stageBlood_->Draw(stage_.modelId, stagePos_);
	}
	else
	{
		MV1DrawModel(stage_.modelId);
	}

	// 剣シェーダの後ろ(背景ステージ手前)に流動する赤黒い霧ピクセルシェーダを描画
	if (fogEffect_)
	{
		fogEffect_->Draw();
	}

	// 最前面にタイトル専用の高解像度刀身＆呪いオーラシェーダを描画
	if (swordAura_)
	{
		swordAura_->DrawSwordModel(swordTransform_.modelId);
		swordAura_->DrawAura(swordTransform_.modelId);
	}

#ifdef _DEBUG
	if (SceneManager::GetInstance().GetIsDebugMode())
	{
		DrawImGui();
	}
#endif
}

#ifdef _DEBUG
void TitleScene::DrawImGui(void)
{
	if (ImGui::Begin("Title Debug"))
	{
		ImGui::Text("Sword");
		ImGui::DragFloat3("Sword Pos", &swordPos_.x, 0.5f);
		ImGui::DragFloat3("Sword Rot", &swordRot_.x, 1.0f);
		ImGui::DragFloat("Sword Scale", &swordScale_, 0.1f, 0.01f, 200.0f);

		if (ImGui::Button("Reset Sword"))
		{
			swordPos_ = SWORD_POS;
			swordRot_ = LOCAL_ROT_SWORD;
			swordScale_ = SWORD_SCALE;
		}

		ImGui::Separator();

		ImGui::Text("Stage");
		ImGui::DragFloat3("Stage Pos", &stagePos_.x, 1.0f);
		ImGui::DragFloat3("Stage Rot", &stageRot_.x, 1.0f);
		ImGui::DragFloat("Stage Scale", &stageScale_, 0.05f, 0.01f, 50.0f);

		if (ImGui::Button("Reset Stage"))
		{
			stagePos_ = STAGE_POS;
			stageRot_ = STAGE_LOCAL_ROT;
			stageScale_ = STAGE_SCALE;
		}
	}
	ImGui::End();
}
#endif
