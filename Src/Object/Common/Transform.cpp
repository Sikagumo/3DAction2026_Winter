#include "Transform.h"
#include <DxLib.h>
#include "../../Utility/UtilityMath.h"
#include "../../Utility/MatrixUtility.h"

Transform::Transform(void)
	: scl(UtilityMath::VECTOR_ONE)
	, rot(UtilityMath::VECTOR_ZERO)
	, pos(UtilityMath::VECTOR_ZERO)
	, localPos(UtilityMath::VECTOR_ZERO)
	, prePos(UtilityMath::VECTOR_ZERO)
	, matScl(MGetIdent())
	, matRot(MGetIdent())
	, matPos(MGetIdent())
	, quaRot(Quaternion().Identity())
	, quaRotLocal(Quaternion().Identity())
{
}


void Transform::Update(void)
{
	// 大きさ
	matScl = MGetScale(scl);

	// 回転
	rot = quaRot.ToEuler();
	matRot = quaRot.ToMatrix();

	// 位置
	matPos = MGetTranslate(VAdd(pos, localPos));

	// 行列の合成
	MATRIX mat = MGetIdent();
	mat = MMult(mat, matScl);
	Quaternion q = quaRot.Mult(quaRotLocal);
	mat = MMult(mat, q.ToMatrix());
	mat = MMult(mat, matPos);

	// 行列をモデルに判定
	if (modelId != -1)
	{
		MV1SetMatrix(modelId, mat);
	}
}

void Transform::DrawModelDir(void)
{
#ifdef _DEBUG
	SetUseLighting(FALSE);
	const float DRAW_OFFSET = 65.0f;
	const float DRAW_OFFSET_LOCAL = 25.0f;
	const float DRAW_RADIUS = 10.0f;
	const float DRAW_RADIUS_LOCAL = 15.0f;
	const int DRAW_DIM = 10;
	const unsigned int SPEC_COLOR = 0x555555;
	VECTOR drawPos;
	unsigned int drawColor;

	// X軸
	drawPos = VAdd(pos, VScale(GetRight(), DRAW_OFFSET));
	drawColor = 0xaa0000;
	DrawSphere3D(drawPos, DRAW_RADIUS, DRAW_DIM, drawColor, SPEC_COLOR, true);
	DrawLine3D(pos, drawPos, drawColor);

	// Y軸
	drawPos = VAdd(pos, VScale(GetUp(), DRAW_OFFSET));
	drawColor = 0x00aa00;
	DrawSphere3D(drawPos, DRAW_RADIUS, DRAW_DIM, drawColor, SPEC_COLOR, true);
	DrawLine3D(pos, drawPos, drawColor);

	// Z軸
	drawPos = VAdd(pos, VScale(GetForward(), DRAW_OFFSET));
	drawColor = 0x0000aa;
	DrawSphere3D(drawPos, DRAW_RADIUS, DRAW_DIM, drawColor, SPEC_COLOR, true);
	DrawLine3D(pos, drawPos, drawColor);

	SetUseLighting(TRUE);
#endif
}

void Transform::SetModel(int modelHandleId)
{
	modelId = modelHandleId;
	Update();
}

void Transform::InitTransform(const VECTOR& scale, const Quaternion& rotation, const Quaternion& rotLocal
								, const VECTOR& position, const VECTOR& posLocal)
{
	scl = scale;
	quaRot = rotation;
	quaRotLocal = rotLocal;
	pos = position;
	localPos = posLocal;

	Update();
}

void Transform::InitTransform(float scaleNum, const Quaternion& rotation, const Quaternion& rotLocal
								, const VECTOR& pos, const VECTOR& posLocal)
{
	InitTransform({ scaleNum,scaleNum,scaleNum }, rotation, rotLocal, pos, posLocal);
}

void Transform::InitTransform(float scaleNum, const Quaternion& rotation, const Quaternion& rotationLocal)
{
	scl = VGet(scaleNum, scaleNum, scaleNum);
	quaRot = rotation;
	quaRotLocal = rotationLocal;

	Update();
}

void Transform::InitTransform(void)
{
	InitTransform(UtilityMath::VECTOR_ONE,
				  Quaternion::Identity(), Quaternion::Identity(),
				  UtilityMath::VECTOR_ZERO);
}

void Transform::Translate(const VECTOR& movePow)
{
	pos = VAdd(pos, movePow);
	Update();
}
void Transform::Translate(const VECTOR& dir, float movePow)
{
	// 正規化して移動
	VECTOR normDir = UtilityMath::VNormalize(dir);
	VECTOR moveVec = VScale(normDir, movePow);
	Translate(moveVec);
}

void Transform::Rotate(const Quaternion& rotation)
{
	quaRot = Quaternion::Mult(quaRot, rotation);
	Update();
}
void Transform::Rotate(const VECTOR& axis, float pow)
{
	Quaternion qua = Quaternion::AngleAxis(pow, axis);
	Rotate(qua);
}

void Transform::SetScale(float scale)
{
	scl = VGet(scale, scale, scale);
	Update();
}
void Transform::SetScale(float scaleX, float scaleY, float scaleZ)
{
	scl = VGet(scaleX, scaleY, scaleZ);
	Update();
}

VECTOR Transform::GetForward(void) const
{
	return GetDir(UtilityMath::DIR_FORWARD);
}

VECTOR Transform::GetBack(void) const
{
	return GetDir(UtilityMath::DIR_BACK);
}

VECTOR Transform::GetRight(void) const
{
	return GetDir(UtilityMath::DIR_RIGHT);
}

VECTOR Transform::GetLeft(void) const
{
	return GetDir(UtilityMath::DIR_LEFT);
}

VECTOR Transform::GetUp(void) const
{
	return GetDir(UtilityMath::DIR_UP);
}

VECTOR Transform::GetDown(void) const
{
	return GetDir(UtilityMath::DIR_DOWN);
}

VECTOR Transform::GetDir(const VECTOR& dir) const
{
	return quaRot.PosAxis(dir);
}

void Transform::GetScale(float scale)
{
	scl = VGet(scale, scale, scale);
}