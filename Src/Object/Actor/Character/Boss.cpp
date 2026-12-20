#include "EnemyBase.h"
#include "../../../Application.h"
#include "../../../Manager/ResourceManager.h"
#include "../../../Common/EffectController.h"
#include "../../../Utility/UtilityMath.h"
#include "../../../Utility/UtilityCommon.h"
#include "../../../Utility/MatrixUtility.h"
#include "../../../Utility/ModelFrameUtility.h"
#include "../../../Manager/InputManager.h"
#include "../../../Manager/SceneManager.h"
#include "../../../Manager/StatusManager.h"
#include "../../../Camera/Camera.h"
#include "../../../UI/UIBase.h"
#include "../../../UI/UIBer.h"
#include "../../../Scene/GameScene.h"
#include "../../Status/StatusEnemy.h"
#include "../../Status/StatusBoss.h"
#include "../../Collider/ColliderLine.h"
#include "../../Collider/ColliderSphere.h"
#include "../../Collider/ColliderCapsule.h"
#include "../../Common/AnimationController.h"
#include "../../Action/ActionController.h"
#include "../../Action/ActionPatternController.h"
#include "Player.h"
#include <unordered_map>
#include <cassert>
#include <memory>
#include <vector>
#include <functional>
#include "Boss.h"
#ifdef _DEBUG
#include "../../../../Lib/ImGui/imgui.h"
#endif

namespace
{
	// 行動名
	constexpr const char* NAME_SLASH_SWEEP         = "Slash_Sweep";        // 薙ぎ払い斬撃
	constexpr const char* NAME_SLASH_SWEEP_STRONG  = "Slash_SweepStrong";  // 強化薙ぎ払い斬撃
	constexpr const char* NAME_SLASH_UPWARD        = "Slash_Upward";       // 切り上げ斬撃
	constexpr const char* NAME_SLASH_UPWARD_STRONG = "Slash_UpwardStrong"; // 強化薙ぎ払い斬撃
	constexpr const char* NAME_SLASH_LEAPSTRIKE    = "Slash_LeapStrike";   // 跳び斬撃
	constexpr const char* NAME_SLASH_SLAMDOWN        = "Slash_SlamDown";       // 叩き斬撃
	constexpr const char* NAME_SLASH_SLAMDOWN_STRONG = "Slash_SlamDownStrong"; // 強化叩き斬撃
	constexpr const char* NAME_STABBING_STAND        = "Stabbing_Stand";       // その場突き刺し
	constexpr const char* NAME_STABBING_STAND_STRONG = "Stabbing_StandStrong"; // 強化その場突き刺し
	constexpr const char* NAME_STABBING_HOLD  = "Stabbing_Hold";        // 突進突き刺し
	constexpr const char* NAME_DAMAGE = "Damage";
	constexpr const char* NAME_DEFEAT = "Defeat";

	constexpr float EFFECT_FORWARD_OFFSET = 2.5f;

	constexpr float LOCAL_ROT_Y = 180.0f;
	constexpr VECTOR START_POS = { 0.0f, 2.5f, 500.0f };
	const float ATTACK_RADIUS = 10.0f;

	// ローカル座標
	static constexpr VECTOR LOCAL_POS_SWORD    = { 1.5f, 6.5f, 1.5f };   // 刀
	static constexpr VECTOR LOCAL_POS_SCABBARD = { 0.0f, -6.5f, -7.0f }; // 鞘

	// ローカル角度
	static constexpr VECTOR LOCAL_ROT_SWORD    = { 0.0f, -200.0f, -65.0f }; // 刀
	static constexpr VECTOR LOCAL_ROT_SCABBARD = { 180.0f, 0.0f, -90.0f };   // 鞘

	// 剣の位置のフレーム
	constexpr int FRAME_NUM_SWORD = 45;

	// 衝突判定用線分開始
	constexpr VECTOR COL_LINE_START_LOCAL_POS = { 0.0f, 100.0f, 0.0f };

	// 衝突判定用線分終了
	constexpr VECTOR COL_LINE_END_LOCAL_POS = { 0.0f, -10.0f, 0.0f };

	// 衝突判定用カプセル上部球体
	constexpr VECTOR COL_CAPSULE_TOP_LOCAL_POS = { 0.0f, 75.0f, 0.0f };

	// 衝突判定用カプセル下部球体
	constexpr VECTOR COL_CAPSULE_DOWN_LOCAL_POS = { 0.0f, 50.0f, 0.0f };

	// 攻撃位置ローカル座標
	constexpr VECTOR COL_ATTACK_AREA_LOCAL_POS = { 0.0f, -60.0f, 0.0f };

	constexpr float PARRY_TIME = 0.875f;

	// 突進の速度
	constexpr float STABBING_HOLD_SPEED = 20.0f;

	// HPバー
	constexpr Vector2 HP_POS = { Application::SCREEN_HALF_X, 100 };
	constexpr float HP_SCALE = 0.185f;
	constexpr float HP_RATE_LEFT = 0.1f;
	constexpr float HP_RATE_RIGHT = 0.65f;

	/// @brief CSV由来のパラメータを行動コントローラに変換
	ActionController::ActionParam ToControllerParam(
		const std::unordered_map<std::string, StatusBoss::ActionParam>& map,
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

		const StatusBoss::ActionParam& status = it->second;

		return ActionController::ActionParam{
			.timeActive = status.timeActive,
			.timeActionTiming = status.timeTimingActive,
		};
	}
};

Boss::Boss(const std::unique_ptr<Player>& player)
	: EnemyBase::EnemyBase(player, StatusEnemy::ENEMY_TYPE::BOSS)
	, actionStatus_(StatusManager::GetInstance().GetBossStatus().GetBossAction())
{
}

void Boss::LoadPost(void)
{
	// 非同期ロード中は元リソースの読み込み予約のみ行う
	auto& res = ResourceManager::GetInstance();
	res.LoadHandleId(ResourceManager::SRC::MODEL_BOSS);
	res.LoadHandleId(ResourceManager::SRC::MODEL_ENEMY_SWORD);
	res.LoadHandleId(ResourceManager::SRC::MODEL_ENEMY_SCABBARD);

	// HPバー
	SceneManager::GetInstance().GetUIController().
		AddBer(NAME_HP_BER, res.LoadHandleIdsOnce(ResourceManager::SRC::IMAGES_HP, 1)
			, HP_POS, HP_SCALE
			, res.LoadHandleIdsOnce(ResourceManager::SRC::IMAGES_HP, 0)
			, true, HP_RATE_LEFT, HP_RATE_RIGHT);

	// スタミナバー
	SceneManager::GetInstance().GetUIController().
		AddBer(NAME_STAMINA_BER, res.LoadHandleIdsOnce(ResourceManager::SRC::IMAGES_HP, 2)
			, HP_POS, HP_SCALE
			, -1, false, HP_RATE_LEFT, HP_RATE_RIGHT);
}

void Boss::InitTransform(void)
{
	// 刀・鞘のローカル位置と角度を初期値で初期化
	swordLocalPos_ = LOCAL_POS_SWORD;
	swordLocalRot_ = LOCAL_ROT_SWORD;
	scabbardLocalPos_ = LOCAL_POS_SCABBARD;
	scabbardLocalRot_ = LOCAL_ROT_SCABBARD;

	// 非同期ロード完了後にモデルハンドルを複製する
	auto& res = ResourceManager::GetInstance();
	transform_.SetModel(res.LoadModelDuplicate(ResourceManager::SRC::MODEL_BOSS));
	sword_.SetModel(res.LoadModelDuplicate(ResourceManager::SRC::MODEL_ENEMY_SWORD));
	swordScabbard_.SetModel(res.LoadModelDuplicate(ResourceManager::SRC::MODEL_ENEMY_SCABBARD));

	// 胴体
	transform_.InitTransform(status_.scale
		, Quaternion::Identity()
		, Quaternion::AngleAxis(UtilityMath::Deg2Rad(LOCAL_ROT_Y), UtilityMath::AXIS_Y)
		, START_POS);

	// 刀
	VECTOR posSword = MV1GetFramePosition(transform_.modelId, FRAME_NUM_SWORD);
	sword_.InitTransform(SWORD_SCALE
		, Quaternion::Identity()
		, Quaternion::Identity()
		, posSword);

	// 鞘
	VECTOR posScabbard = MV1GetFramePosition(transform_.modelId, FRAME_NUM_SCABBARD);
	swordScabbard_.InitTransform(SCABBARD_SCALE
		, Quaternion::Identity()
		, Quaternion::Identity());

	UpdateSwordParam();
}

void Boss::UpdateSwordParam(void)
{
	VECTOR scl = UtilityMath::VECTOR_ZERO;

	// 刀を本体追従
	ModelFrameUtility::GetFrameWorldMatrix(transform_.modelId, FRAME_NUM_SWORD, scl, sword_.matRot, sword_.pos);
	ModelFrameUtility::SetFrameWorldMatrix(
		transform_, FRAME_NUM_SWORD, sword_, swordLocalPos_, UtilityMath::Deg2Rad(swordLocalRot_));

	// 本体の向き + 手の回転を変換して反映
	sword_.quaRot = Quaternion::GetRotation(sword_.matRot);
	sword_.Update();

	// 鞘を本体に追従
	ModelFrameUtility::GetFrameWorldMatrix(transform_.modelId, FRAME_NUM_SCABBARD
		, scl, swordScabbard_.matRot, swordScabbard_.pos);
	ModelFrameUtility::SetFrameWorldMatrix(
		transform_, FRAME_NUM_SCABBARD, swordScabbard_, scabbardLocalPos_, UtilityMath::Deg2Rad(scabbardLocalRot_));
	swordScabbard_.quaRot = Quaternion::GetRotation(swordScabbard_.matRot);

	swordScabbard_.Update();
}

#ifdef _DEBUG
void Boss::DrawSwordImGui(void)
{
	ImGui::Text("Enemy (Boss)");
	ImGui::DragFloat3("E Sword Pos", &swordLocalPos_.x, 0.5f);
	ImGui::DragFloat3("E Sword Rot", &swordLocalRot_.x, 1.0f);
	ImGui::DragFloat3("E Scabbard Pos", &scabbardLocalPos_.x, 0.5f);
	ImGui::DragFloat3("E Scabbard Rot", &scabbardLocalRot_.x, 1.0f);

	if (ImGui::Button("Reset Enemy"))
	{
		swordLocalPos_ = LOCAL_POS_SWORD;
		swordLocalRot_ = UtilityMath::VECTOR_ZERO;
		scabbardLocalPos_ = LOCAL_POS_SCABBARD;
		scabbardLocalRot_ = LOCAL_ROT_SCABBARD;
	}
}
#endif

bool Boss::IsStanActive(void)
{
	return (isStan_ && GetAnimationType() != ANIMATION_TYPE::DAMAGE);
}

void Boss::InitCollider(void)
{
	// 主に地面との衝突で仕様する線分コライダ
	ColliderLine* colLine
		= new ColliderLine(ColliderBase::TAG::ENEMY, &transform_
			, COL_LINE_START_LOCAL_POS, COL_LINE_END_LOCAL_POS);

	// 主に壁や木などの衝突で仕様するカプセルコライダ
	ColliderCapsule* colCapsule
		= new ColliderCapsule(ColliderBase::TAG::ENEMY, &transform_
			, COL_CAPSULE_TOP_LOCAL_POS, COL_CAPSULE_DOWN_LOCAL_POS
			, status_.radius);

	// 攻撃範囲コライダ
	ColliderCapsule* colArea
		= new ColliderCapsule(ColliderBase::TAG::ENEMY, &sword_
			, UtilityMath::VECTOR_ZERO, COL_ATTACK_AREA_LOCAL_POS, 0.0f);

	// 当たり判定リストに格納
	ownColliders_.emplace(static_cast<int>(COLLIDER_TYPE::CAPSULE), colCapsule);
	ownColliders_.emplace(static_cast<int>(COLLIDER_TYPE::LINE), colLine);
	ownColliders_.emplace(static_cast<int>(COLLIDER_TYPE::ATTACK_AREA), colArea);
}

void Boss::InitAnimationPost(void)
{
	constexpr VECTOR ANIMATION_LOCAL_POS = { 0.0f, 50.0f, 0.0f };

	auto& animation = actionPattern_->GetAnimation();
	// 立ち上がりアニメーション
	animation->AddInternal(static_cast<int>(ANIMATION_TYPE::STAND_UP)
		, 30.0f);

	// 待機アニメーション
	animation->AddInternal(static_cast<int>(ANIMATION_TYPE::IDLE)
		, 30.0f);

	// 歩行アニメーション
	animation->AddInternal(static_cast<int>(ANIMATION_TYPE::WALK)
		, 40.0f);

	// 薙ぎ払い斬撃アニメーション
	animation->AddInternal(static_cast<int>(ANIMATION_TYPE::SLASH_SWEEP)
		, GetActionParam(NAME_SLASH_SWEEP).animationSpeed);

	// 薙ぎ払い斬撃アニメーション
	//animation->AddInternal(static_cast<int>(ANIMATION_TYPE::SLASH_SWEEP)
//		, GetActionParam(NAME_SLASH_SWEEP_STRONG).animationSpeed);

	// 切り上げ斬撃アニメーション
	animation->AddInternal(static_cast<int>(ANIMATION_TYPE::SLASH_UPWARD)
		, GetActionParam(NAME_SLASH_UPWARD).animationSpeed);

	// 跳び斬撃アニメーション
	animation->AddInternal(static_cast<int>(ANIMATION_TYPE::SLASH_LEAPSTRIKE)
		, GetActionParam(NAME_SLASH_LEAPSTRIKE).animationSpeed);

	// 叩きつけ斬撃アニメーション
	animation->AddInternal(static_cast<int>(ANIMATION_TYPE::SLASH_SLAMDOWN)
		, GetActionParam(NAME_SLASH_SLAMDOWN).animationSpeed);

	// 被ダメージアニメーション
	animation->AddInternal(static_cast<int>(ANIMATION_TYPE::DAMAGE)
		, GetActionParam(NAME_DAMAGE).animationSpeed);

	// 撃破アニメーション
	animation->AddInternal(static_cast<int>(ANIMATION_TYPE::DEFEAT)
		, GetActionParam(NAME_DEFEAT).animationSpeed);

	// その場突き刺しアニメーション
	animation->AddInternal(static_cast<int>(ANIMATION_TYPE::STABBING_STAND)
		, GetActionParam(NAME_STABBING_STAND).animationSpeed);

	// 突進突き刺しアニメーション
	animation->AddInternal(static_cast<int>(ANIMATION_TYPE::STABBING_HOLD)
		, GetActionParam(NAME_STABBING_HOLD).animationSpeed);


	PlayAnimation(ANIMATION_TYPE::STAND_UP, false);
}

void Boss::InitActionPost(void)
{
	const auto& actionMap = StatusManager::GetInstance().GetBossStatus().GetBossAction();

	auto& action = actionPattern_->GetAction();

	// 薙ぎ払い斬撃
	action->SetAction(NAME_SLASH_SWEEP
		, ToControllerParam(actionMap, NAME_SLASH_SWEEP)
		, MakeActionCommand([this](void) { AttackSlash(NAME_SLASH_SWEEP); })
	);
	// 薙ぎ払い斬撃
	action->SetAction(NAME_SLASH_SWEEP_STRONG
		, ToControllerParam(actionMap, NAME_SLASH_SWEEP_STRONG)
		, MakeActionCommand([this](void) { AttackSlash(NAME_SLASH_SWEEP_STRONG); })
	);

	// 切り上げ斬撃
	action->SetAction(NAME_SLASH_UPWARD
		, ToControllerParam(actionMap, NAME_SLASH_UPWARD)
		, MakeActionCommand([this](void) { AttackSlash(NAME_SLASH_UPWARD); })
	);

	// 跳び斬撃
	action->SetAction(NAME_SLASH_LEAPSTRIKE
		, ToControllerParam(actionMap, NAME_SLASH_LEAPSTRIKE)
		, MakeActionCommand([this](void) { AttackSlash(NAME_SLASH_LEAPSTRIKE); })
	);

	// 叩きつけ斬撃
	action->SetAction(NAME_SLASH_SLAMDOWN
		, ToControllerParam(actionMap, NAME_SLASH_SLAMDOWN)
		, MakeActionCommand([this](void) { AttackSlash(NAME_SLASH_SLAMDOWN); })
	);

	// 突進突き刺し
	action->SetAction(NAME_STABBING_HOLD
		, ToControllerParam(actionMap, NAME_STABBING_HOLD)
		, MakeActionCommand([this](void) { AttackStabbing(NAME_STABBING_HOLD); })
	);

	// その場突き刺し
	action->SetAction(NAME_STABBING_STAND
		, ToControllerParam(actionMap, NAME_STABBING_STAND)
		, MakeActionCommand([this](void) { AttackStabbing(NAME_STABBING_STAND); })
	);

	// 撃破
	action->SetAction(NAME_DEFEAT
		, ToControllerParam(actionMap, NAME_DEFEAT)
		, MakeActionCommand([this](void) { ActionNone(); })
	);

	
	// 行動パターン管理クラス
	auto slashSweep1 = ActionPatternController::CreateActionPatternParam(NAME_SLASH_SWEEP, static_cast<int>(ANIMATION_TYPE::SLASH_SWEEP)
		, action->GetActionTime(NAME_SLASH_SWEEP));

	auto slashSweep2 = ActionPatternController::CreateActionPatternParam(NAME_SLASH_SWEEP_STRONG, static_cast<int>(ANIMATION_TYPE::SLASH_SWEEP)
		, action->GetActionTime(NAME_SLASH_SWEEP_STRONG));

	auto slashUpward1 = ActionPatternController::CreateActionPatternParam(NAME_SLASH_UPWARD, static_cast<int>(ANIMATION_TYPE::SLASH_UPWARD)
		, action->GetActionTime(NAME_SLASH_UPWARD));

	auto slashSlamDown1 = ActionPatternController::CreateActionPatternParam(NAME_SLASH_SLAMDOWN, static_cast<int>(ANIMATION_TYPE::SLASH_SLAMDOWN)
		, action->GetActionTime(NAME_SLASH_SLAMDOWN));

	auto slashSlamDown2 = ActionPatternController::CreateActionPatternParam(NAME_SLASH_SLAMDOWN, static_cast<int>(ANIMATION_TYPE::SLASH_SLAMDOWN)
		, action->GetActionTime(NAME_SLASH_SLAMDOWN) - 1.0f, 1.0f);

	auto slashLeapStrike = ActionPatternController::CreateActionPatternParam(NAME_SLASH_LEAPSTRIKE, static_cast<int>(ANIMATION_TYPE::SLASH_LEAPSTRIKE)
		, action->GetActionTime(NAME_SLASH_LEAPSTRIKE));

	auto stabbingStand = ActionPatternController::CreateActionPatternParam(NAME_STABBING_STAND, static_cast<int>(ANIMATION_TYPE::STABBING_STAND)
		, action->GetActionTime(NAME_STABBING_STAND));

	auto stabbingHold = ActionPatternController::CreateActionPatternParam(NAME_STABBING_HOLD, static_cast<int>(ANIMATION_TYPE::STABBING_HOLD)
		, action->GetActionTime(NAME_STABBING_HOLD), 0.0f, true);

	auto isActiveMove = [this](void) { return IsCheckMove(); };
	auto isActiveSlash = [this](void) { return !IsCheckMove(); };
	auto isActiveRushStabbing = [this](void) { return IsCheckHpRate(0.5f) && IsCheckPlayerDistance(500.0f, 5000.0f); };
	auto isActiveBreakDefense = [this](void) { return IsCheckHpRate(0.5f) && IsCheckDefenseCount(5, IsCheckHpRate(0.5f)); };


	actionPattern_->SetActionPattern(static_cast<int>(PATTERN_STATE::SLASH_1)
		, { slashSweep1, slashUpward1, slashLeapStrike }
		, {
			{ static_cast<int>(PATTERN_STATE::RUSH_STABBING), isActiveRushStabbing },
			{ static_cast<int>(PATTERN_STATE::BREAK_DEFENSE), isActiveBreakDefense },
			{ static_cast<int>(PATTERN_STATE::BREAK_RUSH), [this](void) { return IsCheckHpRate(0.7f) && IsCheckDamageCount(5, IsCheckHpRate(0.7f)); } },
			{ static_cast<int>(PATTERN_STATE::STABBING_1), [this](void) { return IsCheckMove(); } },
			{ static_cast<int>(PATTERN_STATE::SLASH_2), [this](void) { return false; } }
		});

	actionPattern_->SetActionPattern(static_cast<int>(PATTERN_STATE::SLASH_2)
		, { slashSweep1, slashUpward1, slashSlamDown1 }
		, {
			{ static_cast<int>(PATTERN_STATE::RUSH_STABBING), isActiveRushStabbing },
			{ static_cast<int>(PATTERN_STATE::BREAK_DEFENSE), isActiveBreakDefense },
			{ static_cast<int>(PATTERN_STATE::SLASH_1), isActiveSlash }
		});

	actionPattern_->SetActionPattern(static_cast<int>(PATTERN_STATE::BREAK_DEFENSE)
		, { slashSlamDown1, slashSlamDown2 }
		, {
			{ static_cast<int>(PATTERN_STATE::RUSH_STABBING), isActiveRushStabbing },
			{ static_cast<int>(PATTERN_STATE::SLASH_1), isActiveSlash }
		});

	actionPattern_->SetActionPattern(static_cast<int>(PATTERN_STATE::BREAK_RUSH)
		, { slashSweep2, stabbingStand, slashSlamDown2 }
		, {
			{ static_cast<int>(PATTERN_STATE::RUSH_STABBING), isActiveRushStabbing },
			{ static_cast<int>(PATTERN_STATE::SLASH_1), isActiveSlash }
		});

	actionPattern_->SetActionPattern(static_cast<int>(PATTERN_STATE::STABBING_1)
		, { stabbingHold }
		, {
			{ -1, isActiveMove },
			{ static_cast<int>(PATTERN_STATE::SLASH_1), isActiveSlash },
			{ static_cast<int>(PATTERN_STATE::BREAK_DEFENSE), isActiveBreakDefense },
		});

	actionPattern_->SetActionPattern(static_cast<int>(PATTERN_STATE::RUSH_STABBING)
		, { stabbingHold, stabbingHold, stabbingHold }
		, {
			{ -1, isActiveMove },
			{ static_cast<int>(PATTERN_STATE::SLASH_1), isActiveSlash },
			{ static_cast<int>(PATTERN_STATE::BREAK_DEFENSE), isActiveBreakDefense },
		});

	actionPattern_->ResetMotion();
}

void Boss::InitPost(void)
{
	hp_ = status_.hp;
	stamina_ = status_.stamina;

	constexpr float INIT_ANIMATION_STOP = 0.5f;
	actionPattern_->GetAnimation()->Stop(INIT_ANIMATION_STOP);
}

void Boss::UpdateProcessPost(void)
{
	if (actionStateNum_ == static_cast<int>(GameScene::GAME_STATE::PERFORMANCE))
	{
		UpdateProcessPerformance();
	}
	else if (actionStateNum_ == static_cast<int>(GameScene::GAME_STATE::GAME_ACTIVE))
	{
		UpdateProcessGameActive();
	}
}

void Boss::UpdateProcessPerformance(void)
{
}

void Boss::UpdateProcessGameActive(void)
{
	// HP割り当て
	auto* hpBer = dynamic_cast<UIBer*>(SceneManager::GetInstance().GetUIController().GetUI(NAME_HP_BER).get());
	hpBer->SetBerRate(static_cast<float>(hp_) / status_.hp);

	// スタミナ割り当て
	auto* staminaBer = dynamic_cast<UIBer*>(SceneManager::GetInstance().GetUIController().GetUI(NAME_STAMINA_BER).get());
	staminaBer->SetBerRate(static_cast<float>(stamina_) / status_.stamina);

	if (!actionPattern_->GetAnimation()->IsEnd()
		&& GetAnimationType() == ANIMATION_TYPE::STAND_UP)
	{
		// 立ち上がりアニメーションを強制的に終了させる
		actionPattern_->GetAnimation()->SetAnimationStep(1.0f);
		return;
	}

	SceneManager::GetInstance().GetCamera().SetLockOnTarget(transform_.pos, hp_);

	// プレイヤーの操作回数を取得
	countPlayerDodge_   = ((InputManager::GetInstance().IsTrgDown(InputManager::TYPE::PLAYER_DODGE)) ? ++countPlayerDodge_ : countPlayerDodge_);
	countPlayerDefense_ = ((InputManager::GetInstance().IsTrgDown(InputManager::TYPE::PLAYER_DEFENSE)) ? ++countPlayerDefense_ : countPlayerDefense_);

	VECTOR direction = UtilityMath::VNormalize(transform_.GetForward());
	angleY_ = atan2f(direction.x, direction.z);
	bodyOffsetY_ = (COL_CAPSULE_TOP_LOCAL_POS.y / 2);
	effectPos_ = VAdd(transform_.pos, VScale(transform_.GetForward(), EFFECT_FORWARD_OFFSET));
	effectPos_.y = bodyOffsetY_;

	// スタン処理
	if (ProcessStan()) { return; }

	if (hp_ <= 0 || !isAction_) {
		return;
	}

	updateActionFunc_();

	if (GetActionPatternState() == PATTERN_STATE::NONE)
	{
		updateActionFunc_ = [](void) {};

		// 移動処理
		ProcessMove();

		if (!isMove_)
		{
			// 再攻撃
			ChangeActionPattern(PATTERN_STATE::SLASH_1);
		}
	}
	else if (IsActiveStabbing())
	{
		ProcessStabbingHold();
	}
}

void Boss::DrawPre(void)
{
	if (sword_.modelId != -1
		&& actionPattern_->GetAnimation()->GetPlayType() != static_cast<int>(ANIMATION_TYPE::STAND_UP))
	{
		// 刀描画
		MV1DrawModel(sword_.modelId);
	}

	if (swordScabbard_.modelId != -1)
	{
		// 鞘描画
		MV1DrawModel(swordScabbard_.modelId);
	}
}

void Boss::DrawDebug(void)
{
#ifdef _DEBUG
	EnemyBase::DrawDebug();
	DrawFormatString(Application::SCREEN_HALF_X + 100, (8 * 1), 0xffffff, "[pattern:%d(%d/%d), action:%s]"
		, actionPattern_->GetCurPatternState(), actionPattern_->GetCurPatternNum() + 1, actionPattern_->GetCurPatternMax()
		, actionPattern_->GetAction()->GetCurActionName().c_str());

	DrawFormatString(Application::SCREEN_HALF_X - 50, (8 * 1), 0xff0000, "師範HP:%d, 体幹%d", hp_, stamina_);

	actionPattern_->GetAction()->DrawDebug({ Application::SCREEN_HALF_X + 100, (8 * 2) });
#endif
}

void Boss::ChangeActionPattern(PATTERN_STATE patternState)
{
	ResetMove();

	if (patternState == PATTERN_STATE::NONE) { return; }

	actionPattern_->ActiveActionPattern(static_cast<int>(patternState));
}

Boss::PATTERN_STATE Boss::GetActionPatternState(void) const
{
	return static_cast<PATTERN_STATE>(actionPattern_->GetCurPatternState());
}

const StatusBoss::ActionParam& Boss::GetActionParam(const std::string& actionName)
{
	auto it = actionStatus_.find(actionName);
	if (it == actionStatus_.end())
	{
#ifdef _DEBUG
		std::string text = "\n指定したボスの行動が割り当てられていません。対象：";
		text += actionName.c_str();
		OutputDebugString(text.c_str());
#endif
		assert(false);
	}

	return actionStatus_.at(actionName);
}

bool Boss::IsActiveStabbing(void) const
{
	if (actionPattern_->GetAction()->GetCurActionName() == "") { return false; }

	if (!actionPattern_->GetAction()->IsEndActionActive()) { return false; }

	return (GetActionPatternState() == PATTERN_STATE::RUSH_STABBING
		|| GetActionPatternState() == PATTERN_STATE::STABBING_1);
}

bool Boss::IsCheckMove(void)
{
	// 移動判定を再確認
	LookPlayerPos();
	SearchField();
	return isMove_;
}

bool Boss::IsCheckDamageCount(int count, bool isReset)
{
	bool ret = (countDamage_ <= count);

	// カウンタが一定を経過したら、カウンタをリセット
	countDamage_ = ((ret && isReset) ? 0 : countDamage_);

	return ret;
}

bool Boss::IsCheckDodgeCount(int count, bool isReset)
{
	bool ret = (countPlayerDodge_ <= count);

	// カウンタが一定を経過したら、カウンタをリセット
	countPlayerDodge_ = ((ret && isReset) ? 0 : countPlayerDodge_);

	return ret;
}

bool Boss::IsCheckDefenseCount(int count, bool isReset)
{
	bool ret = (countPlayerDefense_ <= count);

	// カウンタが一定を経過したら、カウンタをリセット
	countPlayerDefense_ = ((ret && isReset) ? 0 : countPlayerDefense_);

	return ret;
}


bool Boss::ProcessStan(void)
{
	bool isStan = false;

	if (stanTime_ > 0.0f)
	{
		if ((GetAnimationType() != ANIMATION_TYPE::DAMAGE
			&& actionPattern_->GetAnimation()->IsEnd())
			&& actionPattern_->GetAnimation()->IsCurReverseAnimation())
		{
			actionPattern_->ResetMotion();
			PlayAnimation(ANIMATION_TYPE::DAMAGE, false);
		}

		isStan = true;
	}

	return isStan;
}

void Boss::CollisionReserve(void)
{
}

void Boss::SetDamage(int damageHp, int damageStamina)
{
	if (timeInv_ > 0.0f
		|| actionPattern_->GetAnimation()->GetPlayType() == static_cast<int>(ANIMATION_TYPE::DEFEAT)) { return; }

	timeInv_ = DAMAGE_INV_TIME;

	hp_ = (((hp_ - damageHp) <= 0) ? 0 : (hp_ - damageHp));
	stamina_ = (((stamina_ - damageStamina) <= 0) ? 0 : (stamina_ - damageStamina));

	countDamage_++;

	ResetMove();

	if (hp_ <= 0)
	{
		// 撃破処理
		actionPattern_->ResetMotion();
		ActiveAction(NAME_DEFEAT);
		PlayAnimation(ANIMATION_TYPE::DEFEAT, false);

		SceneManager::GetInstance().GetCamera().SetIsLockOn(false);
		SceneManager::GetInstance().GetCamera().SetCameraMode(Camera::MODE::FIXED_POINT);
	}
	else if (actionPattern_->GetAction()->IsEndActionActive()
		&& stamina_ <= (status_.stamina / 2))
	{
		// 行動終了時、ダメージアニメーション
		PlayAnimation(ANIMATION_TYPE::DAMAGE, false, 0.0f, true);
	}
}

void Boss::ProcessMove(void)
{
	InputManager& input = InputManager::GetInstance();

	// プレイヤー追尾
	LookPlayerPos();

	if (!isMove_)
	{
		// アニメーション再生
		PlayAnimation(ANIMATION_TYPE::IDLE);
		return;
	}

	if (!UtilityMath::EqualsVZero(moveDir_))
	{
		VECTOR dir = moveDir_;

		// 移動を正規化
		const float len = std::sqrtf((dir.x * dir.x) + (dir.z * dir.z));
		dir.x /= len;
		dir.z /= len;

		// 徐々に最高速度に到達させる
		if (moveSpeed_ < status_.speedMax)
		{
			timeMove_ += SceneManager::GetInstance().GetDeltaTime();

			const float rate = UtilityCommon::EaseInOutQuart(timeMove_ / status_.speedAccTime);
			moveSpeed_ = status_.speedInit + ((status_.speedMax - status_.speedInit) * rate);
		}

		// アニメーション再生
		PlayAnimation(ANIMATION_TYPE::WALK);

		// 加速度に割り当て
		movePow_ = VScale(dir, moveSpeed_);
	}
}

void Boss::ProcessStabbingHold(void)
{
	if (actionPattern_->GetAction()->IsActionEnd())
	{
		ResetMove();
		return;
	}

	if (!UtilityMath::EqualsVZero(moveDir_))
	{
		VECTOR dir = moveDir_;

		// 移動を正規化
		const float len = std::sqrtf((dir.x * dir.x) + (dir.z * dir.z));
		dir.x /= len;
		dir.z /= len;

		// 加速度に割り当て
		movePow_ = VScale(dir, STABBING_HOLD_SPEED);
	}
}

void Boss::AttackStabbing(const std::string& actionName)
{
	auto& param = GetActionParam(actionName);
	const int COL_TYPE_ATTACK = static_cast<int>(COLLIDER_TYPE::ATTACK_AREA);
	ColliderCapsule& capsule = dynamic_cast<ColliderCapsule&>(*ownColliders_.at(COL_TYPE_ATTACK));

	ResetMove();

	updateActionFunc_ = [this](void) { ProcessStabbingHold(); };

	// プレイヤーの向き追従
	LookPlayerPos();

	curAttackPower_ = param.attackPower;
	curAttackPowerStamina_ = param.attackPowerStamina;
	SetColliderAttackArea(param.attackRadius);

	auto effectType = EffectController::EFFECT_TYPE::STABBING_HOLD;

	if (actionPattern_->GetCurPatternState() != static_cast<int>(PATTERN_STATE::STABBING_STAND))
	{
		effectType = EffectController::EFFECT_TYPE::STABBING_STAND;
	}
	SceneManager::GetInstance().GetEffect()->Play(
		effectType, effectPos_, param.timeActive
		, 10.0f, VGet(0.0f, angleY_, 0.0f));
}

void Boss::AttackSlash(const std::string& actionName)
{
	auto& param = GetActionParam(actionName);
	curAttackPower_ = param.attackPower;
	curAttackPowerStamina_ = param.attackPowerStamina;
	SetColliderAttackArea(param.attackRadius);
	ResetMove();

	updateActionFunc_ = [this](void) {};

	if (actionName == NAME_SLASH_SLAMDOWN)
	{
		VECTOR effectPos = VAdd(transform_.pos, VScale(transform_.GetForward(), EFFECT_FORWARD_OFFSET + 50.0));
		effectPos.y = 2.5f;

		SceneManager::GetInstance().GetEffect()->Play(
			EffectController::EFFECT_TYPE::SLAM_DOWN, effectPos
			, 1.25f, 32.5f, VGet(0.0f, angleY_, 0.0f));
	}
}

void Boss::PlayAnimation(Boss::ANIMATION_TYPE animationType, bool isLoop, float playPoint, bool isReStart, bool isReversePlay)
{
	int type = static_cast<int>(animationType);

	if (isReStart && GetAnimationType() == animationType)
	{
		actionPattern_->GetAnimation()->ReStart();
	}

	// 指定したアニメーションが割り当てられているとき、処理終了
	if (type == actionPattern_->GetAnimation()->GetPlayType()) { return; }

	actionPattern_->GetAnimation()->Play(type, isLoop, playPoint, isReversePlay);
}

Boss::ANIMATION_TYPE Boss::GetAnimationType(void) const
{
	int actionName = actionPattern_->GetAnimation()->GetPlayType();
	if (actionName < 0 || actionName >= static_cast<int>(ANIMATION_TYPE::MAX))
	{
#ifdef _DEBUG
		OutputDebugString("\nボスのアニメーションの種類が取得できませんでした\n");
#endif
		return ANIMATION_TYPE::NONE;
	}

	return static_cast<ANIMATION_TYPE>(actionName);
}

void Boss::ActiveAction(const std::string& actionName)
{
	// 指定した行動が割り当てられているとき、処理終了
	if (actionName == actionPattern_->GetAction()->GetCurActionName()
		&& !actionPattern_->GetAction()->IsActionEnd()) { return; }

	actionPattern_->GetAction()->Active(actionName);
}