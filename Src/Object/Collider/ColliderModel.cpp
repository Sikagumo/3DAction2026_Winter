#include "ColliderBase.h"
#include "../Common/Transform.h"
#include <string>
#include <vector>
#include <algorithm>
#include <cfloat>
#include "ColliderModel.h"


ColliderModel::ColliderModel(TAG tag, const Transform* follow)
	: ColliderBase(SHAPE::MODEL, tag, follow)
{
}

void ColliderModel::AddExcludeFrameIds(const std::string& name)
{
	// フレーム数を取得
	int num = MV1GetFrameNum(follow_->modelId);
	for (int i = 0; i < num; i++)
	{
		// フレーム名称を取得
		std::string frameName = MV1GetFrameName(follow_->modelId, i);

		if (frameName.find(name) != std::string::npos)
		{
			// 除外フレームに追加(ホワイトリスト)
			excludeFrameIds_.emplace_back(i);
		}
	}
}

void ColliderModel::ClearExcludeFrame(void)
{
	excludeFrameIds_.clear();
}

bool ColliderModel::IsExcludeFrame(int frameIdx) const
{
	// 除外判定
	if (std::find(excludeFrameIds_.begin(),
		excludeFrameIds_.end(), frameIdx) != excludeFrameIds_.end())
	{
		// 除外に該当する
		return true;
	}
	return false;
}

void ColliderModel::AddTargetFrameIds(const std::string& name)
{
	// フレーム数を取得
	int num = MV1GetFrameNum(follow_->modelId);
	for (int i = 1; i < num; i++)
	{
		// フレーム名称を除外
		std::string frameName = MV1GetFrameName(follow_->modelId, i);
		if (frameName.find(name) != std::string::npos)
		{
			continue;
		}
		// 対象フレームに追加(ブラックリスト)
		targetFrameIds_.emplace_back(i);
	}
}

void ColliderModel::ClearTargetFrame(void)
{
	targetFrameIds_.clear();
}

bool ColliderModel::IsTargetFrame(int frameIdx) const
{
	// 割り当て判定
	if (std::find(targetFrameIds_.begin(),
		targetFrameIds_.end(), frameIdx) == targetFrameIds_.end())
	{
		// 対象に該当する
		return true;
	}
	return false;
}

MV1_COLL_RESULT_POLY ColliderModel::GetNearestHitPolyLine(const VECTOR& start, const VECTOR& end, bool isExclude, bool isTarget) const
{
	// 線分で衝突判定
	auto hits = MV1CollCheck_LineDim(
		follow_->modelId,
		-1,
		start,
		end
	);

	// 追従対象に一番近い衝突点を探す
	bool isCollision = false;
	MV1_COLL_RESULT_POLY hitPoly = {};
	double minDist = DBL_MAX;

	for (int i = 0; i < hits.HitNum; i++)
	{
		const auto& hit = hits.Dim[i];

		if (isExclude)
		{
			// 除外フレームは無視する
			if (IsExcludeFrame(hit.FrameIndex)) { continue; }

			// 対象フレームは無視する
			if (!IsTargetFrame(hit.FrameIndex)) { continue; }
		}

		// 衝突判定
		isCollision = true;

		// 距離判定
		float dist = VSize(VSub(hit.HitPosition, start));

		if (minDist > dist)
		{
			// 追従対象に一番近い衝突点を優先
			minDist = dist;
			hitPoly = hit;
		}
	}

	// 検出した地面ポリゴン情報の後始末
	MV1CollResultPolyDimTerminate(hits);

	return hitPoly;
}

void ColliderModel::CalcBoundsXZ(void)
{
	const int modelId = follow_->modelId;
	const int meshNum = MV1GetMeshNum(modelId);
	if (meshNum <= 0) { return; }

	// モデルのワールド行列(スケール・位置・回転)
	const MATRIX mat = MV1GetMatrix(modelId);

	float minX = FLT_MAX, maxX = -FLT_MAX;
	float minZ = FLT_MAX, maxZ = -FLT_MAX;

	for (int i = 0; i < meshNum; i++)
	{
		// メッシュのローカルAABB
		const VECTOR low = MV1GetMeshMinPosition(modelId, i);
		const VECTOR high = MV1GetMeshMaxPosition(modelId, i);

		// 8頂点をワールドへ変換して境界を更新
		for (int col = 0; col < 8; col++)
		{
			const VECTOR corner = VGet((col & 1) ? high.x : low.x,
				(col & 2) ? high.y : low.y,
				(col & 4) ? high.z : low.z);

			const VECTOR width = VTransform(corner, mat);
			
			minX = min(minX, width.x);
			maxX = max(maxX, width.x);
			minZ = min(minZ, width.z);
			maxZ = max(maxZ, width.z);
		}
	}
	boundsXZ_ = { minX, maxX, minZ, maxZ, true };
}

void ColliderModel::SetBoundsXZ(float minX, float maxX, float minZ, float maxZ)
{
	boundsXZ_ = { minX, maxX, minZ, maxZ, true };
}

VECTOR ColliderModel::ClampXZ(const VECTOR& pos, float margin) const
{
	if (!boundsXZ_.isValid) { return pos; }

	const float loX = boundsXZ_.minX + margin, hiX = boundsXZ_.maxX - margin;
	const float loZ = boundsXZ_.minZ + margin, hiZ = boundsXZ_.maxZ - margin;

	// 範囲が狭すぎる設定のときは、中央に固定せず制限しない
	if (loX > hiX || loZ > hiZ) { return pos; }

	VECTOR ret = pos;
	ret.x = std::clamp(pos.x, loX, hiX);
	ret.z = std::clamp(pos.z, loZ, hiZ);
	return ret;
}