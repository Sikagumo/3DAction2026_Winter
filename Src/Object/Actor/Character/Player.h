#pragma once
#include "CharaBase.h"
#include <memory>
#include <string>
#include <unordered_map>
#include "../../Status/StatusPlayer.h"
#include "../../../Renderer/Vertex/ModelMaterial.h"
#include "../../../Renderer/Vertex/ModelRenderer.h"
#include "../../../Renderer/Vertex/SwordTrailRenderer.h"

class Player : public CharaBase
{
public:

	enum class ANIMATION_TYPE
	{
		NONE = -1, // 無効状態

		IDLE,            // 待機
		WALK,            // 歩行
		RUN,             // ダッシュ
		DRAWING_SWORD,   // 抜刀
		SHEATHING_SWORD, // 抜刀
		SLASH_LIGHT_1,   // 弱攻撃１
		SLASH_LIGHT_2,   // 弱攻撃２
		SLASH_LIGHT_3,   // 弱攻撃３
		SLASH_HEAVY,     // 強攻撃
		DEFENSE,         // 守備
		DODGE,           // 回避
		RECOVERY,        // 回復
		DAMAGE,          // 被ダメージ
		DEFEAT,          // 撃破

		MAX,
	};

	enum class ACTION_STATE
	{
		NONE = -1,

		IDLE,    // 待機
		WALK,    // 歩行
		DASH,    // ダッシュ
		ACTION,  // 行動
		DODGE,   // 回避
		DEFENSE, // 防御
		DEFEAT,  // 撃破

		MAX
	};

	enum class PATTERN_STATE
	{
		SLASH_FIRST,
		SLASH_1,
		SLASH_2,
		SLASH_3
	};

	static constexpr const char* NAME_HP_BER = "PlayerHpBar";
	static constexpr const char* NAME_STAMINA_BER = "PlayerStaminaBar";

	Player(void);
	~Player(void)override = default;

	void Draw(void)override;
	void DrawDebug(void)override;

	void ActiveAction(const std::string& action);

	/// @brief 被ダメージ処理
	void SetDamage(int damageHp, int damageStamina)override;

	void SetIsControl(bool isControl) { isControl_ = isControl; }
	bool GetIsControl(void)const { return isControl_; }

	bool IsActiveParry(void)const { return (parryTime_ > 0.0f); }

	bool IsActiveDodge(void)const { return (timeInvDodge_ > 0.0f); }

	void ActiveActionHitStop(void);


protected:

	/// @brief 初期化処理
	void InitLoadPost(void)override;
	void InitTransform(void)override;
	void InitCollider(void)override;
	void InitAnimationPost(void)override;
	void InitActionPost(void)override;
	void InitPost(void)override;

	/// @brief 更新処理
	void UpdateProcess(void)override;

	void DrawPre(void)override;
	void DrawLate(void)override;

	void CollisionReserve(void)override;

	void UpdateSwordParam(void)override;

	/// @brief 回避有効
	void ActionDodge(void)override;


private:

	const StatusPlayer::PlayerParam& status_;
	const std::unordered_map<std::string, StatusPlayer::ActionParam>& actionStatus_;
	static constexpr float TIME_DRAWING_SWORD = 12.5f;

	// 行動更新関数
	std::function<void(void)> updateActionFunc_ = [this](void) {};

	// 行動状態
	ACTION_STATE actionState_ = ACTION_STATE::NONE;

	bool isControl_ = false;

	float parryTime_ = 0.0f;

	// 回復回数
	int recoveryCount_ = 0;

	bool isActiveSword_ = false;

	bool isInputCombo_ = false;

	// 刀の呪いオーラ描画用シェーダマテリアル・レンダラ
	std::unique_ptr<ModelMaterial> swordAuraMaterial_ = nullptr;
	std::unique_ptr<ModelRenderer> swordAuraRenderer_ = nullptr;

	// 刀の軌道(剣閃)描画用レンダラ
	std::unique_ptr<SwordTrailRenderer> swordTrail_ = nullptr;
	bool wasSwordActive_ = false;

	void InitSwordAura(void);
	void DrawSwordAura(void);
	void UpdateSwordTrail(void);


	void InputActions(void);

	// 操作
	void ProcessMove(void);

	/// @brief 守備
	void ProcessDefense(void);
	void ActionDefense(void);

	/// @brief 弱攻撃
	void ActiveAttackLight(void);
	void ActionAttackLight(void);

	/// @brief 強攻撃
	void ActiveAttackHeavy(void);
	void ActionAttackHeavy(void);

	/// @brief 納刀を行う条件
	bool IsActiveSheathingSword(void);

	/// @brief 回復
	void ActionRecovery(void);

	/// @brief アニメーション再生
	/// @param animationType アニメーションの種類
	/// @param isLoop ループ再生するか否か
	/// @param playPoint 再生位置(0.0～1.0)
	/// @param isReStart 再スタートするか否か
	/// @param isReversePlay 逆再生するか否か
	/// @param isBlendAnimation ブレンドアニメーションをするか否か
	void PlayAnimation(ANIMATION_TYPE animationType, bool isLoop, float playPoint = 0.0f, bool isReversePlay = false, bool isReStart = false, bool isBlendAnimation = true);

	ANIMATION_TYPE GetAnimationType(void);

	/// @brief ブレンドアニメーション速度を早めるか否か
	/// @param isBlendActive ブレンドするか否か
	/// @param type アニメーションの種類
	bool IsFastBlendTime(bool isBlendActive, ANIMATION_TYPE type)const;

	const StatusPlayer::ActionParam& GetActionParam(const std::string& actionName);
};