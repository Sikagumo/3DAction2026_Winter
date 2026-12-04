#include "CharaBase.h"
#include "../../Action/ActionPatternController.h"
#include "../../Common/AnimationController.h"
#include "../../Action/ActionController.h"
#include "../../../Utility/Utilitymath.h"
#include "../../../Utility/UtilityCommon.h"
#include "../../../Manager/SceneManager.h"
#include "../../../Manager/ResourceManager.h"
#include "../../Collider/ColliderBase.h"
#include "../../Collider/ColliderLine.h"
#include "../../Collider/ColliderSphere.h"
#include "../../Collider/ColliderModel.h"
#include "../../Collider/ColliderCapsule.h"
#include "../../../Application.h"

namespace
{
	// 最大落下速度
	constexpr float MAX_FALL_SPEED = -30.0f;

	// 衝突時の押し戻し試行回数
	constexpr int CNT_TRY_COLLISION = 20;

	// 衝突時の押し戻し量
	constexpr float COLLISION_BACK_DIS = 0.5f;

	// 制限位置
	constexpr float LIMIT_POS_Y = -100.0f;

	// 影のマテリアルパラメータ
	constexpr COLOR_U8 SHADOW_COLOR_DIFFUSE = { 255, 255, 255, 255 };
	constexpr COLOR_U8 SHADOW_COLOR_SPACULER = { 0, 0, 0, 0 };
};

CharaBase::CharaBase(void)
	: ActorBase::ActorBase()
	, prevPos_(UtilityMath::VECTOR_ZERO)
	, moveDir_(UtilityMath::VECTOR_ZERO)
	, movePow_(UtilityMath::VECTOR_ZERO)
	, jumpPow_(UtilityMath::VECTOR_ZERO)
	, dodgePowXZ_(UtilityMath::VECTOR2F_ZERO)
	, sword_(Transform())
	, swordScabbard_(Transform())
{
}

CharaBase::~CharaBase(void)
{
}


void CharaBase::InitLoad(void)
{
	// 丸影画像
	shadowHandle_ = ResourceManager::GetInstance().LoadHandleId(ResourceManager::SRC::IMAGE_SHADOW);

	timeDrawingSword_ = 0.0f;

	// 各読み込み処理
	InitLoadPost();
}

void CharaBase::InitAnimation(void)
{
	if (transform_.modelId != -1)
	{
		actionPattern_ = std::make_unique<ActionPatternController>(transform_.modelId);
	}

	// 各アニメーション初期化
	InitAnimationPost();

	InitActionPost();
}

void CharaBase::Update(void)
{
	// 移動前座標を更新
	prevPos_ = transform_.pos;

	actionPattern_->Update();
	

	//functionAction_();

	// 各キャラクターごとの更新処理
	UpdateProcess();

	// Y軸制限
	if (transform_.pos.y < LIMIT_POS_Y)
	{
		transform_.pos.y = -(LIMIT_POS_Y);
	}

	if (actionPattern_->GetAction()->GetActionState() == ActionController::ACTION_STATE::END)
	{
		// 攻撃当たり判定初期化
		ResetColliderAttackArea();
	}

	timeInv_ = ((timeInv_ > 0.0f) ? (timeInv_ - SceneManager::GetInstance().GetDeltaTime()) : 0.0f);

	// 移動方向に応じた遅延回転
	DelayRotate();

	// 衝突判定前準備
	CollisionReserve();

	// 衝突判定
	Collision();

	// モデル制御更新
	transform_.Update();

	// アニメーション再生
	actionPattern_->UpdateAnimation();

	// 剣更新処理
	UpdateSwordParam();
}

void CharaBase::CalcGravityPow(void)
{
	// 重力方向
	VECTOR dirGravity = UtilityMath::DIR_DOWN;

	// 重力の強さ
	float gravityPow = Application::GRAVITY_MAX * SceneManager::GetInstance().GetDeltaTime();

	// 重力
	VECTOR gravity = VScale(dirGravity, gravityPow);
	jumpPow_ = VAdd(jumpPow_, gravity);

	// 重力制限	
	jumpPow_.y = ((jumpPow_.y < MAX_FALL_SPEED) ? MAX_FALL_SPEED : jumpPow_.y);
}

void CharaBase::Collision(void)
{
	// 移動処理
	transform_.pos = VAdd(transform_.pos, movePow_);

	CollisionCapsule();

	// ジャンプ量を加算
	transform_.pos = VAdd(transform_.pos, jumpPow_);

	// 衝突(重力)
	CollisionGravity();
}

void CharaBase::CollisionGravity(void)
{
	// 落下中しか判定しない
	if (!(VDot(UtilityMath::DIR_DOWN, jumpPow_) > 0.9f)) { return; }

	// 線分コライダ
	int lineType = static_cast<int>(COLLIDER_TYPE::LINE);

	// 線分コライダが無ければ処理を抜ける
	if (ownColliders_.count(lineType) == 0) { return; }

	// 線分コライダ情報
	ColliderLine* colliderLine_ =
		dynamic_cast<ColliderLine*>(ownColliders_.at(lineType));

	if (colliderLine_ == nullptr) { return; }

	// 線分の始点と終点を取得
	VECTOR start = colliderLine_->GetPosStart();
	VECTOR end = colliderLine_->GetPosEnd();

	// 登録されている衝突物を全てチェック
	for (const auto& hitCol : hitColliders_)
	{
		// ステージ以外は処理を飛ばす
		if (hitCol->GetTag() != ColliderBase::TAG::STAGE) { continue; }

		// 派生クラスへキャスト
		const ColliderModel* colliderModel =
			dynamic_cast<const ColliderModel*>(hitCol);

		if (colliderModel == nullptr) { continue; }

		// ステージモデル(地面)との衝突
		auto hits = MV1CollCheck_LineDim(
			colliderModel->GetFollow()->modelId, -1, start, end);

		for (int i = 0; i < hits.HitNum; i++)
		{
			auto hit = hits.Dim[i];

			// 除外フレームは無視する
			if (colliderModel->IsExcludeFrame(hit.FrameIndex)) { continue; }

			// 衝突地点から、少し上に移動
			if (transform_.pos.y < hit.HitPosition.y)
			{
				// 衝突物より、下側にいる場合のみ、位置を修正する
				transform_.pos = VAdd(hit.HitPosition, VScale(UtilityMath::DIR_UP, 1.0f));

				jumpPow_.y = 0.0f;
			}

			// ジャンプ判定
			isFall_ = false;
		}

		// 検出した地面ポリゴン情報の後始末
		MV1CollResultPolyDimTerminate(hits);
	}
	if (!isFall_)
	{
		// ジャンプリセット
		jumpPow_ = UtilityMath::VECTOR_ZERO;
	}
}


void CharaBase::CollisionCapsule(void)
{
	// カプセルコライダ
	int capsuleType = static_cast<int>(COLLIDER_TYPE::CAPSULE);

	// カプセルコライダが無ければ処理を抜ける
	if (ownColliders_.count(capsuleType) == 0) { return; }

	// カプセルコライダ情報
	ColliderCapsule * colliderCapsule = dynamic_cast<ColliderCapsule*>(ownColliders_.at(capsuleType));

	if (colliderCapsule == nullptr) { return; }

	// 登録されている衝突物を全てチェック
	for (const auto& hitCol : hitColliders_)
	{
		// モデル以外はスキップ
		if (hitCol->GetShape() != ColliderBase::SHAPE::MODEL) { continue; }

		// 派生クラスへキャスト
		const ColliderModel* colliderModel = dynamic_cast<const ColliderModel*>(hitCol);

		if (colliderModel == nullptr) { continue; }

		
		// 衝突するオブジェクトの全てのポリゴンを判定
		auto hits = MV1CollCheck_Capsule(colliderModel->GetFollow()->modelId, -1,
										 colliderCapsule->GetPosTop(), colliderCapsule->GetPosDown(),
										 colliderCapsule->GetRadius());
		
		// 衝突した複数のポリゴンと衝突回避するまで、
		// プレイヤーの位置を移動させる
		for (int i = 0; i < hits.HitNum; i++)
		{
			auto hit = hits.Dim[i];

			// 衝突したフレームが除外対象時、スキップ
			if (colliderModel->IsExcludeFrame(hit.FrameIndex)) { continue; }


			// 指定された回数と距離で三角形の法線方向に押し戻す
			transform_.pos = colliderCapsule->GetPosPushBackAlongNormal(hit, CNT_TRY_COLLISION, COLLISION_BACK_DIS);

			/*
			// 地面と異なり、衝突回避位置が不明なため、何度か移動させる
			// この時、移動させる方向は、移動前座標に向いた方向であったり、
			// 衝突したポリゴンの法線方向だったりする
			for (int tryCnt = 0; tryCnt < CNT_TRY_COLLISION; tryCnt++)
			{
				// 再度、モデル全体と衝突検出するには、効率が悪過ぎるので、
				// 最初の衝突判定で検出した衝突ポリゴン1枚と衝突判定を取る
				int pHit = HitCheck_Capsule_Triangle(colliderCapsule->GetPosTop(), colliderCapsule->GetPosDown(),
													 colliderCapsule->GetRadius(),
													 hit.Position[0], hit.Position[1], hit.Position[2]);

				if (pHit)
				{
					// 法線の方向にちょっとだけ移動させる
					transform_.pos = VAdd(transform_.pos, VScale(hit.Normal, COLLISION_BACK_DIS));

					continue;
				}
				break;
			}*/
		}

		// 検出した地面ポリゴン情報の後始末
		MV1CollResultPolyDimTerminate(hits);
	}
}

void CharaBase::DrawLate(void)
{
	/*　前描画　*/

	// 丸影の描画
	DrawShadowRound();
}
void CharaBase::DrawShadowRound(void)
{
	/* 丸影 */
	const float SHADOW_HEIGHT = 700.0f;
	const float SHADOW_SIZE = 50.0f;
	MV1_COLL_RESULT_POLY_DIM HitResDim;
	MV1_COLL_RESULT_POLY* HitRes;
	VERTEX3D Vertex[3] = {};
	VECTOR SlideVec;

	// ライティングを無効にする
	SetUseLighting(FALSE);

	// Ｚバッファを有効にする
	SetUseZBuffer3D(TRUE);

	// テクスチャアドレスモードを CLAMP にする( テクスチャの端より先は端のドットが延々続く )
	SetTextureAddressMode(DX_TEXADDRESS_CLAMP);

	for (auto& col : hitColliders_)
	{
		// 影を落とすモデルの数だけ繰り返し
		if (col->GetShape() != ColliderBase::SHAPE::MODEL) { continue; }

		// プレイヤーの直下に存在する地面のポリゴンを取得
		HitResDim = MV1CollCheck_Capsule(col->GetFollow()->modelId, -1, transform_.pos,
										 VAdd(transform_.pos, VGet(0.0f, -SHADOW_HEIGHT, 0.0f)),
										 SHADOW_SIZE);

		// 頂点データで変化が無い部分をセット
		Vertex[0].dif = SHADOW_COLOR_DIFFUSE;
		Vertex[0].spc = SHADOW_COLOR_SPACULER;
		Vertex[0].su = 0.0f;
		Vertex[0].sv = 0.0f;
		Vertex[1] = Vertex[0];
		Vertex[2] = Vertex[0];

		// 球の直下に存在するポリゴンの数だけ繰り返し
		HitRes = HitResDim.Dim;
		for (int i = 0; i < HitResDim.HitNum; i++, HitRes++)
		{
			// ポリゴンの座標は地面ポリゴンの座標
			Vertex[0].pos = HitRes->Position[0];
			Vertex[1].pos = HitRes->Position[1];
			Vertex[2].pos = HitRes->Position[2];

			// ちょっと持ち上げて重ならないようにする
			SlideVec = VScale(HitRes->Normal, 0.5f);
			Vertex[0].pos = VAdd(Vertex[0].pos, SlideVec);
			Vertex[1].pos = VAdd(Vertex[1].pos, SlideVec);
			Vertex[2].pos = VAdd(Vertex[2].pos, SlideVec);

			// ポリゴンの不透明度を設定する
			Vertex[0].dif.a = 0;
			Vertex[1].dif.a = 0;
			Vertex[2].dif.a = 0;
			if (HitRes->Position[0].y > transform_.pos.y - SHADOW_HEIGHT)
				Vertex[0].dif.a = static_cast<BYTE>(128 * (1.0f - fabs(HitRes->Position[0].y - transform_.pos.y) / SHADOW_HEIGHT));

			if (HitRes->Position[1].y > transform_.pos.y - SHADOW_HEIGHT)
				Vertex[1].dif.a = static_cast<BYTE>(128 * (1.0f - fabs(HitRes->Position[1].y - transform_.pos.y) / SHADOW_HEIGHT));

			if (HitRes->Position[2].y > transform_.pos.y - SHADOW_HEIGHT)
				Vertex[2].dif.a = static_cast<BYTE>(128 * (1.0f - fabs(HitRes->Position[2].y - transform_.pos.y) / SHADOW_HEIGHT));

			// ＵＶ値は地面ポリゴンとキャラクターの相対座標から割り出す
			Vertex[0].u = (HitRes->Position[0].x - transform_.pos.x) / (SHADOW_SIZE * 2.0f) + 0.5f;
			Vertex[0].v = (HitRes->Position[0].z - transform_.pos.z) / (SHADOW_SIZE * 2.0f) + 0.5f;
			Vertex[1].u = (HitRes->Position[1].x - transform_.pos.x) / (SHADOW_SIZE * 2.0f) + 0.5f;
			Vertex[1].v = (HitRes->Position[1].z - transform_.pos.z) / (SHADOW_SIZE * 2.0f) + 0.5f;
			Vertex[2].u = (HitRes->Position[2].x - transform_.pos.x) / (SHADOW_SIZE * 2.0f) + 0.5f;
			Vertex[2].v = (HitRes->Position[2].z - transform_.pos.z) / (SHADOW_SIZE * 2.0f) + 0.5f;

			// 影ポリゴンを描画
			DrawPolygon3D(Vertex, 1, shadowHandle_, TRUE);
		}

		// 検出した地面ポリゴン情報の後始末
		MV1CollResultPolyDimTerminate(HitResDim);
	}

	// ライティングを有効にする
	SetUseLighting(TRUE);

	// Ｚバッファを無効にする
	SetUseZBuffer3D(FALSE);
}

void CharaBase::SetColliderAttackArea(float radius)
{
	const int TYPE_ATTACK_AREA = static_cast<int>(COLLIDER_TYPE::ATTACK_AREA);
	const auto it = ownColliders_.find(TYPE_ATTACK_AREA);
	if (it == ownColliders_.end())
	{
#ifdef _DEBUG
		OutputDebugString("\n攻撃範囲の当たり判定が登録されていません\n");
#endif
		return;
	}

	// 攻撃位置調整
	ColliderCapsule& capsule = dynamic_cast<ColliderCapsule&>(*ownColliders_.at(TYPE_ATTACK_AREA));

	// 半径割り当て
	capsule.SetRadius(radius);
}

void CharaBase::ResetColliderAttackArea(void)
{
	constexpr int TYPE_ATTACK_AREA = static_cast<int>(COLLIDER_TYPE::ATTACK_AREA);
	const auto it = ownColliders_.find(TYPE_ATTACK_AREA);
	if (it == ownColliders_.end())
	{
#ifdef _DEBUG
		OutputDebugString("\n攻撃範囲の当たり判定が登録されていません\n");
#endif
		return;
	}

	// 攻撃位置調整
	ColliderCapsule& capsule = dynamic_cast<ColliderCapsule&> (*ownColliders_.at(TYPE_ATTACK_AREA));

	if (capsule.GetRadius() <= 0.0f) { return; }

	curAttackPower_ = 0;

	capsule.SetRadius(0.0f);
}

void CharaBase::ChangeUpdateAction(int actionType)
{
	const auto it = functionActionMap_.find(actionType);
	if (it == functionActionMap_.end())
	{
#ifdef _DEBUG
		OutputDebugString("\n行動が登録されていません\n");
#endif
		return;
	}

	// 行動登録
	functionAction_ = it->second;
}

void CharaBase::DrawPre(void)
{
	if (SceneManager::GetInstance().GetIsDebugMode())
	{
		// モデル向き描画
		transform_.DrawModelDir();
	}
}

void CharaBase::DelayRotate(void)
{
	// 移動方向がない場合は処理終了
	if (UtilityMath::EqualsVZero(moveDir_)) { return; }

	// 移動方向から回転に変換する
	Quaternion goalRot = Quaternion::LookRotation(moveDir_);

	// 回転の補間
	transform_.quaRot =
		Quaternion::Slerp(transform_.quaRot, goalRot, 0.2f);
}

void CharaBase::ResetMove(void)
{
	movePow_ = UtilityMath::VECTOR_ZERO;

	timeMove_ = 0.0f;
	moveSpeed_ = 0.0f;
}

void CharaBase::ProcessDodge(void)
{
	constexpr float DODGE_TERM_MAX = 0.875f;

	if (UtilityMath::EqualsVZero(dodgePowXZ_)) { return; }

	float term = UtilityCommon::EaseInOutQuart((timeDodge_ / timeDodgeMax_));
	if (term < DODGE_TERM_MAX)
	{
		// 経過時間を補正値に割り当て
		timeDodge_ += SceneManager::GetInstance().GetDeltaTime();
		float power = (term - termDodge_);
		termDodge_ = term;

		// 瞬発的な回避量を位置に加算
		VECTOR dodgePow = { dodgePowXZ_.x, 0.0f, dodgePowXZ_.y };
		dodgePow = VScale(dodgePow, power);
		transform_.pos = VAdd(transform_.pos, dodgePow);
	}
	else if (!UtilityMath::EqualsVZero(dodgePowXZ_))
	{
		timeDodge_ = timeDodgeMax_;
		dodgePowXZ_ = UtilityMath::VECTOR2F_ZERO;
	}
}