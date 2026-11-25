#pragma once
#include "CharaBase.h"
#include "../../Status/StatusEnemy.h"
#include <memory>
class ActionPatternController;
class CharaBase;
class StatsEnemy;
class Player;

class EnemyBase : public CharaBase
{
public:

	EnemyBase(const std::unique_ptr<Player>& player, StatusEnemy::ENEMY_TYPE enemyType);

	virtual ~EnemyBase(void) = default;

	void SetDamage(int damageHp, int damageStamina)override = 0;

	void SetStanTime(float time) { stanTime_ = time; }


protected:

	// スタン時の行動・アニメーションの再生速度倍率
	static constexpr float STAN_MULT = 0.25f;

	// 移動する範囲
	static constexpr float ACTIVE_MOVE_RANGE = 100.0f;

	// モデルスケール
	static constexpr float SWORD_SCALE = 0.85f; // 刀
	static constexpr float SCABBARD_SCALE = 0.85f; // 鞘

	// プレイヤー
	const std::unique_ptr<Player>& player_;

	// 敵ステータス
	const StatusEnemy::EnemyParam& status_;

	// 行動パターン
	std::unique_ptr<ActionPatternController> actionPattern_ = nullptr;

	int curActionNum_ = -1;

	// 行動時間
	float actionTime_ = 0.0f;

	// 移動するか否か
	bool isMove_ = false;

	// スタン
	float stanTime_ = 0.0f;
	bool isStan_ = false;

	virtual void InitLoadPost(void)override = 0;
	virtual void InitAnimationPost(void)override = 0;
	virtual void InitActionPost(void)override = 0;

	virtual void UpdateProcess(void)override final;
	virtual void UpdateProcessPost(void) = 0;

	virtual void DrawLate(void)override;

	void SearchField(void);

	/// @brief プレイヤーの方向を追尾
	void LookPlayerPos(void);

	/// @brief スタンが有効か否か
	virtual bool IsStanActive(void) = 0;
};