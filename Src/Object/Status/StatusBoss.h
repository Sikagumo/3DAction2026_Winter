#pragma once
#include <string>
#include <array>
#include <unordered_map>
#include "../../Utility/UtilityCommon.h"
#include "StatusEnemy.h"


class StatusBoss : public StatusEnemy
{
public:

	enum class ANIM_TYPE
	{
		IDLE,
		ATTACK,
		WALK,
		HIT_1,
		HIT_2,
		DEATH,

		MAX,
	};

	enum class ACTION_PARAM
	{
		LABEL_NAME = 0, // ラベル名
		NAME,           // モーション名

		TIME_ACTIVE,    // 有効時間
		TIME_END,       // 後隙時間
		TIME_TIMING_ACTIVE,  // 有効のタイミング

		ANIMATION_SPEED,      // モーションアニメーション速度
		ATTACK_RADIUS,        // 攻撃範囲
		ATTACK_POWER,         // 行動別攻撃力 
		ATTACK_POWER_STAMINA, // 行動別スタミナへの攻撃力 

		MAX,
	};

	struct ActionParam
	{
		std::string actionName = "";

		float timeActive = 0.0f;

		float timeEnd = 0.0f;

		float timeTimingActive = 0.0f;

		float animationSpeed = 0.0f;

		float attackRadius = 0.0f;

		// 攻撃力
		int attackPower = 0;

		// スタミナへの攻撃力
		int attackStaminaPower = 0;
	};


	StatusBoss(void);
	~StatusBoss(void)override = default;

	void LoadActionParam(const std::array<std::string, static_cast<int>(ACTION_PARAM::MAX)>& loadString)
	{
		ActionParam action = ActionParam();

		action.actionName = loadString[static_cast<int>(ACTION_PARAM::NAME)];
		UtilityCommon::ChangeString(loadString[static_cast<int>(ACTION_PARAM::TIME_ACTIVE)], action.timeActive, 0.0f);
		UtilityCommon::ChangeString(loadString[static_cast<int>(ACTION_PARAM::TIME_END)], action.timeEnd, 0.0f);
		UtilityCommon::ChangeString(loadString[static_cast<int>(ACTION_PARAM::TIME_TIMING_ACTIVE)], action.timeTimingActive, 0.0f);
		UtilityCommon::ChangeString(loadString[static_cast<int>(ACTION_PARAM::ANIMATION_SPEED)], action.animationSpeed, 0.0f);
		UtilityCommon::ChangeString(loadString[static_cast<int>(ACTION_PARAM::ATTACK_RADIUS)], action.attackRadius, 0.0f);
		UtilityCommon::ChangeString(loadString[static_cast<int>(ACTION_PARAM::ATTACK_POWER)], action.attackPower, 0);
		UtilityCommon::ChangeString(loadString[static_cast<int>(ACTION_PARAM::ATTACK_POWER_STAMINA)], action.attackStaminaPower, 0);
		action_.emplace(action.actionName, action);
	}
	
	const std::unordered_map<std::string, ActionParam>& GetBossAction(void) { return action_; }

	/// @brief 行動パラメータ割り当て
	void SetActionParam(std::string type, const ActionParam& param) { action_[type] = param; }


private:

	// モーションパラメータ
	std::unordered_map<std::string, ActionParam> action_;
};