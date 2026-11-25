#include "SceneBase.h"
#include "../Application.h"
#include "../UI/UILayoutController.h"
#include "../UI/UIController.h"
#include "../UI/UIImage.h"
#include "../UI/ImGuiWrapper.h"
#include "../../Lib/ImGui/backends/imgui_impl_dx11.h"
#include "../../Lib/ImGui/backends/imgui_impl_win32.h"
#include "../Utility/UtilityMath.h"
#include "../Utility/UtilityCollision.h"
#include "../Manager/SceneManager.h"
#include "../Manager/SoundManager.h"
#include "../Camera/Camera.h"
#include "../Manager/InputManager.h"
#include "../Object/Actor/SkyDome.h"
#include "../Object/Collider/ColliderBase.h"
#include "../Object/Actor/Character/Player.h"
#include "../Object/Actor/Character/Boss.h"
#include "../Object/Actor/Stage.h"
#include "../Object/Collider/ColliderCapsule.h"
#include "../Object/Collider/ColliderSphere.h"
#include "../Object/Common/AnimationController.h"
#include "../Common/Performance.h"
#include <DxLib.h>
#include "GameScene.h"

namespace
{
	constexpr GameScene::GAME_STATE INIT_GAME_STATE = GameScene::GAME_STATE::PERFORMANCE;
	constexpr float TIME_PERFORM_PREMOVIE = 7.5f;

	constexpr float PERFORM_CLEAR_TIME = 2.5f;
	constexpr float PERFORM_CLEAR_SLOW = 1.5f;
	constexpr int PERFORM_CLEAR_SLOW_POWER = 2;
};

GameScene::GameScene(void)
	: SceneBase()
	, mode_(MODE::MAIN)
{
}

GameScene::~GameScene(void)
{
	ImGuiWrapper::GetInstance().GetLayout().Unbind("hp");

	// カメラの当たり判定・追従対象無効化
	SceneManager::GetInstance().GetCamera().SetFollow(nullptr);
	SceneManager::GetInstance().GetCamera().ClearHitCollider();

	//DeleteGraph(postEffectScreen_);
}

void GameScene::Initialize(void)
{
	// フォグ割り当て
	constexpr COLOR_U8 FOG_COLOR = { 0, 0, 0 };
	constexpr float FOG_POS_START = 1000.0f;
	constexpr float FOG_POS_END = 1500.0f;
	SetFogEnable(TRUE);
	SetFogColor(FOG_COLOR.r, FOG_COLOR.g, FOG_COLOR.b);
	SetFogStartEnd(FOG_POS_START, FOG_POS_END);


	// プレイヤー
	player_ = std::make_unique<Player>();
	player_->Initialize();

	// ボス
	boss_ = std::make_unique<Boss>(player_);
	boss_->Initialize();

	// ステージ
	stage_ = std::make_unique<Stage>(player_);
	stage_->Initialize();

	// ステージモデルのコライダーをキャラクターに登録
	player_->AddHitCollider(stage_->GetOwnCollider(0));
	boss_->AddHitCollider(stage_->GetOwnCollider(0));

	// 相手の攻撃範囲を取得
	player_->AddHitCollider(boss_->GetOwnCollider(static_cast<int>(CharaBase::COLLIDER_TYPE::ATTACK_AREA)));
	boss_->AddHitCollider(player_->GetOwnCollider(static_cast<int>(CharaBase::COLLIDER_TYPE::ATTACK_AREA)));

	// スカイドーム
	skyDome_ = std::make_unique<SkyDome>(player_->GetTransform());
	skyDome_->Initialize();

	// カメラ登録
	Camera& camera = SceneManager::GetInstance().GetCamera();
	camera.SetFollow(&player_->GetTransform());
	camera.SetCameraMode(Camera::MODE::FOLLOW);
	camera.AddHitCollider(stage_->GetOwnCollider(0));

	ImGuiWrapper::GetInstance().GetLayout().Add({
		.id = "hp", .title = "HP", .anchor = UILayoutController::ANCHOR::BOTTOM_LEFT,
		.offset = { 16.0f, -16.0f }, .size = { 260.0f, 80.0f }, .noTitleBar = true,
		.draw = [this]() { ImGui::Text("HP: %d", 0); } });

	// UI登録
	auto& ui = SceneManager::GetInstance().GetUIController();
	ui.AddImage("info", ResourceManager::GetInstance().LoadHandleId(ResourceManager::SRC::IMAGE_INFO)
		, { Application::SCREEN_SIZE_X, Application::SCREEN_SIZE_Y }, 1.0f);

	// 演出時間割り当て
	camera.Update();
	SceneManager::GetInstance().SetPerformTime(TIME_PERFORM_PREMOVIE);

	/*	
	// ポストエフェクト用スクリーン
	postEffectScreen_ = MakeScreen(
		Application::SCREEN_SIZE_X, Application::SCREEN_SIZE_Y, true);

	// ポストエフェクト用(モノトーン)
	monoMaterial_ = std::make_unique<PixelMaterial>("Monotone.cso", 1);
	monoMaterial_->AddConstBuf({ 1.0f, 1.0f, 1.0f, 1.0f });
	monoMaterial_->AddTextureBuf(SceneManager::GetInstance().GetMainScreen());
	monoRenderer_ = std::make_unique<PixelRenderer>(*monoMaterial_);
	monoRenderer_->MakeSquareVertex(
		Vector2(0, 0),
		Vector2(Application::SCREEN_SIZE_X, Application::SCREEN_SIZE_Y)
	);

	// ポストエフェクト用(走査線)
	scanMaterial_ = std::make_unique<PixelMaterial>("ScanLine.cso", 2);
	scanMaterial_->AddConstBuf({ 1.0f, 1.0f, 1.0f, 1.0f });
	scanMaterial_->AddConstBuf({ 0.0f, 0.0f, 0.0f, 0.0f });
	scanMaterial_->AddTextureBuf(SceneManager::GetInstance().GetMainScreen());
	scanRenderer_ = std::make_unique<PixelRenderer>(*scanMaterial_);
	scanRenderer_->MakeSquareVertex(
		Vector2(0, 0),
		Vector2(Application::SCREEN_SIZE_X, Application::SCREEN_SIZE_Y)
	);

	// ポストエフェクト用(ビネット)
	vineMaterial_ = std::make_unique<PixelMaterial>("Vignette.cso", 1);
	vineMaterial_->AddConstBuf({ 3.5f, 0.0f, 0.0f, 0.0f });
	vineMaterial_->AddTextureBuf(SceneManager::GetInstance().GetMainScreen());
	vineRenderer_ = std::make_unique<PixelRenderer>(*vineMaterial_);
	vineRenderer_->MakeSquareVertex(
		Vector2(0, 0),
		Vector2(Application::SCREEN_SIZE_X, Application::SCREEN_SIZE_Y)
	);

	// ポストエフェクト用(レンズの歪み)
	lensMaterial_ = std::make_unique<PixelMaterial>("LensDistortion.cso", 1);
	lensMaterial_->AddConstBuf({ 3.5f, 0.0f, 0.0f, 0.0f });
	lensMaterial_->AddTextureBuf(SceneManager::GetInstance().GetMainScreen());
	lensRenderer_ = std::make_unique<PixelRenderer>(*lensMaterial_);
	lensRenderer_->MakeSquareVertex(
		Vector2(0, 0),
		Vector2(Application::SCREEN_SIZE_X, Application::SCREEN_SIZE_Y)
	);*/


	// 初期モード
	mode_ = MODE::MAIN;
	gameState_ = INIT_GAME_STATE;

	constexpr VECTOR PERFORM_TO_POS = { 0.0f, 67.5f, 425.0f };
	constexpr VECTOR PERFORM_TARGET_POS = { 0.0f, 55.0f, 485.0f };
	camera.SetTrackingTarget(PERFORM_TO_POS, UtilityMath::AXIS_Y, PERFORM_TARGET_POS, TIME_PERFORM_PREMOVIE - 2.0f);
}

void GameScene::Update(void)
{
	// シーン遷移
	if (InputManager::GetInstance().IsTrgDown(InputManager::TYPE::PAUSE))
	{
		SceneManager::GetInstance().ChangeScene(SceneManager::SCENE_ID::TITLE);
	}
	
	if (gameState_ == GAME_STATE::PERFORMANCE)
	{
		UpdateStatePerformance();
	}

	skyDome_->Update();

	stage_->Update();

	player_->Update();

	boss_->Update();
	boss_->SetActionState(static_cast<int>(gameState_));

	Camera& camera = SceneManager::GetInstance().GetCamera();
	camera.SetLockOnTarget(boss_->GetTransform().pos, boss_->GetHp());

	if (gameState_ == GAME_STATE::GAME_ACTIVE)
	{
		UpdateStateGameActive();
	}
	else if (gameState_ == GAME_STATE::GAME_OVER
		|| gameState_ == GAME_STATE::GAME_CLEAR)
	{
		if (InputManager::GetInstance().IsTrgDown(InputManager::TYPE::SELECT_DECISION)
			&& !SceneManager::GetInstance().IsActivePerformance())
		{
			SceneManager::GetInstance().ChangeScene(SceneManager::SCENE_ID::TITLE);
		}
	}

	Collision();
}

void GameScene::Draw(void)
{
	// 背景
	skyDome_->Draw();
	stage_->Draw();
	player_->Draw();
	boss_->Draw();

	// シーン遷移
	if (gameState_ != GAME_STATE::GAME_ACTIVE)
	{
		constexpr int MOVIE_SIZE = 65;
		DrawBox(0, 0, Application::SCREEN_SIZE_X
			, MOVIE_SIZE, 0x0, true);

		DrawBox(0, (Application::SCREEN_SIZE_Y - MOVIE_SIZE)
			, Application::SCREEN_SIZE_X, Application::SCREEN_SIZE_Y, 0x0, true);

		if (gameState_ == GAME_STATE::GAME_CLEAR)
		{
			DrawString(Application::SCREEN_HALF_X - 100, Application::SCREEN_SIZE_Y - 50, "今、此処に、我が道場生マレタリ", 0x55ff55);
		}
		else if (gameState_ == GAME_STATE::GAME_OVER)
		{
			DrawString(Application::SCREEN_HALF_X - 100, Application::SCREEN_SIZE_Y - 50, "無念、我敗レタリ", 0xcc2525);
		}
	}
	else
	{
		boss_->DrawDebug();
		player_->DrawDebug();
	}

#ifdef _DEBUG

	SceneManager::GetInstance().GetCamera().DrawDebug();

#endif

	int mainScreen = SceneManager::GetInstance().GetMainScreen();

	// ポストエフェクト(モノクロ)
	//-----------------------------------------
	if (mode_ < MODE::MONO) { return; }
	
	//SetDrawScreen(postEffectScreen_);

	// 画面を初期化
	ClearDrawScreen();

	// 画面シェーダーを反映
	SetShaderScreen();
}

void GameScene::Collision(void)
{
	constexpr int COLLIDER_TYPE_ATTACK_AREA = static_cast<int>(CharaBase::COLLIDER_TYPE::ATTACK_AREA);
	constexpr int COLLIDER_TYPE_CAPSULE = static_cast<int>(CharaBase::COLLIDER_TYPE::CAPSULE);

	const auto& playerAttack = dynamic_cast<const ColliderCapsule*>(player_->GetOwnCollider(COLLIDER_TYPE_ATTACK_AREA));
	const auto& bossCapsule = dynamic_cast<const ColliderCapsule*>(boss_->GetOwnCollider(COLLIDER_TYPE_CAPSULE));

	if (UtilityCollision::IsHitCapsuleToCapsule(*playerAttack, *bossCapsule))
	{
		// プレイヤーの攻撃
		boss_->SetDamage(player_->GetAttackPower(), 0);
		player_->ResetColliderAttackArea();
		player_->ActiveActionHitStop();
		SoundManager::GetInstance().Play(SoundManager::SRC::SE_SWORD_LIGHT, false);
	}

	const auto& bossAttack = dynamic_cast<const ColliderCapsule*>(boss_->GetOwnCollider(COLLIDER_TYPE_ATTACK_AREA));
	const auto& playerCapsule = dynamic_cast<const ColliderCapsule*>(player_->GetOwnCollider(COLLIDER_TYPE_CAPSULE));

	if (UtilityCollision::IsHitCapsuleToCapsule(*bossAttack, *playerCapsule))
	{
		// 敵の攻撃
		player_->SetDamage(boss_->GetAttackPower(), 0);
		boss_->ResetColliderAttackArea();
		SoundManager::GetInstance().Play(SoundManager::SRC::SE_SWORD_LIGHT, false, true, 0.1f);

		if (player_->IsActiveParry())
		{
			constexpr float STAN_TIME = 5.0f;
			boss_->SetStanTime(STAN_TIME);
			boss_->GetAnimation()->SetIsChangeReverse();
		}
	}
}

void GameScene::UpdateStatePerformance(void)
{
	// ゲーム状態に遷移
	if (InputManager::GetInstance().IsTrgDown(InputManager::TYPE::SELECT_DECISION)
		|| !SceneManager::GetInstance().IsActivePerformance())
	{
		SceneManager::GetInstance().SetPerformTime(0.0f);

		// 演出終了時、状態遷移
		gameState_ = GAME_STATE::GAME_ACTIVE;

		// カメラをプレイヤーに追従
		SceneManager::GetInstance().GetCamera().SetCameraMode(Camera::MODE::FOLLOW);

		// BGM再生
		SoundManager::GetInstance().StopAllChoice(true);
		SoundManager::GetInstance().Play(SoundManager::SRC::BGM_GAME, true);
	}
}

void GameScene::UpdateStateGameActive(void)
{
	// 演出中は処理終了
	if (SceneManager::GetInstance().IsActivePerformance()) { return; }

	if (InputManager::GetInstance().IsTrgDown(InputManager::TYPE::CAMERA_LOCKON))
	{
		SceneManager::GetInstance().GetCamera().SetIsLockOn(!SceneManager::GetInstance().GetCamera().GetIsLockOn());
	}

	if (boss_->GetHp() <= 0)
	{
		player_->SetIsAction(false);
		boss_->SetIsAction(false);
		SceneManager::GetInstance().GetPerformance().StartHitSlow(PERFORM_CLEAR_SLOW, PERFORM_CLEAR_SLOW_POWER);
		SceneManager::GetInstance().SetPerformTime(PERFORM_CLEAR_TIME);
		gameState_ = GAME_STATE::GAME_CLEAR;
	}
	else if (player_->GetHp() <= 0)
	{
		player_->SetIsAction(false);
		boss_->SetIsAction(false);
		SceneManager::GetInstance().GetPerformance().StartHitSlow(PERFORM_CLEAR_SLOW, PERFORM_CLEAR_SLOW_POWER);
		SceneManager::GetInstance().SetPerformTime(PERFORM_CLEAR_TIME);
		gameState_ = GAME_STATE::GAME_OVER;
	}
}

void GameScene::SetShaderScreen(void)
{
	/*
	monoRenderer_->Draw();

	// メインに戻す
	SetDrawScreen(mainScreen);
	DrawGraph(0, 0, postEffectScreen_, false);
	//-----------------------------------------

	// ポストエフェクト(走査線)
	//-----------------------------------------
	if (mode_ < MODE::SCAN) { return; }

	SetDrawScreen(postEffectScreen_);

	// 画面を初期化
	ClearDrawScreen();

	scanMaterial_->SetConstBuf(
		1,
		{ SceneManager::GetInstance().GetTotalTime(), 0.0f, 0.0f, 0.0f }
	);
	scanRenderer_->Draw();

	// メインに戻す
	SetDrawScreen(mainScreen);
	DrawGraph(0, 0, postEffectScreen_, false);
	//-----------------------------------------


	// ポストエフェクト(レンズの歪み)
	//-----------------------------------------
	if (mode_ < MODE::LENS) { return; }

	SetDrawScreen(postEffectScreen_);

	// 画面を初期化
	ClearDrawScreen();

	lensRenderer_->Draw();

	// メインに戻す
	SetDrawScreen(mainScreen);
	DrawGraph(0, 0, postEffectScreen_, false);
	//-----------------------------------------


	// ポストエフェクト(ビネット)
	//-----------------------------------------
	if (mode_ < MODE::VINE) { return; }

	SetDrawScreen(postEffectScreen_);

	// 画面を初期化
	ClearDrawScreen();

	vineRenderer_->Draw();

	// メインに戻す
	SetDrawScreen(mainScreen);
	DrawGraph(0, 0, postEffectScreen_, false);
	//-----------------------------------------
	*/
}
