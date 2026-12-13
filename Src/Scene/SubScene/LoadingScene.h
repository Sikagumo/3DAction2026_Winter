#pragma once
#include <string>
#include <vector>
#include "../SceneBase.h"

/// @brief 非同期ロードの進捗値を表示するサブシーン
class LoadingScene : public SceneBase
{
public:

	LoadingScene(void);
	~LoadingScene(void) override = default;

	void Load(void) override;
	void Initialize(void) override;
	void Update(void) override;
	void Draw(void) override;


private:

	// 演出用の経過時間
	float elapsedTime_ = 0.0f;

	// 表示用の進捗率(0.0f ～ 100.0f)
	float displayProgress_ = 0.0f;

	// 残りの非同期ロード数
	int remainLoadCount_ = 0;

	// 現在のロード内容テキスト
	std::string statusText_ = "";

	// 現在非同期ロード中のリソースパス一覧
	std::vector<std::string> loadingPaths_;

	/// @brief プログレスバーの描画
	void DrawProgressBar(int centerX, int centerY, float progress) const;
};
