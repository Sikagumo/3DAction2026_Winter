#include "SceneBase.h"
#include "../Application.h"
#include "../UI/UILayoutController.h"
#include "../UI/UIController.h"
#include "../UI/UIImage.h"
#ifdef _DEBUG
#include "../../Lib/ImGui/imgui.h"
#endif
#include "../Utility/UtilityMath.h"
#include "../Utility/UtilityCollision.h"
#include "../Common/EffectController.h"
#include "../Manager/SoundManager.h"
#include "../Manager/SoundManager.h"
#include "../Camera/Camera.h"
#include "../Manager/InputManager.h"
#include "../Object/Actor/SkyDome.h"
#include "../Object/Actor/ActorBase.h"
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
#include "../Common/EffectCOntroller.h"
#include "../Renderer/PixelMaterial.h"
#include "../Renderer/PixelRenderer.h"
#include "SubScene/PauseScene.h"
#include <algorithm>
#include <cmath>
#include <DxLib.h>
#include "GameScene.h"

namespace
{
	constexpr GameScene::GAME_STATE INIT_GAME_STATE = GameScene::GAME_STATE::PERFORMANCE;
	constexpr float TIME_PERFORM_PREMOVIE = 7.5f;

	// 影の範囲
	constexpr VECTOR SHADOW_AREA_MIN = { -750.0f, -5.0f, -750.0f }; // 最小位置
	constexpr VECTOR SHADOW_AREA_MAX = { 750.0f, 12.5f, 750.0f };   // 最大位置

	constexpr float PERFORM_GAMEOVER_TIME = 3.25f;
	constexpr float PERFORM_END_TIME = 2.5f;
	constexpr float PERFORM_END_SLOW = 1.5f;
	constexpr int PERFORM_END_SLOW_POWER = 2;

	// ゲームオーバー時のガラスひび割れ→破片飛散時間・強度パラメータ
	constexpr float GAME_OVER_SHATTER_DURATION = 1.75f;
	constexpr float SHATTER_REFRACT_SCALE = 1.0f;
	constexpr float SHATTER_BG_DARK_ALPHA = 0.85f; // 背景の透過率
	constexpr float SHATTER_BLOOD_SCALE = 1.0f;

	// ゲームクリア時の和風（濃墨・灰和紙・金泥・灰燼）ポストエフェクトパラメータ
	constexpr float GAME_CLEAR_WAFU_DURATION = 1.80f;
	constexpr float GAME_CLEAR_INK_STRENGTH  = 0.75f; // 濃墨・灰和紙の深さ
	constexpr float GAME_CLEAR_GOLD_STRENGTH = 0.75f; // 金泥・金砂子の艶
	constexpr float GAME_CLEAR_EMBER_AMOUNT  = 0.30f; // 火の粉・黒灰の量

	constexpr const char* NAME_PLAYER = "Player";
	constexpr const char* NAME_BOSS = "Boss";
	constexpr const char* NAME_STAGE = "Stage";
	constexpr const char* NAME_SKYDOME = "SkyDome";

	constexpr const char* NAME_UI_INFO = "Info";
	constexpr const char* NAME_UI_GAMECLEAR = "GameClear";
	constexpr const char* NAME_UI_GAMEOVER = "GameOver";
	constexpr float UI_SCALE_INFO = 1.0f;
	constexpr float UI_SCALE_RESULT = 1.0f;

	constexpr float EFFECT_DAMAGE_SCALE = 2.5f;

	// スタン時間
	constexpr float STAN_TIME = 5.0f;
};

GameScene::GameScene(void)
	: SceneBase()
{
}

GameScene::~GameScene(void)
{
	if (shadowMap_ != -1)
	{
		DeleteShadowMap(shadowMap_);
	}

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

void GameScene::Load(void)
{
	// プレイヤー
	player_ = std::make_unique<Player>();
	player_->Load();

	// ボス
	boss_ = std::make_unique<Boss>(player_);
	boss_->Load();

	// ステージ
	stage_ = std::make_unique<Stage>(player_);
	stage_->Load();

	// UI登録
	auto& ui = SceneManager::GetInstance().GetUIController();
	ui.AddImage(NAME_UI_INFO, ResourceManager::GetInstance().LoadHandleId(ResourceManager::SRC::IMAGE_INFO)
		, { Application::SCREEN_SIZE_X, Application::SCREEN_SIZE_Y }, UI_SCALE_INFO);
	ui.AddImage(NAME_UI_GAMEOVER, ResourceManager::GetInstance().LoadHandleIdsOnce(ResourceManager::SRC::IMAGES_TEXT_RESULT, 0)
		, { Application::SCREEN_HALF_X, Application::SCREEN_HALF_Y }, UI_SCALE_RESULT);
	ui.AddImage(NAME_UI_GAMECLEAR, ResourceManager::GetInstance().LoadHandleIdsOnce(ResourceManager::SRC::IMAGES_TEXT_RESULT, 1)
		, { Application::SCREEN_HALF_X, Application::SCREEN_HALF_Y }, UI_SCALE_RESULT);

	SceneManager::GetInstance().GetEffect()->Load();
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

	player_->Initialize();
	
	boss_->Initialize();
	
	stage_->Initialize();

	// ステージモデルのコライダーをキャラクターに登録
	player_->AddHitCollider(stage_->GetOwnCollider(0));
	boss_->AddHitCollider(stage_->GetOwnCollider(0));

	// 相手の攻撃範囲を取得
	player_->AddHitCollider(boss_->GetOwnCollider(static_cast<int>(CharaBase::COLLIDER_TYPE::ATTACK_AREA)));
	boss_->AddHitCollider(player_->GetOwnCollider(static_cast<int>(CharaBase::COLLIDER_TYPE::ATTACK_AREA)));

	// 影の初期化
	VECTOR lightDir = UtilityMath::VNormalize(SceneManager::LIGHT_DIR);
	constexpr int SHADOW_RESOLUSION = 2048;
	shadowMap_ = MakeShadowMap(SHADOW_RESOLUSION, SHADOW_RESOLUSION);
	SetShadowMapLightDirection(shadowMap_, lightDir);
	SetShadowMapDrawArea(shadowMap_, SHADOW_AREA_MIN, SHADOW_AREA_MAX);

	// 深度バイアス微調整(縞模様が出る場合に調整)
	SetShadowMapAdjustDepth(shadowMap_, 0.0005f);

	// カメラ登録
	Camera& camera = SceneManager::GetInstance().GetCamera();
	camera.SetFollow(&player_->GetTransform());
	camera.SetCameraMode(Camera::MODE::FOLLOW);
	camera.AddHitCollider(stage_->GetOwnCollider(0));

	auto& ui = SceneManager::GetInstance().GetUIController();
	ui.GetUI(NAME_UI_INFO)->SetVisible(false);
	ui.GetUI(NAME_UI_GAMECLEAR)->SetVisible(false);
	ui.GetUI(NAME_UI_GAMEOVER)->SetVisible(false);
	ui.GetUI(Player::NAME_HP_BER)->SetVisible(false);
	ui.GetUI(Player::NAME_STAMINA_BER)->SetVisible(false);
	ui.GetUI(Boss::NAME_HP_BER)->SetVisible(false);
	ui.GetUI(Boss::NAME_STAMINA_BER)->SetVisible(false);

	SceneManager::GetInstance().GetEffect()->Initialize();

	// 演出時間割り当て
	camera.Update();
	SceneManager::GetInstance().SetPerformTime(TIME_PERFORM_PREMOVIE);

	// シェーダ初期化
	InitShader();

	// 初期モード
	gameState_ = INIT_GAME_STATE;

	constexpr VECTOR PERFORM_TO_POS = { 0.0f, 67.5f, 425.0f };
	constexpr VECTOR PERFORM_TARGET_POS = { 0.0f, 55.0f, 485.0f };
	camera.SetTrackingTarget(PERFORM_TO_POS, UtilityMath::AXIS_Y, PERFORM_TARGET_POS, TIME_PERFORM_PREMOVIE - 2.0f);
}

void GameScene::InitShader(void)
{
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

	// ゲームクリア時の和風（濃墨・灰和紙・金泥・灰燼）ポストエフェクト初期化
	const float texelX = 1.0f / static_cast<float>(Application::SCREEN_SIZE_X);
	const float texelY = 1.0f / static_cast<float>(Application::SCREEN_SIZE_Y);
	gameClearMaterial_ = std::make_unique<PixelMaterial>("GameClearWafuPS.cso", 2);
	gameClearMaterial_->SetTextureAddress(PixelMaterial::TEXADDRESS::CLAMP);
	gameClearMaterial_->AddConstBuf({ 0.0f, 0.0f, aspect, GAME_CLEAR_INK_STRENGTH });
	gameClearMaterial_->AddConstBuf({ GAME_CLEAR_GOLD_STRENGTH, GAME_CLEAR_EMBER_AMOUNT, texelX, texelY });
	gameClearMaterial_->AddTextureBuf(SceneManager::GetInstance().GetMainScreen());
	gameClearRenderer_ = std::make_unique<PixelRenderer>(*gameClearMaterial_);
	gameClearRenderer_->MakeSquereVertex(
		Vector2(0, 0),
		Vector2(Application::SCREEN_SIZE_X, Application::SCREEN_SIZE_Y));
	gameClearEffectTime_ = 0.0f;
}


void GameScene::Update(void)
{
	if (SceneManager::GetInstance().IsPause()) { return; }
	else
	{
		InputManager::GetInstance().SetCursorMode(Input::CURSOR_MODE::CONFINED_SIDE);

		if (InputManager::GetInstance().IsTrgDown(InputManager::TYPE::PAUSE)
			&& gameState_ != GAME_STATE::GAME_OVER && gameState_ != GAME_STATE::GAME_CLEAR)
		{
			SceneManager::GetInstance().PushScene(std::make_unique<PauseScene>());
			return;
		}
	}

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

		Collision();
	}
	else if (gameState_ == GAME_STATE::GAME_OVER)
	{
		UpdateStateGameOver();
	}
	else if (gameState_ == GAME_STATE::GAME_CLEAR)
	{
		gameClearEffectTime_ += SceneManager::GetInstance().GetDeltaTime();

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
}

void GameScene::Draw(void)
{
	stage_->Draw();

	// 影適応
	ShadowMap_DrawSetup(shadowMap_);
	player_->SetIsShadowPass(true);

	player_->Draw();
	boss_->Draw();

	player_->SetIsShadowPass(false);
	// 影適応終了
	ShadowMap_DrawEnd();

	// 影マップをスロット0に適用
	SetUseShadowMap(0, shadowMap_);
	{
		stage_->Draw();
		player_->Draw();
		boss_->Draw();
	}
	// 影マップの適用を解除
	SetUseShadowMap(0, -1);

	int mainScreen = SceneManager::GetInstance().GetMainScreen();

	// ゲームクリア時の和風（濃墨・灰和紙・金泥・灰燼）ポストエフェクト
	if (gameState_ == GAME_STATE::GAME_CLEAR
		&& gameClearMaterial_
		&& gameClearRenderer_
		&& postEffectScreen_ != -1)
	{
		const float progress = (std::min)(1.0f, gameClearEffectTime_ / GAME_CLEAR_WAFU_DURATION);
		const float aspect = static_cast<float>(Application::SCREEN_SIZE_X) / static_cast<float>(Application::SCREEN_SIZE_Y);
		const float texelX = 1.0f / static_cast<float>(Application::SCREEN_SIZE_X);
		const float texelY = 1.0f / static_cast<float>(Application::SCREEN_SIZE_Y);

		gameClearMaterial_->SetTextureBuf(0, mainScreen);
		gameClearMaterial_->SetConstBuf(0, { progress, gameClearEffectTime_, aspect, GAME_CLEAR_INK_STRENGTH });
		gameClearMaterial_->SetConstBuf(1, { GAME_CLEAR_GOLD_STRENGTH, GAME_CLEAR_EMBER_AMOUNT, texelX, texelY });

		SetDrawScreen(postEffectScreen_);
		ClearDrawScreen();
		gameClearRenderer_->Draw();

		SetDrawScreen(mainScreen);
		DrawGraph(0, 0, postEffectScreen_, false);
		SceneManager::GetInstance().GetCamera().SetBeforeDraw();
	}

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
			DrawGraph(0, 0, mainScreen, false);
			SetDrawScreen(mainScreen);
			isCapturedGameOver_ = true;
		}

		const float progress = (std::min)(1.0f, gameOverShatterTime_ / GAME_OVER_SHATTER_DURATION);
		const float aspect = static_cast<float>(Application::SCREEN_SIZE_X) / static_cast<float>(Application::SCREEN_SIZE_Y);

		shatterMaterial_->SetConstBuf(0, { progress, SHATTER_REFRACT_SCALE, SHATTER_BG_DARK_ALPHA, aspect });
		shatterMaterial_->SetConstBuf(1, { gameOverSeed_, SHATTER_BLOOD_SCALE, 0.0f, 0.0f });

		SetDrawScreen(postEffectScreen_);

		shatterRenderer_->Draw();

		SetDrawScreen(mainScreen);
		DrawGraph(0, 0, postEffectScreen_, false);
	}

#ifdef _DEBUG
	if (!(gameState_ == GAME_STATE::PERFORMANCE || gameState_ == GAME_STATE::GAME_CLEAR)
		&& gameState_ == GAME_STATE::GAME_ACTIVE)
	{
		boss_->DrawDebug();
		player_->DrawDebug();
	}

	SceneManager::GetInstance().GetCamera().DrawDebug();

	if (SceneManager::GetInstance().GetIsDebugMode())
	{
		// ImGUI調整の描画
		if (ImGui::Begin("Sword / Scabbard"))
		{
			if (player_)
			{
				player_->DrawSwordImGui();
			}
			ImGui::Separator();

			if (boss_)
			{
				boss_->DrawSwordImGui();
			}
		}
		ImGui::End();
	}
#endif

	// 画面シェーダーを反映
	SetShaderScreen();
}

void GameScene::Collision(void)
{
	constexpr int COLLIDER_TYPE_ATTACK_AREA = static_cast<int>(CharaBase::COLLIDER_TYPE::ATTACK_AREA);
	constexpr int COLLIDER_TYPE_CAPSULE = static_cast<int>(CharaBase::COLLIDER_TYPE::CAPSULE);

	const auto& playerAttack = dynamic_cast<const ColliderCapsule*>(player_->GetOwnCollider(COLLIDER_TYPE_ATTACK_AREA));
	const auto& bossCapsule = dynamic_cast<const ColliderCapsule*>(boss_->GetOwnCollider(COLLIDER_TYPE_CAPSULE));
	VECTOR effectPos = UtilityMath::VECTOR_ZERO;

	if (UtilityCollision::IsHitCapsuleToCapsule(*playerAttack, *bossCapsule))
	{

		// プレイヤーの攻撃
		boss_->SetDamage(player_->GetAttackPower(), boss_->GetAttackPowerStamina());
		player_->ResetColliderAttackArea();

		effectPos = boss_->GetTransform().pos;
		effectPos.y += 40.0;
		SceneManager::GetInstance().GetEffect()->Play(EffectController::EFFECT_TYPE::DAMAGE,
			effectPos, 1.5f, EFFECT_DAMAGE_SCALE);

		SceneManager::GetInstance().GetPerformance().StartHitStop(player_->GetCurActionHitStopTime(),0, 0, 0.0f);
		SoundManager::GetInstance().Play(SoundManager::SRC::SE_SWORD_LIGHT, false);
	}

	const auto& bossAttack = dynamic_cast<const ColliderCapsule*>(boss_->GetOwnCollider(COLLIDER_TYPE_ATTACK_AREA));
	const auto& playerCapsule = dynamic_cast<const ColliderCapsule*>(player_->GetOwnCollider(COLLIDER_TYPE_CAPSULE));

	if (UtilityCollision::IsHitCapsuleToCapsule(*bossAttack, *playerCapsule))
	{
		if (player_->IsActiveDodge())
		{
			// 回避で敵の攻撃ダメージを受けなかった場合、回避無敵中のプレイヤー残像頂点シェーダを有効化
			player_->ActivateDodgeAfterimage();
			boss_->ResetColliderAttackArea();
			return;
		}

		// 敵の攻撃
		player_->SetDamage(boss_->GetAttackPower(), boss_->GetAttackPowerStamina());
		boss_->ResetColliderAttackArea();

		if (player_->IsActiveParry())
		{
			// 受け流し成功時、敵をスタン
			boss_->SetDamage(0, 8);
			boss_->SetStanTime(STAN_TIME);
			boss_->GetActionPattern()->GetAnimation()->SetIsChangeReverse();
			return;
		}

		if (player_->GetStaminaRate() <= 0.5f)
		{
			SceneManager::GetInstance().GetPerformance().StartShake(0.375f);
		}

		effectPos = player_->GetTransform().pos;
		effectPos.y += 40.0f;
		SceneManager::GetInstance().GetEffect()->Play(EffectController::EFFECT_TYPE::DAMAGE,
			effectPos, 1.5f, EFFECT_DAMAGE_SCALE);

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

	if (boss_->GetHp() <= 0)
	{
		player_->SetIsAction(false);
		boss_->SetIsAction(false);

		SceneManager::GetInstance().GetPerformance().StartHitSlow(PERFORM_END_SLOW, PERFORM_END_SLOW_POWER);
		SceneManager::GetInstance().SetPerformTime(PERFORM_END_TIME);
		SceneManager::GetInstance().GetUIController().GetUI(NAME_UI_GAMECLEAR)->SetVisible(true);
		gameClearEffectTime_ = 0.01f;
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
		SceneManager::GetInstance().GetUIController().GetUI(NAME_UI_GAMEOVER)->SetVisible(true);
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
