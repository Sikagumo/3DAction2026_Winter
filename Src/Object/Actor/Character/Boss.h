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
		SLASH_2,
		BREAK_DEFENSE,
		BREAK_RUSH,
		STABBING_STAND,
		STABBING_1,
		RUSH_STABBING,
		RUSH_1,
		RUSH_2,
		MAX,
	};

	enum class PRESET_MODE
	{
		DEFAULT,
		KILLER_DEFENSE,
		KILLER_DODGE
	};

	enum class ANIMATION_TYPE
	{
		NONE = -1, // 無効状態

		STAND_UP,         // 立ち上がり
		IDLE,             // 待機
		WALK,             // 歩行
		DRAWING_SWORD,    // 抜刀
		SHEATHING_SWORD,  // 納刀
		SLASH_SWEEP,      // 薙ぎ払い斬撃
		SLASH_UPWARD,     // 切り上げ斬撃
		SLASH_LEAPSTRIKE, // 跳び斬撃
		SLASH_SLAMDOWN,   // 叩きつけ斬撃
		DEFENSE,          // 守備
		STABBING_STAND,   // その場突き刺し
		STABBING_HOLD,    // 突進突き刺し
		DAMAGE,           // 被ダメージ
		DEFEAT,           // 撃破

		MAX,
	};

	using PRESET_ACTION = std::vector<std::string>;

	static constexpr const char* NAME_HP_BER = "BossHpBar";
	static constexpr const char* NAME_STAMINA_BER = "BossStaminaBar";

	Boss(const std::unique_ptr<Player>& player);
	~Boss(void)override = default;

	void DrawDebug(void)override;

	/// @brief 被ダメージ処理
	void SetDamage(int damageHp, int damageStamina)override;

	float GetStaminaRate(void)const override { return (static_cast<float>(stamina_) / status_.stamina);  }

	void SetActionState(int actionName) { actionStateNum_ = actionName; };

#ifdef _DEBUG
	/// @brief 刀と鞘のローカル位置・角度をImGuiで調整する
	void DrawSwordImGui(void);
#endif


protected:

	/// @brief リソース読み込み処理
	void LoadPost(void)override;

	/// @brief 初期化処理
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

	// 行動プリセット
	const PRESET_ACTION PATTERN_DEFAULT = { "SLASH_SWEEP", "RUSH_1", "STABBING_STAND", "DEFENSE" };
	const PRESET_ACTION PATTERN_KILLER_DODGE = { "SLASH_UPWARD", "RUSH_1", "RUSH_2", };
	const PRESET_ACTION PATTERN_KILLER_DEFENSE = { "SLASH_SWEEP", "SLASH_FEINT", "RUSH_1", "RUSH_2" };

	static constexpr float TIME_ACTION_INTERVAL = 5.0f;

	const std::unordered_map<std::string, StatusBoss::ActionParam>& actionStatus_;

	//ACTION_TYPE nextActionType_;

	static constexpr int PATTERN_MAX = 3;

	// ImGui調整用の刀・鞘ローカル座標と角度(度数法)
	VECTOR swordLocalPos_ = UtilityMath::VECTOR_ZERO;
	VECTOR swordLocalRot_ = UtilityMath::VECTOR_ZERO;
	VECTOR scabbardLocalPos_ = UtilityMath::VECTOR_ZERO;
	VECTOR scabbardLocalRot_ = UtilityMath::VECTOR_ZERO;

	// 更新状態
	int actionStateNum_ = 0;

	int countDamage_ = 0;
	int countPlayerDodge_ = 0;
	int countPlayerDefense_ = 0;


	/// @brief 移動処理
	void ProcessMove(void);

	/// @brief 突き刺し処理
	void ProcessStabbingHold(void);

	void AttackSlash(const std::string& actionName);
	void AttackStabbing(const std::string& actionName);

	/// @brief アニメーション再生
	/// @param animationType アニメーションの種類
	/// @param isLoop ループ再生するか否か
	/// @param playPoint 再生位置(
	/// @param isReStart 再スタートするか否か
	/// @param isReversePlay 逆再生するか否か
	void PlayAnimation(ANIMATION_TYPE animationType, bool isLoop = true, float playPoint = 0.0f, bool isReStart = false, bool isReversePlay = false);

	ANIMATION_TYPE GetAnimationType(void)const;

	void ActiveAction(const std::string& type);

	/// @brief スタン時の処理
	/// @return スタン中か否か
	bool ProcessStan(void);

	void UpdateProcessPerformance(void);
	void UpdateProcessGameActive(void);

	void ChangeActionPattern(PATTERN_STATE patternState);
	PATTERN_STATE GetActionPatternState(void)const;

	const StatusBoss::ActionParam& GetActionParam(const std::string& actionName);

	bool IsActiveStabbing(void)const;

	bool IsCheckMove(void);

	bool IsCheckHpRate(float rate) const { return ((static_cast<float>(hp_) / status_.hp) <= rate); }

	bool IsCheckPlayerDistance(float minDistance, float maxDistance) const { return (diffDistancePlayer_ >= minDistance && diffDistancePlayer_ <= maxDistance); }
 
	bool IsCheckDamageCount(int count, bool isReset);
	bool IsCheckDodgeCount(int count, bool isReset);
	bool IsCheckDefenseCount(int count, bool isReset);
};