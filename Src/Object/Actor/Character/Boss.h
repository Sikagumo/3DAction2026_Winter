#pragma once
#include "EnemyBase.h"
#include "../../Status/StatusBoss.h"
#include <unordered_map>
#include <memory>
#include <vector>
class EnemyBase;
class StatusBoss;
class Player;

class Boss : public EnemyBase
{
public:

	enum class PATTERN_STATE
	{
		NONE = -1, //
		SLASH_1,
		MAX,
	};

	enum class ANIMATION_TYPE
	{
		NONE = -1, // 無効状態

		STAND_UP,     // 立ち上がり
		IDLE,         // 待機
		WALK,         // 歩行
		ATTACK_LIGHT, // 弱攻撃
		ATTACK_HEAVY, // 強攻撃
		DEFENSE,      // 守備
		DAMAGE,       // 被ダメージ
		DEFEAT,       // 撃破

		MAX,
	};


	Boss(const std::unique_ptr<Player>& player);
	~Boss(void)override = default;

	void DrawDebug(void)override;

	/// @brief 被ダメージ処理
	void SetDamage(int damageHp, int damageStamina)override;

	void SetActionState(int actionNum) { actionStateNum_ = actionNum; };


protected:

	/// @brief 初期化処理
	void InitLoadPost(void)override;
	void InitTransform(void)override;
	void InitCollider(void)override;
	void InitAnimationPost(void)override;
	void InitActionPost(void)override;
	void InitPost(void)override;

	/// @brief 更新処理
	void UpdateProcessPost(void)override;

	void CollisionReserve(void)override;

	void DrawPre(void)override;

	void UpdateSwordParam(void)override;

	/// @brief スタンが有効か否か
	bool IsStanActive(void)override;


private:

	// 行動の種類
	using ACTION_TYPE = StatusBoss::ACTION_TYPE;

	static constexpr float TIME_ACTION_INTERVAL = 5.0f;

	const std::unordered_map<StatusBoss::ACTION_TYPE, StatusBoss::ActionParam>& actionStatus_;

	//ACTION_TYPE nextActionType_;

	static constexpr int PATTERN_MAX = 3;

	// 更新状態
	int actionStateNum_ = 0;

	// 操作
	void ProcessMove(void);

	void AttackLight(void);
	void AttackHeavy(void);

	/// @brief アニメーション再生
	/// @param animationType アニメーションの種類
	/// @param isLoop ループ再生するか否か
	/// @param playPoint 再生位置(
	/// @param isReStart 再スタートするか否か
	/// @param isReversePlay 逆再生するか否か
	void PlayAnimation(ANIMATION_TYPE animationType, bool isLoop = true, float playPoint = 0.0f, bool isReStart = false, bool isReversePlay = false);

	ANIMATION_TYPE GetAnimationType(void)const;

	void ActiveAction(ACTION_TYPE type);

	ACTION_TYPE GetActionType(void)const;

	/// @brief スタン時の処理
	/// @return スタン中か否か
	bool ProcessStan(void);

	void UpdateProcessPerformance(void);
	void UpdateProcessGameActive(void);

	void ChangeActionPattern(PATTERN_STATE patternState);
	PATTERN_STATE GetActionPattern(void)const;
};