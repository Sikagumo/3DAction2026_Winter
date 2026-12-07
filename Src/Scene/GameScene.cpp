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
#include "../Object/Actor/Stage.h"
#include "../Object/Actor/Character/Player.h"
#include "../Object/Actor/Character/Boss.h"
#include "../Object/Action/ActionPatternController.h"
#include "../Object/Action/ActionController.h"
#include "../Object/Collider/ColliderCapsule.h"
#include "../Object/Collider/ColliderSphere.h"
#include "../Object/Common/AnimationController.h"
#include "../Common/Performance.h"
#include "../Renderer/PixelMaterial.h"
#include "../Renderer/PixelRenderer.h"
#include <algorithm>
#include <cmath>
#include <DxLib.h>
#include "GameScene.h"

namespace
{
	constexpr GameScene::GAME_STATE INIT_GAME_STATE = GameScene::GAME_STATE::PERFORMANCE;
	constexpr float TIME_PERFORM_PREMOVIE = 7.5f;

	constexpr float PERFORM_GAMEOVER_TIME = 3.25f;
	constexpr float PERFORM_END_TIME = 2.5f;
	constexpr float PERFORM_END_SLOW = 1.5f;
	constexpr int PERFORM_END_SLOW_POWER = 2;

	// ゲームオーバー時のガラスひび割れ→破片飛散時間・強度パラメータ
	constexpr float GAME_OVER_SHATTER_DURATION = 1.75f;
	constexpr float SHATTER_REFRACT_SCALE = 1.0f;
	constexpr float SHATTER_BG_DARK_ALPHA = 0.62f;
	constexpr float SHATTER_BLOOD_SCALE = 1.0f;

	// スタン時間
	constexpr float STAN_TIME = 5.0f;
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

	if (postEffectScreen_ != -1)
	{
		DeleteGraph(postEffectScreen_);
	}
	if (gameOverCaptureScreen_ != -1)
	{
		DeleteGraph(gameOverCaptureScreen_);
	}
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
	ui.GetUI(Player::NAME_HP_BER)->SetVisible(false);
	ui.GetUI(Player::NAME_STAMINA_BER)->SetVisible(false);
	ui.GetUI(Boss::NAME_HP_BER)->SetVisible(false);
	ui.GetUI(Boss::NAME_STAMINA_BER)->SetVisible(false);


	// 演出時間割り当て
	camera.Update();
	SceneManager::GetInstance().SetPerformTime(TIME_PERFORM_PREMOVIE);

	// ゲームオーバー時のガラス破砕ポストエフェクト初期化
	postEffectScreen_ = MakeScreen(
		Application::SCREEN_SIZE_X, Application::SCREEN_SIZE_Y, true);
	gameOverCaptureScreen_ = MakeScreen(
		Application::SCREEN_SIZE_X, Application::SCREEN_SIZE_Y, true);
	const float aspect = static_cast<float>(Application::SCREEN_SIZE_X) / static_cast<float>(Application::SCREEN_SIZE_Y);
	shatterMaterial_ = std::make_unique<PixelMaterial>("GlassShatterPS.cso", 2);
	shatterMaterial_->AddConstBuf({ 0.0f, SHATTER_REFRACT_SCALE, SHATTER_BG_DARK_ALPHA, aspect });
	shatterMaterial_->AddConstBuf({ 0.0f, SHATTER_BLOOD_SCALE, 0.0f, 0.0f });
	shatterMaterial_->AddTextureBuf(SceneManager::GetInstance().GetMainScreen());
	shatterMaterial_->AddTextureBuf(gameOverCaptureScreen_);
	shatterRenderer_ = std::make_unique<PixelRenderer>(*shatterMaterial_);
	shatterRenderer_->MakeSquereVertex(
		Vector2(0, 0),
		Vector2(Application::SCREEN_SIZE_X, Application::SCREEN_SIZE_Y));
	gameOverShatterTime_ = 0.0f;
	isCapturedGameOver_ = false;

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
	

	skyDome_->Update();

	stage_->Update();

	player_->Update();

	boss_->Update();
	boss_->SetActionState(static_cast<int>(gameState_));

	Camera& camera = SceneManager::GetInstance().GetCamera();
	camera.SetLockOnTarget(boss_->GetTransform().pos, boss_->GetHp());

	if (gameState_ == GAME_STATE::PERFORMANCE)
	{
		UpdateStatePerformance();
	}
	else if (gameState_ == GAME_STATE::GAME_ACTIVE)
	{
		UpdateStateGameActive();
	}
	else if (gameState_ == GAME_STATE::GAME_OVER)
	{
		UpdateStateGameOver();
	}
	else if (gameState_ == GAME_STATE::GAME_CLEAR)
	{
		if (InputManager::GetInstance().IsTrgDown(InputManager::TYPE::SELECT_DECISION)
			&& !SceneManager::GetInstance().IsActivePerformance())
		{
			SceneManager::GetInstance().ChangeScene(SceneManager::SCENE_ID::TITLE);
		}
	}

	auto& ui = SceneManager::GetInstance().GetUIController();
	bool isActiveGame = (gameState_ == GAME_STATE::GAME_ACTIVE);
	ui.GetUI(Player::NAME_HP_BER)->SetVisible(isActiveGame);
	ui.GetUI(Player::NAME_STAMINA_BER)->SetVisible(isActiveGame);
	ui.GetUI(Boss::NAME_HP_BER)->SetVisible(isActiveGame);
	ui.GetUI(Boss::NAME_STAMINA_BER)->SetVisible(isActiveGame);

	Collision();
}

void GameScene::Draw(void)
{
	// 背景
	skyDome_->Draw();
	stage_->Draw();
	player_->Draw();
	boss_->Draw();

	// シーン遷移(ゲームオーバー時は文字・黒帯を描画せず全画面ガラス破砕のみにする)
	if (gameState_ == GAME_STATE::PERFORMANCE || gameState_ == GAME_STATE::GAME_CLEAR)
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
	}
	else if (gameState_ == GAME_STATE::GAME_ACTIVE)
	{
		boss_->DrawDebug();
		player_->DrawDebug();
	}

#ifdef _DEBUG

	SceneManager::GetInstance().GetCamera().DrawDebug();

#endif

	int mainScreen = SceneManager::GetInstance().GetMainScreen();

	// ゲームオーバー時のガラス破砕ポストエフェクト
	if (gameState_ == GAME_STATE::GAME_OVER
		&& shatterMaterial_
		&& shatterRenderer_ 
		&& postEffectScreen_ != -1)
	{
		// 撃破瞬間の画面を1度だけキャプチャし、飛び散るガラス破片のテクスチャとして保持する
		if (!isCapturedGameOver_ && gameOverCaptureScreen_ != -1)
		{
			SetDrawScreen(gameOverCaptureScreen_);
			ClearDrawScreen();
			DrawGraph(0, 0, mainScreen, false);
			SetDrawScreen(mainScreen);
			isCapturedGameOver_ = true;
		}

		const float progress = (std::min)(1.0f, gameOverShatterTime_ / GAME_OVER_SHATTER_DURATION);
		const float aspect = static_cast<float>(Application::SCREEN_SIZE_X) / static_cast<float>(Application::SCREEN_SIZE_Y);

		shatterMaterial_->SetConstBuf(0, { progress, SHATTER_REFRACT_SCALE, SHATTER_BG_DARK_ALPHA, aspect });
		shatterMaterial_->SetConstBuf(1, { gameOverSeed_, SHATTER_BLOOD_SCALE, 0.0f, 0.0f });

		SetDrawScreen(postEffectScreen_);
		ClearDrawScreen();
		shatterRenderer_->Draw();

		SetDrawScreen(mainScreen);
		DrawGraph(0, 0, postEffectScreen_, false);
		return;
	}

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
		if (player_->IsActiveDodge())
		{
			return;
		}

		// 敵の攻撃
		player_->SetDamage(boss_->GetAttackPower(), 0);
		boss_->ResetColliderAttackArea();

		if (player_->IsActiveParry())
		{
			// 受け流し成功時、敵をスタン
			boss_->SetStanTime(STAN_TIME);
			boss_->GetActionPattern()->GetAnimation()->SetIsChangeReverse();
			return;
		}

		SoundManager::GetInstance().Play(SoundManager::SRC::SE_SWORD_LIGHT, false, true, 0.1f);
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

		SceneManager::GetInstance().GetPerformance().StartHitSlow(PERFORM_END_SLOW, PERFORM_END_SLOW_POWER);
		SceneManager::GetInstance().SetPerformTime(PERFORM_END_TIME);
		gameState_ = GAME_STATE::GAME_CLEAR;
	}
	else if (player_->GetHp() <= 0)
	{
		player_->SetIsAction(false);
		boss_->SetIsAction(false);

		SceneManager::GetInstance().GetPerformance().StartHitSlow(PERFORM_END_SLOW, PERFORM_END_SLOW_POWER);
		SceneManager::GetInstance().SetPerformTime(PERFORM_GAMEOVER_TIME);
		gameState_ = GAME_STATE::GAME_OVER;
		performState_ = 0;
	}
}

void GameScene::UpdateStateGameOver(void)
{
	if (performState_ == 0 && !SceneManager::GetInstance().IsActivePerformance())
	{
		performState_++;
		gameOverShatterTime_ = 0.01f;
		gameOverSeed_ = std::fmodf(SceneManager::GetInstance().GetTotalTime() * 1.37f, 10.0f);
		isCapturedGameOver_ = false;
	}

	if (performState_ > 0)
	{
		gameOverShatterTime_ += SceneManager::GetInstance().GetDeltaTime();

		const float progress = (std::min)(1.0f, gameOverShatterTime_ / GAME_OVER_SHATTER_DURATION);

		if (performState_ == 1 && gameOverShatterTime_ >= (GAME_OVER_SHATTER_DURATION - 0.15f))
		{
			performState_++;
		}
	}
	if (performState_ > 1)
	{
		if (InputManager::GetInstance().IsTrgDown(InputManager::TYPE::SELECT_DECISION)
			&& !SceneManager::GetInstance().IsActivePerformance())
		{
			SceneManager::GetInstance().ChangeScene(SceneManager::SCENE_ID::TITLE);
		}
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
