#include "Stage.h"
#include <DxLib.h>
#include "../../Utility/UtilityMath.h"
#include "../../Manager/SceneManager.h"
#include "../../Manager/ResourceManager.h"
#include "Character/Player.h"
#include "../Collider/ColliderBase.h"
#include "../Collider/ColliderModel.h"
#include "../Common/Transform.h"

namespace
{
	constexpr float STAGE_MIN_X = -700.0f;
	constexpr float STAGE_MAX_X = 700.0f;
	constexpr float STAGE_MIN_Z = -700.0f;
	constexpr float STAGE_MAX_Z = 700.0f;
	constexpr float STAGE_VIEW_POS_Y = 20.0f;

	constexpr float MODEL_SCALE = 0.85f;
	constexpr float LOCAL_ROT_Y = 0.0f;
	constexpr VECTOR MODEL_POSITION = { 0.0f, 2.5f, 0.0f };

	// XZ平面の四角形を線で描く
	void DrawBoxLines(float minX, float maxX, float minZ, float maxZ, float y, unsigned int color)
	{
		DrawLine3D(VGet(minX, y, minZ), VGet(maxX, y, minZ), color);
		DrawLine3D(VGet(maxX, y, minZ), VGet(maxX, y, maxZ), color);
		DrawLine3D(VGet(maxX, y, maxZ), VGet(minX, y, maxZ), color);
		DrawLine3D(VGet(minX, y, maxZ), VGet(minX, y, minZ), color);
	}
};

Stage::Stage(std::unique_ptr<Player>& player)
	: player_(player)
{
}

void Stage::Load(void)
{
	// 非同期ロード中は元リソースの読み込み予約のみ行う
	auto& res = ResourceManager::GetInstance();
	res.LoadHandleId(ResourceManager::SRC::MODEL_STAGE);
	res.LoadHandleId(ResourceManager::SRC::MODEL_STAGE_COLLISION);
}

void Stage::InitTransform(void)
{
	// 非同期ロード完了後にモデルハンドルを複製する
	auto& res = ResourceManager::GetInstance();
	transform_.SetModel(res.LoadModelDuplicate(ResourceManager::SRC::MODEL_STAGE));
	collisionTransform_.SetModel(res.LoadModelDuplicate(ResourceManager::SRC::MODEL_STAGE_COLLISION));

    transform_.InitTransform(MODEL_SCALE
        , Quaternion::Identity(), Quaternion::AngleAxis(UtilityMath::Deg2Rad(LOCAL_ROT_Y), UtilityMath::AXIS_Y)
        , MODEL_POSITION);

    collisionTransform_.InitTransform(MODEL_SCALE
        , Quaternion::Identity(), Quaternion::AngleAxis(UtilityMath::Deg2Rad(LOCAL_ROT_Y), UtilityMath::AXIS_Y)
		, MODEL_POSITION);
}

void Stage::InitCollider(void)
{
	MV1SetupCollInfo(collisionTransform_.modelId);

	ColliderModel* colModel = new ColliderModel(ColliderBase::TAG::STAGE, &collisionTransform_);

	// 移動できる範囲
	colModel->SetBoundsXZ(STAGE_MIN_X, STAGE_MAX_X, STAGE_MIN_Z, STAGE_MIN_Z);

	ownColliders_.emplace(0, colModel);
}

void Stage::InitAnimation(void)
{
}

void Stage::InitPost(void)
{
}

void Stage::Update(void)
{
}

void Stage::DrawCollision(void)
{
	if (collisionTransform_.modelId != -1)
	{
		MV1DrawModel(collisionTransform_.modelId);
	}
}

void Stage::DrawLate(void)
{
#ifdef _DEBUG
    if (SceneManager::GetInstance().GetIsDebugMode())
    {
        MV1DrawModel(collisionTransform_.modelId);

		const ColliderModel* col = dynamic_cast<const ColliderModel*>(GetOwnCollider(0));
        if (col != nullptr && col->GetBoundsXZ().isValid)
        {
            const auto& b = col->GetBoundsXZ();
            const float y = 5.0f;           // 床の高さに合わせる
            const float margin = 18.0f;     // キャラの半径(PlayerData.csvの値)

            // 赤: 設定した範囲 / 緑: 半径を引いた、実際に動ける範囲
            DrawBoxLines(b.minX, b.maxX, b.minZ, b.maxZ, y, GetColor(255, 0, 0));
            DrawBoxLines(b.minX + margin, b.maxX - margin
                       , b.minZ + margin, b.maxZ - margin, y, GetColor(0, 255, 0));
        }
    }
#endif
}