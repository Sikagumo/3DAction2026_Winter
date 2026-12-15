#pragma once
#include <memory>
#include <chrono>
#include <list>
#include "../UI/UIController.h"

class SceneBase;
class Fader;
class UIController;
class Camera;
class Performance;
class EffectController;

class SceneManager
{
public:

	/// @brief シーン管理用
	enum class SCENE_ID
	{
		NONE = -1,
		TITLE,
		GAME
	};

	static constexpr VECTOR LIGHT_DIR = { 0.3f, -0.7f, 0.8f };
	
	/// @brief インスタンス処理
	static void CreateInstance(void);
	static SceneManager& GetInstance(void);
	void DestroyInstance(void);

	void Initialize(void);
	void Init3D(void);
	void Update(void);
	void Draw(void);


	/// @brief 状態遷移
	/// @param nextId 遷移後のシーン
	void ChangeScene(SCENE_ID nextId);

	/// @brief 現在シーンID取得
	SCENE_ID GetSceneID(void)const { return sceneId_; }

	/// @brief デルタタイムの取得
	float GetDeltaTime(void) const;

	/// @brief UI管理クラス取得
	UIController& GetUIController(void) const { return *ui_; }

	/// @brief カメラ取得
	Camera& GetCamera(void) { return *camera_; }

	/// @brief 演出取得
	Performance& GetPerformance(void) { return *performance_; }

	const std::unique_ptr<EffectController>& GetEffect(void) { return effect_; };

	int GetMainScreen(void) const { return mainScreen_; }

	float GetTotalTime(void) const { return totalTime_; }

	bool GetIsDebugMode(void)const { return isDebugMode_; }
	void ChangeIsDebugMode(void) { isDebugMode_ = !isDebugMode_; }

	/// @brief 末尾にシーンを格納
	/// @param scene 実行するシーン
	void PushScene(std::unique_ptr<SceneBase> scene);

	/// @brief 実行中のシーンを取り除く
	/// @param  
	void PopScene(void);

	/// @brief 2以上のシーンが積まれてても1つのシーンにリセットする
	/// @param scene リセット後のシーン
	void ResetScene(std::unique_ptr<SceneBase> scene);

	/// @brief 演出中か否か
	bool IsActivePerformance(void)const { return (performTime_ > 0.0f); }
	void SetPerformTime(float time) { performTime_ = time; }

	bool IsPause(void)const { return (scenes_.size() > 1); }


private:

	// 静的インスタンス
	static SceneManager* instance_;

	SCENE_ID sceneId_ = SCENE_ID::NONE;
	SCENE_ID waitSceneId_ = SCENE_ID::NONE;

	bool isDebugMode_ = false;

	std::list<std::unique_ptr<SceneBase>> scenes_;

	std::unique_ptr<UIController> ui_ = nullptr;

	// フェード
	std::unique_ptr<Fader> fader_ = nullptr;

	// 演出管理
	std::unique_ptr<Performance> performance_ = nullptr;

	// カメラ
	std::unique_ptr<Camera> camera_ = nullptr;

	// エフェクト
	std::unique_ptr<EffectController> effect_ = nullptr;


	// シーン遷移中判定
	bool isSceneChanging_ = false;

	// デルタタイム
	std::chrono::system_clock::time_point preTime_;
	float deltaTime_ = 0.0f;

	// ゲーム実行時間
	float totalTime_ = 0.0f;
	
	// メインスクリーン
	int mainScreen_ = -1;

	float performTime_ = 0.0f;


	// デフォルトコンストラクタをprivateにして、
	// 外部から生成できない様にする
	SceneManager(void);

	// デストラクタも同様
	~SceneManager(void) = default;

	/// @brief コピーコンストラクタ対策
	SceneManager(const SceneManager&) = delete;
	SceneManager& operator=(const SceneManager&) = delete;
	SceneManager(SceneManager&&) = delete;
	SceneManager& operator=(SceneManager&&) = delete;

	/// @brief デルタタイムをリセットする
	void ResetDeltaTime(void);

	/// @brief シーン遷移
	void DoChangeScene(SCENE_ID sceneId);

	/// @brief 末尾のシーンを新規シーンに切り替える
	/// @param scene 実行するシーン
	void ChangeScene(std::unique_ptr<SceneBase> scene);

	/// @brief フェード
	void FadeScreen(void);

	void UpdateDeltaTime(void);

	/// @brief 非同期ロード有効処理
	void ActiveAsyncLoad(void);
};
