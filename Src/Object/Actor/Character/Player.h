#pragma once
#include "CharaBase.h"
#include <memory>
#include <string>
#include <unordered_map>
#include "../../Status/StatusPlayer.h"
#include "../../../Renderer/Vertex/SwordAura.h"
#include "../../../Renderer/Vertex/SwordTrailRenderer.h"
#include "../../../Renderer/Vertex/PlayerAfterimage.h"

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
		SHEATHING_SWORD, // 納刀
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

	float GetStaminaRate(void)const override { return (static_cast<float>(stamina_) / status_.stamina); }

	void SetIsControl(bool isControl) { isControl_ = isControl; }
	bool GetIsControl(void)const { return isControl_; }

	bool IsActiveParry(void)const { return (parryTime_ > 0.0f); }

	bool IsActiveDodge(void)const { return (timeInvDodge_ > 0.0f); }

	/// @brief 回避でダメージを受けなかった際に回避無敵中の残像頂点シェーダを有効化する
	void ActivateDodgeAfterimage(void);

	/// @brief シャドウマップ生成パス中フラグ(半透明残像の影落ち防止用)
	void SetIsShadowPass(bool isShadowPass) { isShadowPass_ = isShadowPass; }

	/// @brief 実行中の行動のヒットストップ時間を取得
	float GetCurActionHitStopTime(void);

	void ActiveAutoMove(const VECTOR& dir, bool isCameraRot);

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

	// 行動状態
	ACTION_STATE actionState_ = ACTION_STATE::NONE;

	bool isControl_ = false;

	float parryTime_ = 0.0f;

	// 回復回数
	int recoveryCount_ = 0;

	bool isActiveSword_ = false;

	bool isInputCombo_ = false;

	// 刀の呪いオーラ描画用ヘルパー
	std::unique_ptr<SwordAura> swordAura_ = nullptr;

	// 刀の軌道(剣閃)描画用レンダラ
	std::unique_ptr<SwordTrailRenderer> swordTrail_ = nullptr;
	bool wasSwordActive_ = false;

	// 回避成功時の無敵中プレイヤー残像頂点シェーダ描画用ヘルパー
	std::unique_ptr<PlayerAfterimage> playerAfterimage_ = nullptr;
	bool isShadowPass_ = false;

	// ImGui調整用の刀・鞘ローカル座標と角度(度数法)
	VECTOR swordLocalPos_ = UtilityMath::VECTOR_ZERO;
	VECTOR swordLocalRot_ = UtilityMath::VECTOR_ZERO;
	VECTOR swordSheathLocalPos_ = UtilityMath::VECTOR_ZERO;
	VECTOR swordSheathLocalRot_ = UtilityMath::VECTOR_ZERO;
	VECTOR scabbardLocalPos_ = UtilityMath::VECTOR_ZERO;
	VECTOR scabbardLocalRot_ = UtilityMath::VECTOR_ZERO;

	void InitSwordAura(void);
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

	/// @brief 攻撃中か否か
	bool IsActiveAttack(void)const;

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