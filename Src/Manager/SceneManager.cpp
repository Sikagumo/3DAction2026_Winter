#include "../Application.h"
#include "../Common/Fader.h"
#include "../Scene/SceneBase.h"
#include "../Scene/TitleScene.h"
#include "../Scene/GameScene.h"
#include "../Scene/SubScene/PauseScene.h"
#include "../Scene/SubScene/LoadingScene.h"
#include "ResourceManager.h"
#include "SoundManager.h"
#include "InputManager.h"
#include "../UI/UIController.h"
#include "../Object/Actor/ActorBase.h"
#include "../Camera/Camera.h"
#include "../Common/Performance.h"
#include "../Common/Loading.h"
#include "../Common/EffectController.h"
#include "../Utility/UtilityMath.h"
#include <chrono>
#include <map>
#include <DxLib.h>
#include <EffekseerForDXLib.h>
#include "SceneManager.h"

namespace
{
	constexpr SceneManager::SCENE_ID START_SCENE = SceneManager::SCENE_ID::TITLE;

	constexpr COLOR_U8 COLOR_BACK = { 0, 0, 0 };

	constexpr VECTOR LIGHT_DIR = { 0.3f, -0.7f, 0.8f };

	constexpr COLOR_U8 COLOR_FOG = { 0, 0, 0 };
	constexpr float FOG_START = 25000.0f;
	constexpr float FOG_END = 50000.0f;
};

SceneManager* SceneManager::instance_ = nullptr;

SceneManager::SceneManager(void)
	: deltaTime_(1.0f / 60.0f)
	, scenes_{}
{
}

void SceneManager::CreateInstance()
{
	if (instance_ == nullptr)
	{
		instance_ = new SceneManager();
	}
	instance_->Initialize();
}

SceneManager& SceneManager::GetInstance(void)
{
	return *instance_;
}

void SceneManager::Initialize(void)
{
	sceneId_ = SCENE_ID::TITLE;
	waitSceneId_ = SCENE_ID::NONE;

	fader_ = std::make_unique<Fader>();

	// 演出
	performance_ = std::make_unique<Performance>();
	performance_->Initialize();

	// カメラ
	camera_ = std::make_unique<Camera>();
	camera_->Initialize();

	// UI
	ui_ = std::make_unique<UIController>();

	// エフェクト
	effect_ = std::make_unique<EffectController>();
	effect_->Initialize();

	// 非同期ロード
	Loading::CreateInstance();
	Loading::GetInstance()->Initialize();

	isSceneChanging_ = false;

	// デルタタイム
	preTime_ = std::chrono::system_clock::now();

	// 画面割り当て
	mainScreen_ = MakeScreen(Application::SCREEN_SIZE_X, Application::SCREEN_SIZE_Y, true);

	// 3D用の設定
	Init3D();

	// 初期シーンの設定
#ifdef _DEBUG
	DoChangeScene(START_SCENE);
#else
	DoChangeScene(SCENE_ID::TITLE);
#endif
}

void SceneManager::Init3D(void)
{
	// 背景色設定
	SetBackgroundColor(COLOR_BACK.r, COLOR_BACK.g, COLOR_BACK.b);

	// Zバッファを有効にする
	SetUseZBuffer3D(true);

	// Zバッファへの書き込みを有効にする
	SetWriteZBuffer3D(true);

	// バックカリングを有効にする
	SetUseBackCulling(true);

	// ライトの設定
	SetUseLighting(true);
	
	// ライトの設定
	ChangeLightTypeDir(UtilityMath::VNormalize(LIGHT_DIR));	

	// フォグ設定
	SetFogEnable(true);
	SetFogColor(COLOR_FOG.r, COLOR_FOG.g, COLOR_FOG.b);
	SetFogStartEnd(FOG_START, FOG_END);
}

void SceneManager::Update(void)
{
	if (scenes_.empty()) { return; }

	const bool IS_PRE_HIT_STOP = performance_->IsHitStop();

	UpdateDeltaTime();

	performance_->Update();

	effect_->Update();

	// 遅延の間引きフレームでは更新しない
	if (performance_->IsSkipFrame()) { return; }

	if (!IS_PRE_HIT_STOP)
	{
		// ゲーム実行時間
		totalTime_ += deltaTime_;

		// 演出時間
		performTime_ = ((performTime_ > 0.0f) ? (performTime_ - deltaTime_) : 0.0f);

		if (CheckHitKey(KEY_INPUT_RETURN))
		{
			performance_->StartHitSlow(3.0f);
		}

		fader_->Update();

		if (Loading::GetInstance()->IsLoading())
		{
			// ローディングサブシーン更新
			scenes_.back()->Update();

			// すべての非同期ロードが完全に完了したらサブシーンを閉じて本シーンを初期化
			if (!Loading::GetInstance()->IsLoading() && GetASyncLoadNum() <= 0)
			{
				PopScene();
				scenes_.back()->Initialize();
				ResetDeltaTime();

				if (isSceneChanging_)
				{
					fader_->SetFade(Fader::STATE::FADE_IN);
				}
			}
		}
		else
		{
			if (isSceneChanging_)
			{
				FadeScreen();
			}
			else
			{
				// シーン更新
				scenes_.back()->Update();
			}

			// カメラ更新
			camera_->Update();
		}
	}

	if (InputManager::GetInstance().IsTrgDown(InputManager::TYPE::DEBUG_MODE))
	{
		// デバッグモード切替
		isDebugMode_ = !isDebugMode_;

		if (isDebugMode_)
		{
			InputManager::GetInstance().SetCursorMode(Input::CURSOR_MODE::NONE);
		}
		else if (sceneId_ == SCENE_ID::GAME)
		{
			InputManager::GetInstance().SetCursorMode(Input::CURSOR_MODE::CONFINED_SIDE);
		}
	}

	ui_->Update();
}

void SceneManager::Draw(void)
{
	// 描画先グラフィック領域の指定
	// (３Ｄ描画で使用するカメラの設定などがリセットされる)
	SetDrawScreen(mainScreen_);

	// 画面を初期化
	ClearDrawScreen();

	if (Loading::GetInstance()->IsLoading())
	{
		// ローディングサブシーン描画
		scenes_.back()->Draw();
	}
	else
	{
		// カメラ設定
		camera_->SetBeforeDraw();

		// Effekseerにより再生中のエフェクトを更新する。
		UpdateEffekseer3D();

		// 乗っているシーンを全て描画
		for (auto& scene : scenes_)
		{
			scene->Draw();
		}

		// UI描画
		ui_->Draw();

		// 主にポストエフェクト用
		camera_->Draw();

		// Effekseerにより再生中のエフェクトを描画する。
		DrawEffekseer3D();

		// 暗転・明転
		fader_->Draw();
	}

	// 背面スクリーンにメインスクリーンを描画
	SetDrawScreen(DX_SCREEN_BACK);
	Vector2 offset = performance_->GetDrawOffset();
	DrawGraph(offset.x, offset.y, mainScreen_, true);
}

void SceneManager::DestroyInstance(void)
{
	Loading::DestroyInstance();
	DeleteGraph(mainScreen_);
	delete instance_;
	instance_ = nullptr;
}

void SceneManager::ChangeScene(SCENE_ID nextId)
{
	// フェード処理が終わってからシーンを変える場合もあるため、
	// 遷移先シーンをメンバ変数に保持
	waitSceneId_ = nextId;

	// フェードアウト(暗転)を開始する
	fader_->SetFade(Fader::STATE::FADE_OUT);
	isSceneChanging_ = true;
}


float SceneManager::GetDeltaTime(void) const
{
	//return 1.0f / 60.0f;
	return deltaTime_;
}

void SceneManager::PushScene(std::unique_ptr<SceneBase> scene)
{
	scene->Initialize();
	scenes_.push_back(std::move(scene));

	if (IsPause())
	{
		InputManager::GetInstance().SetCursorMode(Input::CURSOR_MODE::NONE);
	}
}

void SceneManager::PopScene(void)
{
	if (scenes_.size() > 1)
	{
		scenes_.pop_back();
	}
}

void SceneManager::ResetScene(std::unique_ptr<SceneBase> scene)
{
	scenes_.clear();
	scenes_.push_back(std::move(scene));
}

void SceneManager::ResetDeltaTime(void)
{
	deltaTime_ = 0.016f;
	preTime_ = std::chrono::system_clock::now();
}

void SceneManager::DoChangeScene(SCENE_ID sceneId)
{
	// 音声全停止
	if (sceneId_ == SCENE_ID::GAME && sceneId == SCENE_ID::TITLE)
	{
		SoundManager::GetInstance().StopAll();
	}

	// シーンを変更する
	sceneId_ = sceneId;

	switch (sceneId_)
	{
		case SCENE_ID::TITLE:
		{
			camera_->Initialize();
			ChangeScene(std::make_unique<TitleScene>());
			InputManager::GetInstance().SetCursorMode(Input::CURSOR_MODE::NONE);
		}
		break;

		case SCENE_ID::GAME:
		{
#ifdef _DEBUG
			// パラメータ再読み込み
			if (isDebugMode_)
			{
				Application::GetInstance().LoadStatus();
			}
#endif
			camera_->Initialize();
			ChangeScene(std::make_unique<GameScene>());
			InputManager::GetInstance().SetCursorMode(Input::CURSOR_MODE::CONFINED_SIDE);
		}
		break;
	}

	ResetDeltaTime();

	waitSceneId_ = SCENE_ID::NONE;
}

void SceneManager::ChangeScene(std::unique_ptr<SceneBase> scene)
{
	if (!scenes_.empty())
	{
		// UI削除
		SceneManager::GetInstance().GetUIController().ClearAll();

		// 音声・エフェクト等の常駐リソースは残し、シーン固有の画像・モデル・アニメを部分解放
		auto& res = ResourceManager::GetInstance();
		res.ReleaseTarget(Resource::LOAD_TYPE::IMAGE);
		res.ReleaseTarget(Resource::LOAD_TYPE::IMAGES);
		res.ReleaseTarget(Resource::LOAD_TYPE::MODEL);
		res.ReleaseTarget(Resource::LOAD_TYPE::ANIMATION);
	}

	if (scenes_.empty())
	{
		// 新規シーンの格納
		scenes_.push_back(std::move(scene));
	}
	else
	{
		// 割り当て済みのシーンを破棄
		scenes_.back() = std::move(scene);
	}

	// 非同期ロード開始
	ActiveAsyncLoad();
}

void SceneManager::FadeScreen(void)
{
	Fader::STATE fState = fader_->GetState();

	switch (fState)
	{
		case Fader::STATE::FADE_IN:
		{
			// 明転中
			if (fader_->IsEnd())
			{
				// 明転が終了したら、フェード処理終了
				fader_->SetFade(Fader::STATE::NONE);
				isSceneChanging_ = false;
			}
		}
		break;

		case Fader::STATE::FADE_OUT:
		{
			// 暗転中
			if (fader_->IsEnd())
			{
				// 完全に暗転してからシーン遷移・非同期ロード開始
				DoChangeScene(waitSceneId_);

				// 非同期ロードが発生しなかった場合は即座に初期化して明転へ
				if (!Loading::GetInstance()->IsLoading())
				{
					scenes_.back()->Initialize();
					fader_->SetFade(Fader::STATE::FADE_IN);
				}
			}
		}
		break;
	}
}

void SceneManager::UpdateDeltaTime(void)
{
	auto nowTime = std::chrono::system_clock::now();
	deltaTime_ = static_cast<float>(
		std::chrono::duration_cast<std::chrono::nanoseconds>(nowTime - preTime_).count() / 1000000000.0);
	preTime_ = nowTime;
}

void SceneManager::ActiveAsyncLoad(void)
{
	SceneBase* targetScene = scenes_.back().get();
	std::string loadStatusText = "シーンのリソースを読み込み中...";
	if (sceneId_ == SCENE_ID::TITLE)
	{
		ResourceManager::GetInstance().InitializeTitleScene();
		loadStatusText = "タイトル画面のリソースを読み込み中...";
	}
	else if (sceneId_ == SCENE_ID::GAME)
	{
		ResourceManager::GetInstance().InitializeGameScene();
		loadStatusText = "ゲーム画面のリソース(キャラ・ステージ)を読み込み中...";
	}

	Loading::GetInstance()->StartAsyncLoad([targetScene]()
		{
			targetScene->Load();
		}, loadStatusText);

	// ローディングの値を表示するサブシーンを積む
	auto loadingScene = std::make_unique<LoadingScene>();
	loadingScene->Initialize();
	PushScene(std::move(loadingScene));
}
