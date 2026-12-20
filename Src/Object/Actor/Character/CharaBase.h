#pragma once
#include "../ActorBase.h"
#include <memory>
#include <functional>

class ActionPatternController;
class ColliderSphere;

class CharaBase : public ActorBase
{
public:

	// 衝突判定種別
	enum class COLLIDER_TYPE
	{
		LINE,
		CAPSULE,
		ATTACK_AREA,     // 攻撃範囲
		ATTACK_AREA_SUB, // 攻撃範囲2
		VIEW_RANGE,  // 索敵範囲
		MAX,
	};

	CharaBase(void);
	virtual ~CharaBase(void) override;

	void Load(void) override;
	void Update(void)override final;

	virtual void SetDamage(int damageHp, int damageStamina) = 0;

	/// @brief 攻撃力取得
	int GetAttackPower(void)const { return curAttackPower_; };

	/// @brief スタミナ減少値取得
	int GetAttackPowerStamina(void)const { return curAttackPowerStamina_; };

	int GetHp(void)const { return hp_; };

	virtual float GetStaminaRate(void)const = 0;

	float GetTimeInv(void)const { return timeInv_; };

	const std::unique_ptr<ActionPatternController>& GetActionPattern(void)const { return actionPattern_; };

	// 攻撃判定無効化
	void ResetColliderAttackArea(void);

	void SetIsAction(bool isActive) { isAction_ = isActive; }


protected:

	// 防御時のダメージカット倍率
	static constexpr float DEFENSE_CUT_DAMAGE = 0.75f;

	// 無効時間
	static constexpr float DAMAGE_INV_TIME = 1.0f;

	// 鞘のフレーム番号(腰)
	static constexpr int FRAME_NUM_SCABBARD = 1;

	// 行動管理クラス
	std::unique_ptr<ActionPatternController> actionPattern_ = nullptr;

	// 行動処理
	std::map<int, std::function<void(void)>> functionActionMap_;
	std::function<void(void)> updateActionFunc_ = [this](void) {};

	// モデル
	Transform sword_;         // 刀
	Transform swordScabbard_; // 刀の鞘

	int hp_ = 0;
	int stamina_ = 0;

	float timeInv_ = 0.0f;
	float timeInvDodge_ = 0.0f;

	float timeMove_ = 0.0f;

	float curSpeed_ = 0.0f;

	int curAttackPower_ = 0;
	int curAttackPowerStamina_ = 0;

	float moveSpeed_ = 0.0f;

	// 移動
	VECTOR moveDir_; // 方向
	VECTOR movePow_; // 移動量

	VECTOR jumpPow_;

	// 回避
	Vector2F dodgePowXZ_; // ベクトル加算量
	float timeDodge_    = 0.0f; // 回避時間
	float timeDodgeMax_ = 0.0f; // 回避最大時間
	float termDodge_    = 0.0f;
	VECTOR dodgeMove_;            // 今フレームの回避移動量

	// 移動前の座標
	VECTOR prevPos_;

	VECTOR effectPos_ = UtilityMath::VECTOR_ZERO;
	float bodyOffsetY_ = 0.0f;
	float angleY_ = 0.0f;

	// ジャンプ判定
	bool isFall_ = false;

	// 抜刀中の現在時間
	float timeDrawingSword_ = 0.0f;

	bool isAction_ = true;

	
	/// @brief 各リソース登録
	virtual void LoadPost(void) = 0;

	/// @brief 初期化処理
	virtual void InitAnimation(void)override final; // アニメーション登録
	virtual void InitAnimationPost(void) = 0;       // 各アニメーション登録
	virtual void InitActionPost(void) {};           // 行動処理登録

	/// @brief 更新処理
	virtual void UpdateProcess(void) = 0;

	/// @brief 描画処理
	virtual void DrawPre(void)override;  // モデルよりも先に描画
	virtual void DrawLate(void)override; // モデルよりも後に描画

	/// @brief 移動無効処理
	void ResetMove(void);

	/// @brief 移動方向に応じた遅延回転
	void DelayRotate(void);

	/// @brief 回避
	void ProcessDodge(void);           // 処理
	virtual void ActionDodge(void) {}; // 実行処理

	void CalcGravityPow(void);

	// 衝突判定
	void Collision(void);
	void CollisionGravity(void);
	void CollisionCapsule(void);
	virtual void CollisionReserve(void) {};

	virtual void UpdateSwordParam(void) {};

	/// @brief 攻撃範囲割り当て
	/// @param radius 範囲
	void SetColliderAttackArea(float radius);

	/// @brief 行動の処理なし
	void ActionNone(void) { updateActionFunc_ = [this](void) {}; }
};