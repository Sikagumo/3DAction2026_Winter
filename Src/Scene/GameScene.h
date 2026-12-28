#pragma once
#include "SceneBase.h"
#include <memory>
#include <string>
#include <unordered_map>
#include <DxLib.h>
#include <functional>

class Stage;
class SkyDome;
class Player;
class Boss;
class ActorBase;
class PixelMaterial;
class PixelRenderer;
class ActorBase;
//class Shield;
//class PointLightObj;
//class RimPlanet;

class GameScene : public SceneBase
{
public:

	enum class GAME_STATE
	{
		NONE = -1,   // 無効
		PERFORMANCE, // 演出
		GAME_ACTIVE, // ゲーム有効
		GAME_CLEAR,  // クリア
		GAME_OVER,    // ゲームオーバー

		MAX
	};

	/// @brief モデルの種類(描画順)
	enum class OBJECT_TYPE
	{
		STAGE,   // ステージ
		PLAYER,  // プレイヤー
		ENEMY,   // 雑魚敵
		BOSS,    // ボス敵
		SKYDOME, // スカイドーム
	};
 
	GameScene(void);
	~GameScene(void)override;

	void Load(void) override;
	void Initialize(void) override;
	void Update(void) override;
	void Draw(void) override;


private:

	// プレイヤー
	std::unique_ptr<Player> player_ = nullptr;

	// ボス
	std::unique_ptr<Boss> boss_ = nullptr;

	// ステージ
	std::unique_ptr<Stage> stage_ = nullptr;

	std::unordered_map<std::string, std::unique_ptr<ActorBase>> objects_;

	GAME_STATE gameState_ = GAME_STATE::NONE;

	// ゲームオーバー時のガラス破砕ポストエフェクト用
	int postEffectScreen_ = -1;
	int gameOverCaptureScreen_ = -1;
	bool isCapturedGameOver_ = false;
	std::unique_ptr<PixelMaterial> shatterMaterial_ = nullptr;
	std::unique_ptr<PixelRenderer> shatterRenderer_ = nullptr;
	float gameOverShatterTime_ = 0.0f;
	float gameOverSeed_ = 0.0f;

	// ゲームクリア時の和風ポストエフェクト用
	std::unique_ptr<PixelMaterial> gameClearMaterial_ = nullptr;
	std::unique_ptr<PixelRenderer> gameClearRenderer_ = nullptr;
	float gameClearEffectTime_ = 0.0f;

	int performState_ = 0;

	// 影
	int shadowMap_ = -1;


	/// @brief シェーダーを画面に割り当て
	void SetShaderScreen(void);

	void Collision(void);


	void InitShader(void);

	/// @brief 状態別更新処理
	void UpdateStatePerformance(void); // 演出
	void UpdateStateGameActive(void);  // ゲーム実行
	void UpdateStateGameOver(void);   // ゲームオーバー
};
