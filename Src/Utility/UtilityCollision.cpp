#include "UtilityCollision.h"
#include <DxLib.h>
#include "../Common/Vector2.h"
#include "UtilityMath.h"
#include "../Object/Collider/ColliderSphere.h"
#include "../Object/Collider/ColliderCapsule.h"


bool UtilityCollision::IsHitBoxToBox(const Vector2& pos1, const Vector2& size1, const Vector2& pos2, const Vector2& size2)
{
	/*　2D矩形当たり判定処理　*/
	bool isX = (pos1.x < (pos2.x + size2.x)) && ((pos1.x + size1.x) > pos2.x);
	bool isY = (pos1.y < (pos2.y + size2.y)) && ((pos1.y + size1.y) > pos2.y);

	return (isX && isY);
}
bool UtilityCollision::IsHitBoxToBox(const VECTOR& pos1, const VECTOR& size1, const VECTOR& pos2, const VECTOR& size2)
{
	/*　3D矩形当たり判定処理　*/

	bool isX = (pos1.x < (pos2.x + size2.x)) && ((pos1.x + size1.x) > size2.x);
	bool isY = (pos1.y < (pos2.y + size2.y)) && ((pos1.y + size1.y) > size2.y);
	bool isZ = (pos1.z < (pos2.z + size2.z)) && ((pos1.z + size1.z) > size2.z);

	return (isX && isY && isZ);
}

bool UtilityCollision::IsHitCircleCollision2D(const Vector2& pos1, float capsuleRadius1, const Vector2& pos2, float capsuleRadius2)
{
	/*　2D円形当たり判定処理　*/

	// 両者の座標の距離を取得
	Vector2 dis = pos1;
	dis.x -= pos2.x;
	dis.y -= pos2.y;


	float midPos = static_cast<float>((dis.x * dis.x) + (dis.y * dis.y));
	float rad = (capsuleRadius1 + capsuleRadius2); // 両者の半径

	// 両者の距離が半径よりも短い時、true
	return (midPos <= (rad * rad));
}

bool UtilityCollision::IsHitSphereToSphere(const VECTOR& pos1, float capsuleRadius1,
	                                       const VECTOR& pos2, float capsuleRadius2)
{
	/*　3D円形同士の当たり判定処理　*/

	// 両者の座標の距離を取得
	VECTOR dis = pos1;

	// 座標を減算
	dis = VSub(dis, pos2);


	// ベクトル間の長さ
	float length = ((dis.x * dis.x) + (dis.y * dis.y) + (dis.z * dis.z));

	// 両者の半径
	float rad = (capsuleRadius1 + capsuleRadius2);

	// 両者の距離が半径よりも短い時、true
	return (length <= (rad * rad));
}

bool UtilityCollision::IsHitSphereToCapsule(const VECTOR& spherePos, float sphereRadius,
	                                        const VECTOR& capTopPos1, const VECTOR& capBottomPos2, float capRadius)
{
	/*　球体とカプセルの当たり判定　*/

	// 当たり判定半径が0の場合、false
	if (sphereRadius <= 0.0f || capRadius <= 0.0f) { return false; }

	bool ret = false;

	// カプセル球体の中心を繋ぐベクトル
	VECTOR cap1to2 = VSub(capBottomPos2, capTopPos1);

	// ベクトルを正規化
	VECTOR cap1to2ENor = VNorm(cap1to2);


	// カプセル繋ぎの単位ベクトルと、
	// そのベクトル元から球体へのベクトルの内積を取る
	float dot = VDot(cap1to2ENor, VSub(spherePos, capTopPos1));

	// 内積で求めた射影距離を使って、カプセル繋ぎ上の座標を取る
	VECTOR capRidePos = VAdd(capTopPos1, VScale(cap1to2ENor, dot));

	// カプセル繋ぎのベクトルの長さを取る
	float len = static_cast<float>(UtilityMath::Magnitude(cap1to2));

	// 球体がカプセル繋ぎ上にいるか判別するため、比率を取る
	float rate = (dot / len);

	VECTOR centerPos;


	// 球体の位置が３エリアに分割されたカプセル形状のどこにいるか判別
	if (rate > 0.0f && rate <= 1.0f)
	{
		// ①球体がカプセル繋ぎ上にいる
		centerPos = VAdd(capTopPos1, VScale(cap1to2ENor, dot));
	}
	else if (rate > 1.0f)
	{
		// ②球体がカプセルの終点側にいる
		centerPos = capBottomPos2;
	}
	else if (rate < 0.0f)
	{
		// ③球体がカプセルの始点側にいる
		centerPos = capTopPos1;
	}
	else
	{
		// ここにきてはいけない
		return false;
	}

	// 球体同士の当たり判定
	if (IsHitSphereToSphere(centerPos, capRadius, spherePos, sphereRadius))
	{
		ret = true;
	}

	return ret;
}
bool UtilityCollision::IsHitSphereToCapsule(const ColliderSphere& sphere, const ColliderCapsule& capsule)
{
	if (sphere.GetRadius() <= 0.0f || capsule.GetRadius() <= 0.0f)
	{
		// 半径が0以下の時、false
		return false;
	}

	return (IsHitSphereToCapsule(sphere.GetPos(), sphere.GetRadius()
		, capsule.GetPosTop(), capsule.GetPosDown(), capsule.GetRadius()));
}

bool UtilityCollision::IsHitCapsuleToCapsule(const VECTOR& capsuleTop1, const VECTOR& capBottom1, float capsuleRadius1,
	                                         const VECTOR& capsuleTop2, const VECTOR& capBottom2, float capsuleRadius2)
{
	bool ret = false;

	// 最短距離
	VECTOR near1, near2;

	float dis = _CapPointBitween(
		capsuleTop1, capBottom1, near1,
		capsuleTop2, capBottom2, near2);

	// カプセルの最短距離が半径の合計以下の時、衝突
	if (dis <= (capsuleRadius1 + capsuleRadius2))
	{
		ret = true;
	}
	return ret;
}
bool UtilityCollision::IsHitCapsuleToCapsule(const ColliderCapsule& capsule1, const ColliderCapsule& capsule2)
{
	if (capsule1.GetRadius() <= 0.0f || capsule2.GetRadius() <= 0.0f)
	{
		// 半径が0以下の時、false
		return false;
	}

	return IsHitCapsuleToCapsule(capsule1.GetPosTop(), capsule1.GetPosDown(), capsule1.GetRadius()
		, capsule2.GetPosTop(), capsule2.GetPosDown(), capsule2.GetRadius());
}

void UtilityCollision::CollisionsReflectXZ(VECTOR& targetPos1, float targetRad1, VECTOR& targetPos2, float targetRad2)
{
	VECTOR target1XZ = { targetPos1.x, 0.0f, targetPos1.z };
	VECTOR target2XZ = { targetPos2.x, 0.0f, targetPos2.z };;
	// 反発方向
	VECTOR target1RefDir = VNorm(VSub(target2XZ, target1XZ));
	VECTOR target2RefDir = VNorm(VSub(target1XZ, target2XZ));

	// オブジェクト間の距離
	float size = VSize(VSub(target1XZ, target2XZ));

	float offset = ((targetRad1 + targetRad2) - abs(size));

	// 両者を均等に反発させる
	target1XZ = VAdd(target1XZ, VScale(target1RefDir, (offset / 2)));
	target2XZ = VAdd(target2XZ, VScale(target2RefDir, (offset / 2)));

	// 位置を反映
	targetPos1 = { target1XZ.x, targetPos1.y, target1XZ.z };
	targetPos2 = { target2XZ.x, targetPos2.y, target2XZ.z };
}
VECTOR UtilityCollision::CollisionReflectXZ(float targetPosY, const VECTOR& fromPos, float fromRad, const VECTOR& toPos, float toRad)
{
	VECTOR ret = UtilityMath::VECTOR_ZERO;

	// オブジェクト間の距離
	VECTOR diff = VSub(fromPos, toPos);
	diff.y = 0.0f;

	// 反発方向
	VECTOR refDir = VNorm(diff);

	float size = VSize(diff);
	/*
	// 反発する値(オブジェクト同士の半径-距離)
	float offset = ((fromRad + toRad) - size)	;

	if (offset > 0.0f)
	{
		// 横反発方向を正規化
		VECTOR refDirXZ = VNorm(diff);
		ret = VScale(refDirXZ, offset);
		ret.y = 0.0f;
	}*/

	// 反発後の位置を割り当て
	ret = VAdd(refDir, ret);
	ret.y = targetPosY;

	return ret;
}

float UtilityCollision::_CapPointBitween(const VECTOR& capsuleTop1, const VECTOR& capBottom1, VECTOR& capCtc1,
	                                     const VECTOR& capsuleTop2, const VECTOR& capBottom2, VECTOR& capCtc2)
{
	/* カプセル同士の最短距離計算 */

	// ゼロ除算・縮退判定用の微小値
	constexpr float EPSILON = 1e-6f;

	// 各カプセルの始点(Top)から終点(Bottom)への方向ベクトル
	VECTOR capVec1 = VSub(capBottom1, capsuleTop1);
	VECTOR capVec2 = VSub(capBottom2, capsuleTop2);

	// カプセル2の始点からカプセル1の始点へ向かうベクトル
	VECTOR r = VSub(capsuleTop1, capsuleTop2);

	// 各線分の長さの2乗と内積
	float capLine1 = VDot(capVec1, capVec1);
	float capLine2 = VDot(capVec2, capVec2);
	float f = VDot(capVec2, r);

	float start = 0.0f;
	float term = 0.0f;

	// 両方の線分が点に縮退している場合
	if (capLine1 <= EPSILON && capLine2 <= EPSILON)
	{
		start = 0.0f;
		term = 0.0f;
		capCtc1 = capsuleTop1;
		capCtc2 = capsuleTop2;
		return VSize(VSub(capCtc1, capCtc2));
	}

	// 線分1のみが点に縮退している場合
	if (capLine1 <= EPSILON)
	{
		start = 0.0f;
		// 線分2上で線分1(点)に最も近い位置を求める
		term = fmaxf(0.0f, fminf(1.0f, f / capLine2));
	}
	else
	{
		float c = VDot(capVec1, r);

		// 線分2のみが点に縮退している場合
		if (capLine2 <= EPSILON)
		{
			term = 0.0f;
			// 線分1上で線分2(点)に最も近い位置を求める
			start = fmaxf(0.0f, fminf(1.0f, -c / capLine1));
		}
		// 両方とも線分として長さを持つ通常時
		else
		{
			float b = VDot(capVec1, capVec2);
			float denom = (capLine1 * capLine2) - (b * b);

			// 2線分が平行でない場合は最短距離となるsを算出(平行時はs = 0.0fを仮置き)
			if (denom > EPSILON)
			{
				start = fmaxf(0.0f, fminf(1.0f, (b * f - c * capLine2) / denom));
			}
			else
			{
				start = 0.0f;
			}

			// 算出したsに対応する線分2上の位置tを算出
			term = (b * start + f) / capLine2;

			// termが[0, 1]の範囲外に出た場合は端にクランプし、sを再計算する
			if (term < 0.0f)
			{
				term = 0.0f;
				start = fmaxf(0.0f, fminf(1.0f, -c / capLine1));
			}
			else if (term > 1.0f)
			{
				term = 1.0f;
				start = fmaxf(0.0f, fminf(1.0f, (b - c) / capLine1));
			}
		}
	}

	// それぞれの線分上の最近接点を算出
	capCtc1 = VAdd(capsuleTop1, VScale(capVec1, start));
	capCtc2 = VAdd(capsuleTop2, VScale(capVec2, term));

	// 最近接点同士の距離を返す
	return VSize(VSub(capCtc1, capCtc2));
}