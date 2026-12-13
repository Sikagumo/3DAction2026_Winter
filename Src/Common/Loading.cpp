#include "../Application.h"
#include "../Manager/ResourceManager.h"
#include "../Manager/SceneManager.h"
#include "../Utility/UtilityMath.h"
#include <DxLib.h>
#include <iostream>
#include "Loading.h"

Loading* Loading::instance_ = nullptr;

void Loading::CreateInstance(void)
{
	if (!instance_)
	{
		instance_ = new Loading();
	}
}

Loading* Loading::GetInstance(void)
{
	return instance_;
}

void Loading::DestroyInstance(void)
{
	if (instance_ != nullptr)
	{
		delete instance_;
		instance_ = nullptr;
	}
}

Loading::Loading(void)
{
	
}

Loading::~Loading(void)
{
	if (imageHandle_ != -1)
	{
		DeleteGraph(imageHandle_);
		imageHandle_ = -1;
	}
}

void Loading::Initialize(void)
{
	isLoading_ = false;
	progress_ = MIN_PROGRESS;
	totalLoadCount_ = 0;
	statusText_ = "リソースを読み込み中...";
}

void Loading::StartAsyncLoad(std::function<void()> _loadFunc, const std::string& _statusText)
{
	if (isLoading_) { return; }

	Initialize();
	if (!_statusText.empty())
	{
		statusText_ = _statusText;
	}
	isLoading_ = true;

	SetUseASyncLoadFlag(true);

	if (_loadFunc)
	{
		_loadFunc();
	}

	SetUseASyncLoadFlag(false);

	// 非同期ロード開始時点の総数を記録
	totalLoadCount_ = GetASyncLoadNum();
}

void Loading::Update(void)
{
	if (!isLoading_) { return; }

	// 残りの非同期ロード数を取得
	const int LOAD_COUNT = GetASyncLoadNum();

	// 全ての非同期ロードが完全に終了した場合のみ完了とする
	if (LOAD_COUNT <= 0)
	{
		EndAsyncLoad();
		return;
	}

	// 実ロード残数に応じた進捗率を算出(完了前は最大99%で止める)
	if (totalLoadCount_ > 0)
	{
		const float rate = static_cast<float>(totalLoadCount_ - LOAD_COUNT) / static_cast<float>(totalLoadCount_);
		const float clampedProgress = (rate * MAX_PROGRESS >= 99.0f) ? 99.0f : (rate * MAX_PROGRESS);
		if (clampedProgress > progress_)
		{
			SetProgress(clampedProgress);
		}
	}
}

void Loading::Draw(void)
{
	const unsigned int BLACK_COLOR = GetColor(0, 0, 0);

	// 背景を黒で塗りつぶす
	DrawBox(0, 0, Application::SCREEN_SIZE_X, Application::SCREEN_SIZE_Y, BLACK_COLOR, true);

	const float ROTATION_SPEED = 3.0f;  // 回転速度
	const float CIRCLE_RADIUS = 350.0f; // 回転の半径

	float gameTime = SceneManager::GetInstance().GetTotalTime(); // ゲームの経過時間
	float currentAngle = gameTime * ROTATION_SPEED;            // 現在の角度

	VECTOR centerPosition = VGet(Application::SCREEN_HALF_X, Application::SCREEN_HALF_Y, 0.0f);
	VECTOR drawPosition = UtilityMath::GetCirclePos(centerPosition, CIRCLE_RADIUS, currentAngle);

	float rotationAngle = currentAngle + (DX_PI_F / 2.0f); 

	if (imageHandle_ != -1)
	{
		DrawRotaGraph(static_cast<int>(drawPosition.x), static_cast<int>(drawPosition.y),
			0.2f, rotationAngle, imageHandle_, true);
	}
	else
	{
		// 画像未設定時の簡易ローディング表示
		const unsigned int WHITE_COLOR = GetColor(255, 255, 255);
		DrawFormatString(Application::SCREEN_HALF_X - 60, Application::SCREEN_HALF_Y - 10,
			WHITE_COLOR, "Loading... %d%%", GetProgress());
	}
}

void Loading::EndAsyncLoad(void)
{
	isLoading_ = false;
	progress_ = MAX_PROGRESS;
}

void Loading::SetProgress(float _progress)
{
	if (_progress < MIN_PROGRESS)
	{
		_progress = MIN_PROGRESS;
	}
	if (_progress > MAX_PROGRESS)
	{
		_progress = MAX_PROGRESS;
	}
	progress_ = _progress;
}