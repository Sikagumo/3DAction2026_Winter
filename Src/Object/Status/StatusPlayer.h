#pragma once
#include <string>
#include <array>
#include <vector>
#include <memory>
#include <unordered_map>
#include "../../Utility/UtilityCommon.h"

class StatusPlayer
{
public:

	// プレイヤー保存データ
	enum class PARAM
	{
		HANDLE_PATH,     // モデルのハンドルパス
		SCALE_MODEL,     // モデルのスケール
		SCALE_SWORD,     // 剣モデルのスケール
		SCALE_SCABBARD,  // 鞘モデルのスケール
		RADIUS,          // 半径
		HP_MAX,          // 最大HP
		STAMINA_MAX,     // 最大スタミナ
		POWER_LIGHT,     // 弱攻撃力
		POWER_HEAVY,     // 強攻撃力
		POWER_STAMINA_LIGHT, // 弱攻撃力
		POWER_STAMINA_HEAVY, // 強攻撃力
		SPEED_INIT,          // 初期移動速度
		SPEED_ACC_TIME,      // 最高速度到達度
		SPEED_WALK,          // 歩行速度
		SPEED_DASH,          // ダッシュ速度
		INVINCIBLE_TIME,     // 無敵時間
		DODGE_TIME_INVINCIBLE, // 回避無敵時間
		DODGE_POWER,           // 回避量
		RECOVERY_COUNT,        // 回復回数
		RECOVERY_RATE,         // 回復率避量

		ANIM_SPEED_IDLE, // 待機アニメーション速度
		ANIM_SPEED_WALK, // 移動アニメーション速度
		ANIM_SPEED_DASH, // ダッシュアニメーション速度

		MAX,
	};

	enum class ACTION_PARAM
	{
		LABEL_NAME = 0, // ラベル名
		NAME,           // 行動名

		TIME_ACTIVE,    // 有効時間
		TIME_INPUT,     // 入力時間
		TIME_END,       // 後隙時間
		TIME_HIT_STOP,  // ヒットストップ時間
		TIME_TIMING_ACTIVE,  // 有効のタイミング
		TIME_TIMING_HIT_STOP,// ヒットストップのタイミング

		ANIMATION_SPEED, // モーションアニメーション速度

		MAX,
	};

	struct PlayerParam
	{
		std::string handlePath = "";

		// モデルスケール
		float scale         = 0.0f; // 胴体
		float scaleSword    = 0.0f; // 刀
		float scaleScabbard = 0.0f; // 鞘

		float radius = 0.0f;

		int hp = 0;

		int stamina = 0;

		// 攻撃力
		int powerLight = 0; // 弱攻撃
		int powerHeavy = 0; // 強攻撃

		// スタミナへの攻撃力
		int powerStaminaLight = 0; // 弱攻撃
		int powerStaminaHeavy = 0; // 強攻撃

		// 移動速度
		float speedInit    = 0.0f; // 初速
		float speedAccTime = 0.0f; // 最高速度到達度
		float speedWalk    = 0.0f; // 歩行速度
		float speedDash    = 0.0f; // ダッシュ速度

		// 無敵時間
		float timeInv = 0.0f;

		// 回避
		float dodgeTimeInv    = 0.0f; // 無敵時間
		float dodgePower      = 0.0f; // 回避量

		// 回復
		int recoveryCount  = 0;    // 有効回数
		float recoveryRate = 0.0f; // 回復率
	};

	struct ActionParam
	{
		// 行動名
		std::string actionName = "";

		// 行動時間
		float timeActive  = 0.0f; // 有効時間
		float timeInput   = 0.0f; // 入力有効時間
		float timeEnd     = 0.0f; // 終了時間(後隙)
		float timeHitStop = 0.0f; // ヒットストップ有効時間

		// 行動有効時間
		float timeTimingActive = 0.0f; // 行動実行時間
		float timeTimingHitStop = 0.0f; // ヒットストップ実行時間

		// アニメーション速度
		float animationSpeed = 0.0f;
	};

	/// @brief アニメーション速度
	struct AnimationSpeed
	{
		float idle = 0.0f;
		float walk = 0.0f;
		float run = 0.0f;
	};

	StatusPlayer(void);

	~StatusPlayer(void) = default;

	void LoadStatusParam(const std::array<std::string, static_cast<int>(PARAM::MAX)>& loadString)
	{
		playerParam_.handlePath = loadString[static_cast<int>(PARAM::HANDLE_PATH)];

		UtilityCommon::ChangeString(loadString[static_cast<int>(PARAM::SCALE_MODEL)], playerParam_.scale, 0.0f);
		UtilityCommon::ChangeString(loadString[static_cast<int>(PARAM::SCALE_SWORD)], playerParam_.scaleSword, 0.0f);
		UtilityCommon::ChangeString(loadString[static_cast<int>(PARAM::SCALE_SCABBARD)], playerParam_.scaleScabbard, 0.0f);
		UtilityCommon::ChangeString(loadString[static_cast<int>(PARAM::RADIUS)], playerParam_.radius, 0.0f);
		UtilityCommon::ChangeString(loadString[static_cast<int>(PARAM::HP_MAX)], playerParam_.hp, 0);
		UtilityCommon::ChangeString(loadString[static_cast<int>(PARAM::STAMINA_MAX)], playerParam_.stamina, 0);
		UtilityCommon::ChangeString(loadString[static_cast<int>(PARAM::POWER_LIGHT)], playerParam_.powerLight, 0);
		UtilityCommon::ChangeString(loadString[static_cast<int>(PARAM::POWER_HEAVY)], playerParam_.powerHeavy, 0);
		UtilityCommon::ChangeString(loadString[static_cast<int>(PARAM::POWER_STAMINA_LIGHT)], playerParam_.powerStaminaLight, 0);
		UtilityCommon::ChangeString(loadString[static_cast<int>(PARAM::POWER_STAMINA_HEAVY)], playerParam_.powerStaminaHeavy, 0);
		UtilityCommon::ChangeString(loadString[static_cast<int>(PARAM::SPEED_INIT)], playerParam_.speedInit, 0.0f);
		UtilityCommon::ChangeString(loadString[static_cast<int>(PARAM::SPEED_ACC_TIME)], playerParam_.speedAccTime, 0.0f);
		UtilityCommon::ChangeString(loadString[static_cast<int>(PARAM::SPEED_WALK)], playerParam_.speedWalk, 0.0f);
		UtilityCommon::ChangeString(loadString[static_cast<int>(PARAM::SPEED_DASH)], playerParam_.speedDash, 0.0f);
		UtilityCommon::ChangeString(loadString[static_cast<int>(PARAM::INVINCIBLE_TIME)], playerParam_.timeInv, 0.0f);
		UtilityCommon::ChangeString(loadString[static_cast<int>(PARAM::DODGE_TIME_INVINCIBLE)], playerParam_.dodgeTimeInv, 0.0f);
		UtilityCommon::ChangeString(loadString[static_cast<int>(PARAM::DODGE_POWER)], playerParam_.dodgePower, 0.0f);
		UtilityCommon::ChangeString(loadString[static_cast<int>(PARAM::RECOVERY_COUNT)], playerParam_.recoveryCount, 0);
		UtilityCommon::ChangeString(loadString[static_cast<int>(PARAM::RECOVERY_RATE)], playerParam_.recoveryRate, 0.0f);

		UtilityCommon::ChangeString(loadString[static_cast<int>(PARAM::ANIM_SPEED_IDLE)], animationSpeed_.idle, 0.0f);
		UtilityCommon::ChangeString(loadString[static_cast<int>(PARAM::ANIM_SPEED_WALK)], animationSpeed_.walk, 0.0f);
		UtilityCommon::ChangeString(loadString[static_cast<int>(PARAM::ANIM_SPEED_DASH)], animationSpeed_.run, 0.0f);
	}

	void LoadActionParam(const std::array<std::string, static_cast<int>(ACTION_PARAM::MAX)>& loadString)
	{
		ActionParam action = ActionParam();
		action.actionName = loadString[static_cast<int>(ACTION_PARAM::NAME)];
		UtilityCommon::ChangeString(loadString[static_cast<int>(ACTION_PARAM::TIME_ACTIVE)], action.timeActive, 0.0f);
		UtilityCommon::ChangeString(loadString[static_cast<int>(ACTION_PARAM::TIME_INPUT)], action.timeInput, 0.0f);
		UtilityCommon::ChangeString(loadString[static_cast<int>(ACTION_PARAM::TIME_END)], action.timeEnd, 0.0f);
		UtilityCommon::ChangeString(loadString[static_cast<int>(ACTION_PARAM::TIME_HIT_STOP)], action.timeHitStop, 0.0f);
		UtilityCommon::ChangeString(loadString[static_cast<int>(ACTION_PARAM::TIME_TIMING_ACTIVE)], action.timeTimingActive, 0.0f);
		UtilityCommon::ChangeString(loadString[static_cast<int>(ACTION_PARAM::TIME_TIMING_HIT_STOP)], action.timeTimingHitStop, 0.0f);
		UtilityCommon::ChangeString(loadString[static_cast<int>(ACTION_PARAM::ANIMATION_SPEED)], action.animationSpeed, 0.0f);

		action_.emplace(action.actionName, action);
	}

	/// @brief プレイヤーパラメータ割り当て
	void SetPlayerParam(const PlayerParam& param) { playerParam_ = param; }

	void SetAnimationSpeed(const AnimationSpeed& animationSpeed) { animationSpeed_ = animationSpeed; }

	/// @brief 行動パラメータ割り当て
	void SetActionParam(const std::string& type, const ActionParam& param) { action_[type] = param; }

	/// @brief プレイヤーパラメータ取得
	const PlayerParam& GetPlayerParam(void) { return playerParam_; }

	const std::unordered_map<std::string, ActionParam>& GetPlayerAction(void) { return action_; }

	/// @brief アニメーション速度取得
	const AnimationSpeed& GetAnimationSpeed(void) { return animationSpeed_; };


private:
	
	PlayerParam playerParam_;

	AnimationSpeed animationSpeed_;

	// モーションパラメータ
	std::unordered_map<std::string, ActionParam> action_;
};