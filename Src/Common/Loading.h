#pragma once

#include <functional>
#include <string>

/// @brief ローディング画面を制御するクラス
class Loading
{
public:

	/// @brief インスタンスを生成する
	static void CreateInstance(void);

	/// @brief インスタンスを取得する
	/// @return Loading* インスタンスのポインタ
	static Loading* GetInstance(void);

	/// @brief インスタンスを破棄する
	static void DestroyInstance(void);

	/// @brief 初期化処理
	void Initialize(void);

	/// @brief 更新処理
	void Update(void);

	/// @brief 描画処理
	void Draw(void);

	/// @brief 非同期ロードを開始する
	/// @param _loadFunc ロード中に実行する関数オブジェクト
	/// @param _statusText ロード内容の説明テキスト
	void StartAsyncLoad(std::function<void()> _loadFunc, const std::string& _statusText = "");

	/// @brief ロード完了処理を行う
	void EndAsyncLoad(void);

	/// @brief ロード中か確認する
	/// @return bool ロード中ならtrue
	bool IsLoading(void) const { return isLoading_; };

	/// @brief 進捗率を取得する
	/// @return int 進捗率
	int GetProgress(void) const { return static_cast<int>(progress_); };

	/// @brief 進捗率を設定する
	/// @param _progress 設定する進捗率
	void SetProgress(float _progress);

	/// @brief ロード内容の説明テキストを取得・設定する
	const std::string& GetStatusText(void) const { return statusText_; }
	void SetStatusText(const std::string& _statusText) { statusText_ = _statusText; }

private:

	// 定数関連
	static constexpr float MAX_PROGRESS = 100.0f; // 進捗率の最大値
	static constexpr float MIN_PROGRESS = 0.0f;   // 進捗率の最小値

	// シングルトン関連
	static Loading* instance_;

	// 状態関連
	bool isLoading_ = false; // ロード中フラグ
	float progress_ = MIN_PROGRESS; // 進捗率
	int totalLoadCount_ = 0; // ロード開始時の非同期ロード総数
	std::string statusText_ = ""; // ロード内容の説明テキスト

	// ローディング画像のハンドル
	int imageHandle_ = -1;

	/// @brief コンストラクタ
	Loading(void);

	/// @brief デストラクタ
	~Loading(void);

	/// @brief コピーコンストラクタを禁止する
	Loading(const Loading&) = delete;

	/// @brief 代入演算子を禁止する
	Loading& operator=(const Loading&) = delete;

	/// @brief ムーブコンストラクタを禁止する
	Loading(Loading&&) = delete;

	/// @brief ムーブ代入演算子を禁止する
	Loading& operator=(Loading&&) = delete;
};