#include "../../../Application.h"
#include "../../../Manager/ResourceManager.h"
#include "../../../Manager/SoundManager.h"
#include "../../../Utility/UtilityMath.h"
#include "../../../Utility/UtilityCommon.h"
#include "../../../Utility/ModelFrameUtility.h"
#include "../../../Utility/MatrixUtility.h"
#include "../../Common/AnimationController.h"
#include "../../Action/ActionPatternController.h"
#include "../../Action/ActionController.h"
#include "../../Collider/ColliderLine.h"
#include "../../Collider/ColliderSphere.h"
#include "../../Collider/ColliderCapsule.h"
#include "../../../Manager/InputManager.h"
#include "../../../Manager/SceneManager.h"
#include "../../../Common/Performance.h"
#include "../../../Camera/Camera.h"
#include "../../../Manager/StatusManager.h"
#include "../../../UI/UIBase.h"
#include "../../../UI/UIBer.h"
#include <array>
#include <cassert>
#include <unordered_map>
#include <functional>
#include "Player.h"

namespace
{
	constexpr const char* NAME_ATTACK_LIGHT_1 = "SlashLight1";
	constexpr const char* NAME_ATTACK_LIGHT_2 = "SlashLight2";
	constexpr const char* NAME_ATTACK_LIGHT_3 = "SlashLight3";
	constexpr const char* NAME_ATTACK_HEAVY = "SlashHeavy";
	constexpr const char* NAME_PARRY_ACTIVE = "ParryActive";
	constexpr const char* NAME_DODGE = "Dodge";
	constexpr const char* NAME_DRAWING_SWORD = "DrawingSword";
	constexpr const char* NAME_SHEATHING_SWORD = "SheathingSword";
	constexpr const char* NAME_DAMAGE = "Damage";
	constexpr const char* NAME_RECOVERY = "Recovery";
	constexpr const char* NAME_DEFEAT = "Defeat";

	constexpr VECTOR LOCAL_ROT = { 0.0f, 180.0f, 0.0f };
	constexpr VECTOR START_POS = { 0.0f, 0.0f, 0.0f };
	const float ATTACK_RADIUS = 18.5f;

	// ローカル位置
	static constexpr VECTOR LOCAL_POS_SWORD    = { 0.0f, 0.0f, 0.0f };
	static constexpr VECTOR LOCAL_POS_SCABBARD = { 0.0f, 0.0f, -15.0f };

	// ローカル角度
	static constexpr VECTOR LOCAL_ROT_SWORD = { 0.0f, 0.0f, 0.0f };
	static constexpr VECTOR LOCAL_ROT_SWORD_ACTIVE = { 5.0f, 0.0f, -90.0f };
	static constexpr VECTOR LOCAL_ROT_SCABBARD = { 180.0f, 180.0f, -45.0f };

	// HPバー
	constexpr Vector2 HP_POS = { 225, Application::SCREEN_SIZE_Y - 75 };
	constexpr float HP_SCALE = 0.15f;
	constexpr float HP_RATE_LEFT = 0.1f;
	constexpr float HP_RATE_RIGHT = 0.8f;

	// 剣の位置のフレーム
	constexpr int FRAME_NUM_SWORD = 20;

	// 衝突判定用線分開始
	constexpr VECTOR COL_LINE_START_LOCAL_POS = { 0.0f, 80.0f, 0.0f };

	// 衝突判定用線分終了
	constexpr VECTOR COL_LINE_END_LOCAL_POS = { -10.0f, -10.0f, 0.0f };

	// 衝突判定用カプセル上部球体
	constexpr VECTOR COL_CAPSULE_TOP_LOCAL_POS = { 0.0f, 75.0f, 0.0f };

	// 衝突判定用カプセル下部球体
	constexpr VECTOR COL_CAPSULE_DOWN_LOCAL_POS = { 0.0f, 50.0f, 0.0f };

	// 攻撃位置ローカル座標
	constexpr VECTOR COL_ATTACK_AREA_LOCAL_POS = { 0.0f, 77.5f, 0.0f };


	// 衝突判定用カプセル球体半径
	constexpr float COL_CAPSULE_RADIUS = 20.0f;

	constexpr float PARRY_TIME = 0.35f;

	constexpr float DRAWING_ANIMATION_POINT = 0.5f;

	// 刀モデル(Sword.mv1)のローカル空間における軌道開始点(鍔付近)と終了点(切っ先)
	constexpr VECTOR SWORD_TRAIL_LOCAL_ROOT = { 0.0f, 0.0f, -0.02f };
	constexpr VECTOR SWORD_TRAIL_LOCAL_TIP  = { 0.0f, 0.0f, -0.365f };

	// 刀の呪いオーラ描画レイヤー設定
	struct SwordAuraLayerParam
	{
		int blendMode;
		float shellExpand;
		float waveAmp;
		float waveFreq;
		float waveSpeed;
		float risePow;
		float tipBoost;
		float twistAmp;
		FLOAT4 coreColor;
		FLOAT4 darkColor;
		FLOAT4 auraParam;
	};

	constexpr std::array<SwordAuraLayerParam, 3> SWORD_AURA_LAYERS = { {
		// 0: 外層・漆黒の瘴気(背景を暗く浸食し千切れ飛ぶ黒い怨念)
		{
			.blendMode   = DX_BLENDMODE_ALPHA,
			.shellExpand = 0.0105f,
			.waveAmp     = 0.0185f,
			.waveFreq    = 28.0f,
			.waveSpeed   = 2.8f,
			.risePow     = 0.0220f,
			.tipBoost    = 0.70f,
			.twistAmp    = 0.0065f,
			.coreColor   = { 0.50f, 0.015f, 0.025f, 0.86f },
			.darkColor   = { 0.012f, 0.001f, 0.004f, 1.80f },
			.auraParam   = { 4.8f, 0.50f, 0.24f, 0.0f },
		},
		// 1: 中層・赤黒い呪いの炎(漆黒の谷と深紅の尾根が激しく蠢く主オーラ)
		{
			.blendMode   = DX_BLENDMODE_ALPHA,
			.shellExpand = 0.0055f,
			.waveAmp     = 0.0135f,
			.waveFreq    = 36.0f,
			.waveSpeed   = 3.8f,
			.risePow     = 0.0140f,
			.tipBoost    = 0.60f,
			.twistAmp    = 0.0045f,
			.coreColor   = { 0.96f, 0.030f, 0.050f, 0.90f },
			.darkColor   = { 0.018f, 0.002f, 0.006f, 1.45f },
			.auraParam   = { 6.2f, 0.75f, 0.26f, 1.0f },
		},
		// 2: 内層・灼熱する呪血の核(刀身際で赤く迸る呪紋の閃光)
		{
			.blendMode   = DX_BLENDMODE_ADD,
			.shellExpand = 0.0022f,
			.waveAmp     = 0.0080f,
			.waveFreq    = 46.0f,
			.waveSpeed   = 5.0f,
			.risePow     = 0.0075f,
			.tipBoost    = 0.50f,
			.twistAmp    = 0.0025f,
			.coreColor   = { 1.00f, 0.075f, 0.055f, 0.95f },
			.darkColor   = { 0.00f, 0.000f, 0.000f, 1.25f },
			.auraParam   = { 7.8f, 1.05f, 0.28f, 2.0f },
		},
	} };


	/// @brief CSV由来のパラメータを行動コントローラに変換
	ActionController::ActionParam ToControllerParam(
		const std::unordered_map<std::string, StatusPlayer::ActionParam>& map,
		std::string type)
	{
		const auto it = map.find(type);
		if (it == map.end())
		{
#ifdef _DEBUG
			assert((it == map.end()) + "\n行動が見つかりませんでした。；；\n");
#endif
			return ActionController::ActionParam{};	// 全て0のフォールバック
		}

		const StatusPlayer::ActionParam& status = it->second;
	
		return ActionController::ActionParam{
			.timeActive = status
			.timeActive,
			.timeActionTiming = status.timeTimingActive,
			.timeEnd = status.timeEnd,
			.timeStop = status.timeHitStop,
			.timeStopTiming = status.timeTimingHitStop,
			.timeInput = status.timeInput,
		};
	}
};

Player::Player(void)
	: CharaBase::CharaBase()
	, status_(StatusManager::GetInstance().GetPlayerStatus().GetPlayerParam())
	, actionStatus_(StatusManager::GetInstance().GetPlayerStatus().GetPlayerAction())
{
}

void Player::ActiveActionHitStop(void)
{
	float time = GetActionParam(actionPattern_->GetAction()->GetCurActionName()).timeHitStop;
	SceneManager::GetInstance().GetPerformance().StartHitStop(time);
}

void Player::InitLoadPost(void)
{
	transform_.SetModel(ResourceManager::GetInstance().LoadModelDuplicate(ResourceManager::SRC::MODEL_PLAYER));
	sword_.SetModel(ResourceManager::GetInstance().LoadModelDuplicate(ResourceManager::SRC::MODEL_PLAYER_SWORD));
	swordScabbard_.SetModel(ResourceManager::GetInstance().LoadModelDuplicate(ResourceManager::SRC::MODEL_PLAYER_SCABBARD));
	
	// HPバー
	SceneManager::GetInstance().GetUIController().
		AddBer(NAME_HP_BER, ResourceManager::GetInstance().LoadHandleIdsOnce(ResourceManager::SRC::IMAGES_HP, 1)
			, HP_POS, HP_SCALE
			, ResourceManager::GetInstance().LoadHandleIdsOnce(ResourceManager::SRC::IMAGES_HP, 0)
			, true, HP_RATE_LEFT, HP_RATE_RIGHT);

	// スタミナバー
	SceneManager::GetInstance().GetUIController().
		AddBer(NAME_STAMINA_BER, ResourceManager::GetInstance().LoadHandleIdsOnce(ResourceManager::SRC::IMAGES_HP, 2)
			, HP_POS, HP_SCALE
			, -1, false, HP_RATE_LEFT, HP_RATE_RIGHT);
}

void Player::InitTransform(void)
{
	transform_.InitTransform(status_.scale
		, Quaternion::Identity()
		, Quaternion::Euler(UtilityMath::Deg2Rad(LOCAL_ROT))
		, START_POS);

	// 鞘
	VECTOR posScabbard = MV1GetFramePosition(transform_.modelId, FRAME_NUM_SCABBARD);
	swordScabbard_.InitTransform(status_.scaleScabbard, Quaternion::Identity(), Quaternion::Identity());

	// 刀
	VECTOR posSword = MV1GetFramePosition(swordScabbard_.modelId, 0);
	sword_.InitTransform(status_.scaleSword
		, Quaternion::Identity()
		, Quaternion::Euler(UtilityMath::Deg2Rad(LOCAL_ROT_SWORD))
		, posSword, LOCAL_POS_SWORD);

	UpdateSwordParam();
}

void Player::UpdateSwordParam(void)
{
	VECTOR scl = UtilityMath::VECTOR_ZERO;

	// 鞘を本体に追従
	ModelFrameUtility::GetFrameWorldMatrix(transform_.modelId, FRAME_NUM_SCABBARD
		, scl, swordScabbard_.matRot, swordScabbard_.pos);
	ModelFrameUtility::SetFrameWorldMatrix(
		transform_, FRAME_NUM_SCABBARD, swordScabbard_, LOCAL_POS_SCABBARD, UtilityMath::Deg2Rad(LOCAL_ROT_SCABBARD));
	swordScabbard_.quaRot = Quaternion::GetRotation(swordScabbard_.matRot);
	swordScabbard_.Update();
	
	if (isActiveSword_)
	{
		// 刀を本体追従
		ModelFrameUtility::GetFrameWorldMatrix(transform_.modelId, FRAME_NUM_SWORD, scl, sword_.matRot, sword_.pos);
		ModelFrameUtility::SetFrameWorldMatrix(
			transform_, FRAME_NUM_SWORD, sword_, LOCAL_POS_SWORD, UtilityMath::Deg2Rad(LOCAL_ROT_SWORD_ACTIVE));

		// 本体の向き + 手の回転を変換して反映する
		sword_.quaRot = Quaternion::GetRotation(sword_.matRot);
	}
	else
	{
		// 刀を鞘に追従
		ModelFrameUtility::GetFrameWorldMatrix(swordScabbard_.modelId, 0, scl, sword_.matRot, sword_.pos);
		ModelFrameUtility::SetFrameWorldMatrix(
			swordScabbard_, 0, sword_, UtilityMath::VECTOR_ZERO, UtilityMath::Deg2Rad(LOCAL_ROT_SWORD));

		// 本体の向き + 手の回転を変換して反映する
		sword_.quaRot = Quaternion::GetRotation(swordScabbard_.matRot);
	}
	sword_.Update();

	// 刀の軌道
	UpdateSwordTrail();
}

void Player::UpdateSwordTrail(void)
{
	if (sword_.modelId == -1 || !swordTrail_) { return; }

	const MATRIX swordMat = MV1GetFrameLocalWorldMatrix(sword_.modelId, 0);
	const VECTOR rootPos = VTransform(SWORD_TRAIL_LOCAL_ROOT, swordMat);
	const VECTOR tipPos  = VTransform(SWORD_TRAIL_LOCAL_TIP, swordMat);

	if (timeDrawingSword_ <= 0.0f)
	{
		swordTrail_->Reset(rootPos, tipPos);
		wasSwordActive_ = false;
		return;
	}

	if (!wasSwordActive_)
	{
		swordTrail_->Reset(rootPos, tipPos);
		wasSwordActive_ = true;
	}

	const ANIMATION_TYPE animType = GetAnimationType();
	const bool isSlashing = (
		animType == ANIMATION_TYPE::DRAWING_SWORD ||
		animType == ANIMATION_TYPE::SLASH_LIGHT_1 ||
		animType == ANIMATION_TYPE::SLASH_LIGHT_2 ||
		animType == ANIMATION_TYPE::SLASH_LIGHT_3 ||
		animType == ANIMATION_TYPE::SLASH_HEAVY);

	swordTrail_->Update(rootPos, tipPos, isSlashing, SceneManager::GetInstance().GetDeltaTime());
}

void Player::InitCollider(void)
{
	// 主に地面との衝突で仕様する線分コライダ
	ColliderLine* colLine
		= new ColliderLine(ColliderBase::TAG::PLAYER, &transform_
			, COL_LINE_START_LOCAL_POS, COL_LINE_END_LOCAL_POS);

	// 主に壁や木などの衝突で仕様するカプセルコライダ
	ColliderCapsule* colCapsule
		= new ColliderCapsule(ColliderBase::TAG::PLAYER, &transform_
			, COL_CAPSULE_TOP_LOCAL_POS, COL_CAPSULE_DOWN_LOCAL_POS
			, status_.radius);

	// 攻撃範囲コライダ
	ColliderCapsule* colArea
		= new ColliderCapsule(ColliderBase::TAG::PLAYER, &sword_
			, UtilityMath::VECTOR_ZERO, COL_ATTACK_AREA_LOCAL_POS, 0.0f);

	// 当たり判定リストに格納
	ownColliders_.emplace(static_cast<int>(COLLIDER_TYPE::CAPSULE), colCapsule);
	ownColliders_.emplace(static_cast<int>(COLLIDER_TYPE::LINE), colLine);
	ownColliders_.emplace(static_cast<int>(COLLIDER_TYPE::ATTACK_AREA), colArea);
}

void Player::InitAnimationPost(void)
{
	auto& animationSpeed = StatusManager::GetInstance().GetPlayerStatus().GetAnimationSpeed();

	constexpr VECTOR ANIMATION_LOCAL_POS = { 0.0f, 50.0f, 0.0f};

	auto& animation = actionPattern_->GetAnimation();
	// 待機アニメーション
	animation->AddInternal(static_cast<int>(ANIMATION_TYPE::IDLE)
		, animationSpeed.idle);

	// 歩行アニメーション
	animation->AddInternal(static_cast<int>(ANIMATION_TYPE::WALK)
		, ANIMATION_LOCAL_POS, animationSpeed.walk);

	// ダッシュアニメーション
	animation->AddInternal(static_cast<int>(ANIMATION_TYPE::RUN)
		, ANIMATION_LOCAL_POS, animationSpeed.run);

	// 抜刀
	animation->AddInternal(static_cast<int>(ANIMATION_TYPE::DRAWING_SWORD)
		, GetActionParam(NAME_DRAWING_SWORD).animationSpeed);

	// 納刀
	animation->AddInternal(static_cast<int>(ANIMATION_TYPE::SHEATHING_SWORD)
		, GetActionParam(NAME_SHEATHING_SWORD).animationSpeed);

	// 弱攻撃１
	animation->AddInternal(static_cast<int>(ANIMATION_TYPE::SLASH_LIGHT_1)
		, GetActionParam(NAME_ATTACK_LIGHT_1).animationSpeed);

	// 弱攻撃２
	animation->AddInternal(static_cast<int>(ANIMATION_TYPE::SLASH_LIGHT_2)
		, GetActionParam(NAME_ATTACK_LIGHT_2).animationSpeed);

	// 弱攻撃３
	animation->AddInternal(static_cast<int>(ANIMATION_TYPE::SLASH_LIGHT_3)
		, GetActionParam(NAME_ATTACK_LIGHT_3).animationSpeed);

	// 強攻撃
	animation->AddInternal(static_cast<int>(ANIMATION_TYPE::SLASH_HEAVY)
		, GetActionParam(NAME_ATTACK_HEAVY).animationSpeed);

	// 防御
	animation->AddInternal(static_cast<int>(ANIMATION_TYPE::DEFENSE)
		, GetActionParam(NAME_PARRY_ACTIVE).animationSpeed);

	// 回避
	animation->AddInternal(static_cast<int>(ANIMATION_TYPE::DODGE)
		, GetActionParam(NAME_DODGE).animationSpeed);

	// 回復
	animation->AddInternal(static_cast<int>(ANIMATION_TYPE::DODGE)
		, GetActionParam(NAME_DODGE).animationSpeed);

	// 被ダメージアニメーション
	animation->AddInternal(static_cast<int>(ANIMATION_TYPE::DAMAGE)
		, GetActionParam(NAME_DAMAGE).animationSpeed);

	// 撃破アニメーション
	animation->AddInternal(static_cast<int>(ANIMATION_TYPE::DEFEAT)
		, GetActionParam(NAME_DEFEAT).animationSpeed);

	PlayAnimation(ANIMATION_TYPE::IDLE, true);
}

void Player::InitActionPost(void)
{
	const auto& actionMap = StatusManager::GetInstance().GetPlayerStatus().GetPlayerAction();

	auto& action = actionPattern_->GetAction();

	// 納刀
	action->SetAction(NAME_SHEATHING_SWORD
		, ToControllerParam(actionMap, NAME_SHEATHING_SWORD)
		, MakeActionCommand([this](void)
			{
				isActiveSword_ = false;
				ActionNone();
			}));

	// 防御
	action->SetAction(NAME_PARRY_ACTIVE
		, ToControllerParam(actionMap, NAME_PARRY_ACTIVE)
		, MakeActionCommand([this]() { ActionNone(); }));

	// 弱攻撃
	action->SetAction(NAME_DRAWING_SWORD
		, ToControllerParam(actionMap, NAME_DRAWING_SWORD)
		, MakeActionCommand([this]() { ActionAttackLight(); })
	);
	action->SetAction(NAME_ATTACK_LIGHT_1
		, ToControllerParam(actionMap, NAME_ATTACK_LIGHT_1)
		, MakeActionCommand([this]() { ActionAttackLight(); })
	);
	action->SetAction(NAME_ATTACK_LIGHT_2
		, ToControllerParam(actionMap, NAME_ATTACK_LIGHT_2)
		, MakeActionCommand([this]() { ActionAttackLight(); })
	);
	action->SetAction(NAME_ATTACK_LIGHT_3
		, ToControllerParam(actionMap, NAME_ATTACK_LIGHT_3)
		, MakeActionCommand([this]() { ActionAttackLight(); })
	);

	// 強攻撃
	action->SetAction(NAME_ATTACK_HEAVY
		, ToControllerParam(actionMap, NAME_ATTACK_HEAVY)
		, MakeActionCommand([this]() { ActionAttackHeavy(); })
	);

	// 被ダメージ
	action->SetAction(NAME_DAMAGE
		, ToControllerParam(actionMap, NAME_DAMAGE)
		, MakeActionCommand([this]() { ActionNone(); })
	);

	// 回避
	action->SetAction(NAME_DODGE
		, ToControllerParam(actionMap, NAME_DODGE)
		, MakeActionCommand([this]() { ActionDodge(); })
	);

	// 回復
	action->SetAction(NAME_RECOVERY
		, ToControllerParam(actionMap, NAME_RECOVERY)
		, MakeActionCommand([this]() { ActionRecovery(); })
	);

	// 撃破
	action->SetAction(NAME_DEFEAT
		, ToControllerParam(actionMap, NAME_DEFEAT)
		, MakeActionCommand([this]() { ActionNone(); })
	);
	auto slashFirst = ActionPatternController::CreateActionPatternParam(NAME_DRAWING_SWORD, static_cast<int>(ANIMATION_TYPE::DRAWING_SWORD)
		, 0.0f, action->GetActionAllTime(NAME_DRAWING_SWORD), true);

	auto slash1 = ActionPatternController::CreateActionPatternParam(NAME_ATTACK_LIGHT_1, static_cast<int>(ANIMATION_TYPE::SLASH_LIGHT_1)
		, 0.0f, action->GetActionAllTime(NAME_ATTACK_LIGHT_1), true);

	auto slash2 = ActionPatternController::CreateActionPatternParam(NAME_ATTACK_LIGHT_2, static_cast<int>(ANIMATION_TYPE::SLASH_LIGHT_2)
		, 0.0f, action->GetActionAllTime(NAME_ATTACK_LIGHT_2), true);

	auto slash3 = ActionPatternController::CreateActionPatternParam(NAME_ATTACK_LIGHT_3, static_cast<int>(ANIMATION_TYPE::SLASH_LIGHT_3)
		, 0.0f, action->GetActionAllTime(NAME_ATTACK_LIGHT_3));

	auto checkCombo = [this](void)
		{
			if (isInputCombo_)
			{
				isInputCombo_ = false;
				return true;
			}
			return false;
		};

	actionPattern_->SetActionPattern(static_cast<int>(PATTERN_STATE::SLASH_FIRST)
		, { slashFirst }
		, { { static_cast<int>(PATTERN_STATE::SLASH_2), checkCombo} });

	actionPattern_->SetActionPattern(static_cast<int>(PATTERN_STATE::SLASH_1)
		, { slash1 }
		, { { static_cast<int>(PATTERN_STATE::SLASH_2), checkCombo }});

	actionPattern_->SetActionPattern(static_cast<int>(PATTERN_STATE::SLASH_2)
		, { slash2 }
	, { { static_cast<int>(PATTERN_STATE::SLASH_3), checkCombo } });

	actionPattern_->SetActionPattern(static_cast<int>(PATTERN_STATE::SLASH_3)
		, { slash3 }, { { -1, [this](void) { return false; } } });
}

void Player::InitPost(void)
{
	hp_ = status_.hp;
	stamina_ = status_.stamina;
	actionState_ = ACTION_STATE::IDLE;

	isActiveSword_ = false;

	isInputCombo_ = false;

	recoveryCount_ = status_.recoveryCount;

	// 各行動状態更新処理の初期化
	updateActionFunc_ = [this](void) {};

	InitSwordAura();
}

void Player::InitSwordAura(void)
{
	if (sword_.modelId == -1)
	{
		return;
	}

	swordAuraMaterial_ = std::make_unique<ModelMaterial>(
		"SwordAuraVS.cso", 2,
		"SwordAuraPS.cso", 4);
	swordAuraMaterial_->SetTextureAddress(ModelMaterial::TEXADDRESS::WRAP);

	const auto& layer0 = SWORD_AURA_LAYERS[0];
	swordAuraMaterial_->AddConstBufVS({ 0.0f, layer0.shellExpand, layer0.waveAmp, layer0.waveFreq });
	swordAuraMaterial_->AddConstBufVS({ layer0.waveSpeed, layer0.risePow, layer0.tipBoost, layer0.twistAmp });

	const VECTOR cameraPos = SceneManager::GetInstance().GetCamera().GetPos();
	swordAuraMaterial_->AddConstBufPS({ cameraPos.x, cameraPos.y, cameraPos.z, 0.0f });
	swordAuraMaterial_->AddConstBufPS(layer0.coreColor);
	swordAuraMaterial_->AddConstBufPS(layer0.darkColor);
	swordAuraMaterial_->AddConstBufPS(layer0.auraParam);

	auto& res = ResourceManager::GetInstance();
	swordAuraMaterial_->SetTextureBuf(3, res.LoadHandleId(ResourceManager::SRC::IMAGE_AURA_NOISE));
	swordAuraMaterial_->SetTextureBuf(4, res.LoadHandleId(ResourceManager::SRC::IMAGE_AURA_VEIN));

	swordAuraRenderer_ = std::make_unique<ModelRenderer>(sword_.modelId, *swordAuraMaterial_);

	// 刀の軌道(剣閃)レンダラ初期化
	swordTrail_ = std::make_unique<SwordTrailRenderer>(COLOR_F{ 0.95f, 0.10f, 0.14f, 0.90f }, 0.55f);
	swordTrail_->Initialize();
}

void Player::UpdateProcess(void)
{
	// HP割り当て
	auto* hpBer = dynamic_cast<UIBer*>(SceneManager::GetInstance().GetUIController().GetUI(NAME_HP_BER).get());
	hpBer->SetBerRate(static_cast<float>(hp_) / status_.hp);

	// スタミナ割り当て
	auto* staminaBer = dynamic_cast<UIBer*>(SceneManager::GetInstance().GetUIController().GetUI(NAME_STAMINA_BER).get());
	staminaBer->SetBerRate(static_cast<float>(stamina_) / status_.stamina);

	// 演出中は動作を無効化する
	if (hp_ <= 0
		|| SceneManager::GetInstance().IsActivePerformance()) {
		return;
	}

	timeInvDodge_ = ((timeInvDodge_ > 0.0f) ? (timeInvDodge_ - SceneManager::GetInstance().GetDeltaTime()) : timeInvDodge_);

	// 回避処理
	if (actionPattern_->GetAction()->GetCurActionName() == NAME_DODGE)
	{
		ProcessDodge();
		return;
	}

	// 移動操作
	if (!actionPattern_->GetAction()->IsActiveAction()
		&& actionState_ != ACTION_STATE::DEFENSE)
	{
		if (curAttackPower_ > 0
			&& actionPattern_->GetAction()->IsEndActionActive())
		{
			// 攻撃無効化
			ResetColliderAttackArea();
		}

		// 被ダメージ中は処理終了
		if (GetAnimationType() != ANIMATION_TYPE::DAMAGE)
		{
			// 移動処理
			ProcessMove();
		}
	}
	else
	{
		ResetMove();
	}

	// 処理
	updateActionFunc_();

	InputActions();
}

void Player::Draw(void)
{
	constexpr COLOR_F PARRY_COLOR = { 1.0f, 1.0f, 0.0f, 1.0f };
	constexpr COLOR_F DAMAGE_COLOR = { 1.0f, 0.25f, 0.25f, 1.0f };
	COLOR_F diffuseColor = COLOR_F(1.0f, 1.0f, 1.0f, 1.0f);

	// ダメージ有効時、モデル変更
	diffuseColor = ((timeInv_ > 0.0f) ? DAMAGE_COLOR : diffuseColor);

	// パリィ有効時、白く光らせる
	diffuseColor = ((parryTime_ > 0.0f) ? PARRY_COLOR : diffuseColor);

	MV1SetDifColorScale(transform_.modelId, diffuseColor);

	CharaBase::Draw();
}

void Player::DrawDebug(void)
{
#ifdef _DEBUG
	DrawFormatString(0, 0, 0xff0000, "Player:speed(time:%.2f, speed:%.2f)"
		, timeMove_, moveSpeed_);

	actionPattern_->GetAction()->DrawDebug();

	DrawFormatString(0, Application::SCREEN_HALF_Y + (8 * 1), 0xffffff, "プレイヤーHP:%d, 体幹:%d"
		, hp_, stamina_);
#endif
}
void Player::DrawPre(void)
{
	if (sword_.modelId != -1)
	{
		// 刀身自体も呪いの鼓動に合わせて赤黒く脈動させる
		const float t = SceneManager::GetInstance().GetTotalTime();
		const float pulse = (0.5f + 0.5f * std::sinf(t * 3.7f));
		MV1SetDifColorScale(sword_.modelId, COLOR_F(0.85f, 0.45f, 0.48f, 1.0f));
		MV1SetEmiColorScale(sword_.modelId, COLOR_F(0.22f + 0.16f * pulse, 0.01f, 0.02f, 1.0f));
		MV1DrawModel(sword_.modelId);
	}

	if (swordScabbard_.modelId != -1)
	{
		MV1DrawModel(swordScabbard_.modelId);
	}

	UtilityMath::DrawLineXYZ(swordScabbard_.pos, swordScabbard_.quaRot);
}

void Player::DrawLate(void)
{
	// プレイヤー本体と刀の不透明描画が完了した直後(Zバッファ有効中)に呪いオーラと軌道を重ねる
	DrawSwordAura();

	if (isActiveSword_ && swordTrail_)
	{
		swordTrail_->Draw();
	}

	CharaBase::DrawLate();
}

void Player::DrawSwordAura(void)
{
	if (sword_.modelId == -1 || !isActiveSword_
		|| !swordAuraMaterial_ || !swordAuraRenderer_)
	{
		return;
	}

	const float time = SceneManager::GetInstance().GetTotalTime();
	const VECTOR cameraPos = SceneManager::GetInstance().GetCamera().GetPos();

	SetUseZBuffer3D(TRUE);
	SetWriteZBuffer3D(FALSE);
	SetUseBackCulling(FALSE);

	for (const auto& layer : SWORD_AURA_LAYERS)
	{
		SetDrawBlendMode(layer.blendMode, 255);

		swordAuraMaterial_->SetConstBufVS(0, { time, layer.shellExpand, layer.waveAmp, layer.waveFreq });
		swordAuraMaterial_->SetConstBufVS(1, { layer.waveSpeed, layer.risePow, layer.tipBoost, layer.twistAmp });

		swordAuraMaterial_->SetConstBufPS(0, { cameraPos.x, cameraPos.y, cameraPos.z, time });
		swordAuraMaterial_->SetConstBufPS(1, layer.coreColor);
		swordAuraMaterial_->SetConstBufPS(2, layer.darkColor);
		swordAuraMaterial_->SetConstBufPS(3, layer.auraParam);

		swordAuraRenderer_->Draw();
	}

	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	SetUseBackCulling(TRUE);
	SetWriteZBuffer3D(TRUE);
}

void Player::CollisionReserve(void)
{
	/* アニメーションごとの衝突位置調整 */

	// 通常時の線分に戻す
	if (ownColliders_.count(static_cast<int>(COLLIDER_TYPE::LINE)) != 0)
	{
		ColliderLine* colLine = dynamic_cast<ColliderLine*>(
			ownColliders_.at(static_cast<int>(COLLIDER_TYPE::LINE)));
		colLine->SetLocalPosStart(COL_LINE_START_LOCAL_POS);
		colLine->SetLocalPosEnd(COL_LINE_END_LOCAL_POS);
	}

	// 通常時のカプセルに戻す
	if (ownColliders_.count(static_cast<int>(COLLIDER_TYPE::CAPSULE)) != 0)
	{
		ColliderCapsule* colCapsule = dynamic_cast<ColliderCapsule*>(
			ownColliders_.at(static_cast<int>(COLLIDER_TYPE::CAPSULE)));
		colCapsule->SetLocalPosTop(COL_CAPSULE_TOP_LOCAL_POS);
		colCapsule->SetLocalPosDown(COL_CAPSULE_DOWN_LOCAL_POS);
	}
}

void Player::SetDamage(int damageHp, int damageStamina)
{
	if (timeInv_ > 0.0f || hp_ <= 0 || !isAction_)
	{
		return;
	}

	if (actionState_ == ACTION_STATE::DODGE && timeInvDodge_ > 0.0f)
	{
		// 回避処理
		return;
	}

	timeInv_ = DAMAGE_INV_TIME;

	float damagePowerHp = static_cast<float>(damageHp);
	float damagePowerStamina = static_cast<float>(damageStamina);

	if (actionState_ == ACTION_STATE::DEFENSE
		|| GetAnimationType() == ANIMATION_TYPE::DEFENSE)
	{
		if (parryTime_ > 0.0f)
		{
#ifdef _DEBUG
			printfDx("パリィ成功！");
#endif
			// パリィ成功時、ダメージを無効化
			SoundManager::GetInstance().Play(SoundManager::SRC::SE_PARRY, false);
			return;
		}
		else
		{
			// 守備状態中はダメージを軽減し、受け流し成功時はダメージを無効化
			damagePowerHp = (damagePowerHp * DEFENSE_CUT_DAMAGE);
			damagePowerStamina = (damagePowerStamina * DEFENSE_CUT_DAMAGE);
		}
	}
	else if (actionPattern_->GetAction()->GetCurActionName() == NAME_DODGE
		&& !actionPattern_->GetAction()->IsEndActionActive())
	{
		// 回避成功時、処理終了
		return;
	}

	hp_ -= static_cast<int>(damagePowerHp);
	stamina_ -= static_cast<int>(damagePowerStamina);

	ResetMove();

	// 行動終了時、ダメージ演出
	if (hp_ <= 0)
	{
		// 撃破処理
		actionPattern_->ResetMotion();
		ActiveAction(NAME_DEFEAT);
		PlayAnimation(ANIMATION_TYPE::DEFEAT, false, 0.0f);
	}
	else if (actionPattern_->GetAction()->GetCurActionName() != NAME_ATTACK_HEAVY
		&& actionPattern_->GetAction()->GetCurActionName() != NAME_ATTACK_LIGHT_1
		&& stamina_ <= (status_.stamina / 2))
	{
		PlayAnimation(ANIMATION_TYPE::DAMAGE, false, 0.0f, false, true);
		ActiveAction(NAME_DAMAGE);
		ResetMove();
		actionState_ = ACTION_STATE::IDLE;
	}

#ifdef _DEBUG
	if (actionState_ == ACTION_STATE::DEFENSE)
	{
		printfDx("パリィ失敗");
	}
	else
	{
		printfDx("ダメージ");
	}
#endif
}

void Player::InputActions(void)
{
	// 納刀中は処理終了
	if (actionPattern_->GetAction()->GetCurActionName() != NAME_SHEATHING_SWORD
		&& !actionPattern_->GetAction()->IsActiveAction())
	{
		if (InputManager::GetInstance().IsTrgDown(InputManager::TYPE::PLAYER_ATTACK_LIGHT))
		{
			if (!isActiveSword_)
			{
				actionPattern_->ActiveActionPattern(static_cast<int>(PATTERN_STATE::SLASH_FIRST));
			}
			else
			{
				actionPattern_->ActiveActionPattern(static_cast<int>(PATTERN_STATE::SLASH_1));
			}

			ResetMove();
			timeDrawingSword_ = TIME_DRAWING_SWORD;
			updateActionFunc_ = [this](void) {};
			isActiveSword_ = true;
			//ActiveAttackLight();
		}
			
		
		if (InputManager::GetInstance().IsTrgDown(InputManager::TYPE::PLAYER_ATTACK_HEAVY))
		{
			ActiveAction(NAME_ATTACK_HEAVY);
			ResetMove();
			PlayAnimation(ANIMATION_TYPE::SLASH_HEAVY, false);
			actionState_ = ACTION_STATE::ACTION;
			timeDrawingSword_ = TIME_DRAWING_SWORD;
			updateActionFunc_ = [this](void) {};
			isActiveSword_ = true;
			//ActiveAttackHeavy();
		}
	}

	if (InputManager::GetInstance().IsTrgDown(InputManager::TYPE::PLAYER_ATTACK_LIGHT)
		&& actionPattern_->GetAction()->IsActiveAction())
	{
		if (actionPattern_->GetCurPatternState() == static_cast<int>(PATTERN_STATE::SLASH_FIRST)
			|| actionPattern_->GetCurPatternState() == static_cast<int>(PATTERN_STATE::SLASH_1)
			|| actionPattern_->GetCurPatternState() == static_cast<int>(PATTERN_STATE::SLASH_2))
		{
			isInputCombo_ = true;
		}
	}

	// 防御
	if (InputManager::GetInstance().IsTrgDown(InputManager::TYPE::PLAYER_DEFENSE)
		&& !actionPattern_->GetAction()->IsActiveAction())
	{
		ActiveAction(NAME_PARRY_ACTIVE);
		PlayAnimation(ANIMATION_TYPE::DEFENSE, false);
		ResetMove();
		actionState_ = ACTION_STATE::DEFENSE;
		parryTime_ = PARRY_TIME;
		timeDrawingSword_ = TIME_DRAWING_SWORD;
		updateActionFunc_ = [this](void) { ProcessDefense(); };
		isActiveSword_ = true;
		//ActionDefense();
	}

	// 回避
	if (InputManager::GetInstance().IsTrgDown(InputManager::TYPE::PLAYER_DODGE))
	{
		ActiveAction(NAME_DODGE);
		ResetMove();
		PlayAnimation(ANIMATION_TYPE::DODGE, false);
		actionState_ = ACTION_STATE::DODGE;
		updateActionFunc_ = [this](void) {};
	}

	// 回復
	if (InputManager::GetInstance().IsTrgDown(InputManager::TYPE::PLAYER_RECOVERY)
		&& !actionPattern_->GetAction()->IsActiveAction()
		&& recoveryCount_ > 0)
	{
		ActiveAction(NAME_RECOVERY);
		ResetMove();
		PlayAnimation(ANIMATION_TYPE::RECOVERY, false);
		updateActionFunc_ = [this](void) {};
	}

	// 納刀
	if (IsActiveSheathingSword())
	{
		ActiveAction(NAME_SHEATHING_SWORD);
		PlayAnimation(ANIMATION_TYPE::SHEATHING_SWORD, false);
		ResetMove();
	}
}

void Player::ProcessMove(void)
{
	InputManager& input = InputManager::GetInstance();

	VECTOR dir = UtilityMath::VECTOR_ZERO;

	// 移動処理
	if (input.IsNew(InputManager::TYPE::PLAYER_MOVE_BACK)) { dir.z += 1.0f; }
	if (input.IsNew(InputManager::TYPE::PLAYER_MOVE_FRONT)) { dir.z += -1.0f; }
	if (input.IsNew(InputManager::TYPE::PLAYER_MOVE_LEFT)) { dir.x += -1.0f; }
	if (input.IsNew(InputManager::TYPE::PLAYER_MOVE_RIGHT)) { dir.x += 1.0f; }

	if (!UtilityMath::EqualsVZero(dir))
	{
		// 移動中にダッシュ入力時、状態切替
		const bool IS_DASH = input.IsNew(InputManager::TYPE::PLAYER_DASH);

		// 移動を正規化
		const float len = std::sqrtf((dir.x * dir.x) + (dir.z * dir.z));
		dir.x /= len;
		dir.z /= len;
		
		timeMove_ += SceneManager::GetInstance().GetDeltaTime();

		// ダッシュ時と通常時で最高速度を切替
		const float SPEED_MAX = (IS_DASH ? status_.speedDash : status_.speedWalk);

		if (moveSpeed_ < SPEED_MAX)
		{
			const float rate = UtilityCommon::EaseInOutQuart(timeMove_ / status_.speedAccTime);
			moveSpeed_ = status_.speedInit + (SPEED_MAX - status_.speedInit) * rate;
		}

		// アニメーション再生
		if (IS_DASH)
		{
			actionState_ = ACTION_STATE::DASH;
			PlayAnimation(ANIMATION_TYPE::RUN, true);
		}
		else
		{
			actionState_ = ACTION_STATE::WALK;
			PlayAnimation(ANIMATION_TYPE::WALK, true);
		}

		// カメラの方向で進行
		Quaternion cameraRot = SceneManager::GetInstance().GetCamera().GetQuaRotY();

		// 移動方向を取得
		moveDir_ = Quaternion::PosAxis(cameraRot, dir);

		// 加速度に割り当て
		movePow_ = VScale(moveDir_, moveSpeed_);
	}
	else
	{
		ResetMove();

		PlayAnimation(ANIMATION_TYPE::IDLE, true);
	}
}

void Player::ActionDodge(void)
{
	timeInvDodge_ = actionStatus_.at(NAME_DODGE).timeActive;
	dodgePowXZ_ = Vector2F((moveDir_.x * status_.dodgePower), (moveDir_.z * status_.dodgePower));
	timeDodge_ = 0.0f;
	termDodge_ = 0.0f;
	timeDodgeMax_ = actionStatus_.at(NAME_DODGE).timeActive;
}

void Player::ProcessDefense(void)
{
	if (actionState_ == ACTION_STATE::DEFENSE)
	{
		if (!InputManager::GetInstance().IsNew(InputManager::TYPE::PLAYER_DEFENSE))
		{
			// 防御状態解除
			actionState_ = ACTION_STATE::IDLE;
		}
		else
		{
			timeDrawingSword_ = TIME_DRAWING_SWORD;
		}
	}

	parryTime_ -= ((parryTime_ > 0.0f) ? SceneManager::GetInstance().GetDeltaTime() : 0.0f);
}
void Player::ActionDefense(void)
{
	parryTime_ = PARRY_TIME;

	// 剣の表示
	timeDrawingSword_ = TIME_DRAWING_SWORD;
}

void Player::ActiveAttackLight(void)
{
}

void Player::ActionAttackLight(void)
{
	curAttackPower_ = status_.powerLight;
	SetColliderAttackArea(ATTACK_RADIUS);
}

void Player::ActiveAttackHeavy(void)
{
}

void Player::ActionAttackHeavy(void)
{
	curAttackPower_ = status_.powerHeavy;
	SetColliderAttackArea(ATTACK_RADIUS);

	timeDrawingSword_ = TIME_DRAWING_SWORD;
}

bool Player::IsActiveSheathingSword(void)
{
	if (timeDrawingSword_ > 0.0f
		|| !isActiveSword_
		|| actionPattern_->GetAction()->GetCurActionName() == NAME_SHEATHING_SWORD)
	{
		return false;
	}

	return (actionState_ == ACTION_STATE::IDLE
		 || actionState_ == ACTION_STATE::DASH
		 || actionState_ == ACTION_STATE::WALK);
}

void Player::ActionRecovery(void)
{
	// 回復数減少
	recoveryCount_--;

	// HP回復(上限つき)
	hp_ += static_cast<int>(static_cast<float>(status_.hp) / status_.recoveryRate);
	hp_ = ((hp_ > status_.hp) ? status_.hp : hp_);

	// 回復SE再生
	SoundManager::GetInstance().Play(SoundManager::SRC::SE_RECOVERY, false);

	// 回復エフェクトの再生
}

void Player::PlayAnimation(Player::ANIMATION_TYPE animationType, bool isLoop, float playPoint, bool isReversePlay, bool isReStart, bool isBlendAnimation)
{
	int type = static_cast<int>(animationType);

	if (isReStart && GetAnimationType() == animationType)
	{
		actionPattern_->GetAnimation()->ReStart();
	}

	// 指定したアニメーションが割り当てられているとき、処理終了
	if (type == actionPattern_->GetAnimation()->GetPlayType()
		&& !actionPattern_->GetAnimation()->IsEnd()) { return; }

	constexpr float BLEND_TIME_FAST_ACTION = 0.05f;
	float blendTime = (isBlendAnimation ? AnimationController::BLEND_TIME_DEFAULT : 0.0f);
	blendTime = ((IsFastBlendTime(isBlendAnimation, animationType)) ? BLEND_TIME_FAST_ACTION : blendTime);

	actionPattern_->GetAnimation()->Play(type, isLoop, playPoint, isReversePlay, -1, blendTime);
}

Player::ANIMATION_TYPE Player::GetAnimationType(void)
{
	int animationType = actionPattern_->GetAnimation()->GetPlayType();
	if (animationType < 0 || animationType >= static_cast<int>(ANIMATION_TYPE::MAX))
	{
#ifdef _DEBUG
		std::string text = "\nプレイヤーのアニメーションの種類が取得できませんでした。アニメーション番号：";
		text = std::to_string(animationType);
		OutputDebugString(text.c_str());
#endif
		return ANIMATION_TYPE::NONE;
	}

	return static_cast<ANIMATION_TYPE>(animationType);
}

bool Player::IsFastBlendTime(bool isBlendActive, ANIMATION_TYPE type) const
{
	if (!isBlendActive) { return false; }

	return (type == ANIMATION_TYPE::DEFENSE || type == ANIMATION_TYPE::DODGE);
}

void Player::ActiveAction(const std::string& actionName)
{
	// 指定した行動が割り当てられているとき、処理終了
	if (actionPattern_->GetAction()->GetCurActionName() == actionName
		&& !actionPattern_->GetAction()->IsActionEnd()){
		return;
	}

	actionPattern_->GetAction()->Active(actionName);
}

const StatusPlayer::ActionParam& Player::GetActionParam(const std::string& actionName)
{
	auto param = actionStatus_.find(actionName);
	if (param == actionStatus_.end())
	{
#ifdef _DEBUG
		std::string text = "\nプレイヤーの指定した行動が未割当です。行動名：";
		text += actionName;
		OutputDebugString(text.c_str());
#endif
		assert(false);
	}
	return actionStatus_.at(actionName);
}