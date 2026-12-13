#include "LoadingScene.h"
#include <DxLib.h>
#include <algorithm>
#include <cmath>
#include "../../Application.h"
#include "../../Common/Loading.h"
#include "../../Manager/ResourceManager.h"
#include "../../Manager/SceneManager.h"

namespace
{
	constexpr int BAR_WIDTH = 520;
	constexpr int BAR_HEIGHT = 24;
	constexpr int BAR_OFFSET_Y = 40;
	constexpr int TEXT_OFFSET_Y = -36;
	constexpr int STATUS_OFFSET_Y = -6;
	constexpr int REMAIN_OFFSET_Y = 78;
	constexpr int LIST_START_OFFSET_Y = 112;
	constexpr int LIST_LINE_HEIGHT = 22;
	constexpr size_t MAX_DISPLAY_PATHS = 5;
	constexpr float PROGRESS_MAX = 100.0f;
}

LoadingScene::LoadingScene(void)
	: SceneBase()
{
}

void LoadingScene::Load(void)
{
}

void LoadingScene::Initialize(void)
{
	elapsedTime_ = 0.0f;
	auto* loading = Loading::GetInstance();
	displayProgress_ = (loading != nullptr) ? static_cast<float>(loading->GetProgress()) : 0.0f;
	statusText_ = (loading != nullptr) ? loading->GetStatusText() : "";
	remainLoadCount_ = GetASyncLoadNum();

#ifdef _DEBUG
	loadingPaths_ = ResourceManager::GetInstance().GetAsyncLoadingPaths();
#endif
}

void LoadingScene::Update(void)
{
	elapsedTime_ += SceneManager::GetInstance().GetDeltaTime();

	auto* loading = Loading::GetInstance();
	if (loading != nullptr)
	{
		loading->Update();
		displayProgress_ = static_cast<float>(loading->GetProgress());
		statusText_ = loading->GetStatusText();
	}

	remainLoadCount_ = GetASyncLoadNum();

#ifdef _DEBUG
	loadingPaths_ = ResourceManager::GetInstance().GetAsyncLoadingPaths();
#endif
}

void LoadingScene::Draw(void)
{
	const unsigned int BLACK_COLOR = GetColor(0, 0, 0);
	const unsigned int WHITE_COLOR = GetColor(255, 255, 255);
	const unsigned int SUB_TEXT_COLOR = GetColor(210, 210, 220);
	const unsigned int GRAY_COLOR = GetColor(160, 160, 160);

	// 背景を黒で塗りつぶす
	DrawBox(0, 0, Application::SCREEN_SIZE_X, Application::SCREEN_SIZE_Y, BLACK_COLOR, TRUE);

	const int centerX = Application::SCREEN_HALF_X;
	const int centerY = Application::SCREEN_HALF_Y;

	// ドットアニメーション付きローディングテキストと進捗値(%)
	const int dotCount = static_cast<int>(elapsedTime_ * 3.0f) % 4;
	const char* dots[] = { "", ".", "..", "..." };
	const int progressInt = std::clamp(static_cast<int>(displayProgress_), 0, 100);

	DrawFormatString(centerX - 110, centerY + TEXT_OFFSET_Y, WHITE_COLOR,
		"NOW LOADING%s  %3d%%", dots[dotCount], progressInt);

	// 現在行っているロード処理の内容を表示
	const char* currentTask = (remainLoadCount_ <= 0)
		? "リソースの読み込み完了・シーン初期化中..."
		: statusText_.c_str();

	DrawFormatString(centerX - (BAR_WIDTH / 2), centerY + STATUS_OFFSET_Y, SUB_TEXT_COLOR,
		"処理内容: %s", currentTask);

	// プログレスバー描画
	DrawProgressBar(centerX, centerY + BAR_OFFSET_Y, displayProgress_);

#ifdef _DEBUG

	// 残りリソース数の表示
	DrawFormatString(centerX - (BAR_WIDTH / 2), centerY + REMAIN_OFFSET_Y, GRAY_COLOR,
		"残り非同期ロード数: %d", remainLoadCount_);

	// 読み込み中のリソースファイル一覧を表示
	const int listX = centerX - (BAR_WIDTH / 2);
	int listY = centerY + LIST_START_OFFSET_Y;
	const size_t count = (std::min)(loadingPaths_.size(), MAX_DISPLAY_PATHS);
	for (size_t i = 0; i < count; i++)
	{
		DrawFormatString(listX, listY, GRAY_COLOR, "・読み込み中: %s", loadingPaths_[i].c_str());
		listY += LIST_LINE_HEIGHT;
	}
	if (loadingPaths_.size() > MAX_DISPLAY_PATHS)
	{
		DrawFormatString(listX, listY, GRAY_COLOR, "...ほか %zu 件",
			loadingPaths_.size() - MAX_DISPLAY_PATHS);
	}
#endif
}

void LoadingScene::DrawProgressBar(int centerX, int centerY, float progress) const
{
	const int left = centerX - (BAR_WIDTH / 2);
	const int top = centerY - (BAR_HEIGHT / 2);
	const int right = left + BAR_WIDTH;
	const int bottom = top + BAR_HEIGHT;

	const unsigned int BG_COLOR = GetColor(35, 35, 40);
	const unsigned int FILL_COLOR = GetColor(200, 45, 55);
	const unsigned int BORDER_COLOR = GetColor(220, 220, 220);

	// バー背景
	DrawBox(left, top, right, bottom, BG_COLOR, TRUE);

	// 進捗バー本体
	const float rate = std::clamp(progress / PROGRESS_MAX, 0.0f, 1.0f);
	const int fillWidth = static_cast<int>(static_cast<float>(BAR_WIDTH) * rate);
	if (fillWidth > 0)
	{
		DrawBox(left, top, left + fillWidth, bottom, FILL_COLOR, TRUE);
	}

	// 外枠
	DrawBox(left, top, right, bottom, BORDER_COLOR, FALSE);
}
