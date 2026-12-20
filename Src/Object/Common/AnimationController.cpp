#include "../../Manager/SceneManager.h"
#include <DxLib.h>
#include <string>
#include <cassert>
#include <algorithm>
#include "AnimationController.h"

namespace
{
	constexpr const char* NAME_MIXAMO_ROOT_FRAME = "mixamorig:Hips";

	VECTOR LerpVector(const VECTOR& aVec, const VECTOR& bVec, float term)
	{
		return VGet(aVec.x + (bVec.x - aVec.x) * term
			, aVec.y + (bVec.y - aVec.y) * term
			, aVec.z + (bVec.z - aVec.z) * term);
	}
}

AnimationController::AnimationController(int modelId)
	: modelId_(modelId)
{
	// 名前から現在のフレーム番号を検索して取得する
	frameRootNum_ = MV1SearchFrame(modelId, NAME_MIXAMO_ROOT_FRAME);
}

AnimationController::~AnimationController(void)
{
	Release();
}

AnimationController::Animation AnimationController::CreateAnimation(
	ANIMATION_TYPE type, int modelId, int animationIndex, float speed)
{
	Animation animation;
	animation.type = type;
	animation.modelId = modelId;
	animation.animationIndex = animationIndex;
	animation.speed = speed;
	return animation;
}

void AnimationController::Add(int type, const Animation& animation)
{
	if (animations_.count(type) == 0)
	{
		// 動的配列に追加
		animations_.emplace(type, animation);
	}
}

void AnimationController::AddInternal(int type, float speed)
{
	// 内部のアニメーションの追加
	Add(type, CreateAnimation(ANIMATION_TYPE::INTERNAL, -1, type, speed));
}
void AnimationController::AddInternal(int type, const VECTOR& localPos, float speed)
{
	// 内部のアニメーションの追加
	auto animation = CreateAnimation(ANIMATION_TYPE::INTERNAL, -1, type, speed);
	animation.isInPlace = true;
	animation.inPlaceLocalPos = localPos;
	animation.inPlaceLocalPosEnd = localPos;
	Add(type, animation);
}

void AnimationController::AddExternal(int type, int handle, float speed)
{
	// 外部のアニメーションの追加
	Add(type, CreateAnimation(ANIMATION_TYPE::EXTERNAL, handle, 0, speed));
}
void AnimationController::AddExternal(int type, int handle
									  , const VECTOR& localPos, float speed)
{
	// 外部のアニメーションの追加
	AddExternal(type, handle, localPos, localPos, speed);
}
void AnimationController::AddExternal(int type, int handle
									  , const VECTOR& localPos, const VECTOR& localPosEnd, float speed)
{
	// 外部のアニメーションの追加
	auto animation = CreateAnimation(ANIMATION_TYPE::EXTERNAL, handle, 0, speed);
	animation.isInPlace = true;
	animation.inPlaceLocalPos = localPos;
	animation.inPlaceLocalPosEnd = localPosEnd;
	Add(type, animation);
}

bool AnimationController::IsFindAnimation(int type) const
{
	const bool IS_FOUND = animations_.contains(type);

#ifdef _DEBUG
	if (!IS_FOUND) { OutputDebugString("\nアニメーションの情報がありません。\n"); }
#endif

	return IS_FOUND;
}

void AnimationController::Play(int type, bool isLoop, float playPoint, bool isReversePlay, float playSpeed, float blendTime)
{
	if (type == -1) { return; }

	auto it = animations_.find(type);
	if (it == animations_.end()) { return; }
	Animation& next = it->second;

	// 同じ種類・同じ方向は何もしない
	// (非ループで終了済みの場合も、終了したまま維持する。やり直しは ReStart())
	if (playType_ == type && next.isReversePlay == isReversePlay) { return; }

	// ブレンド中だった旧アニメーションを破棄
	if (prePlayType_ != -1)
	{
		DetachAnimation(animations_.at(prePlayType_));
		prePlayType_ = -1;
	}

	// 同じ種類で方向だけ切り替える場合は、自身をデタッチしてブレンド無しで付け直す
	if (playType_ == type)
	{
		DetachAnimation(next);
		playType_ = -1;
	}

	// ブレンド元(現在再生中)のルート位置を記録
	const int fromType = playType_;
	if (fromType != -1)
	{
		const Animation& from = animations_.at(fromType);
		if (from.isInPlace)
		{
			// 固定位置アニメの場合は、現在の進行位置
			preAnimationLocalPos_ = GetInPlaceProgressPos(from);
		}
		else
		{
			MATRIX curFrameMat = MV1GetFrameLocalMatrix(modelId_, frameRootNum_);
			preAnimationLocalPos_ = MGetTranslateElem(curFrameMat);
		}
	}

	// アタッチ(失敗時は状態を変えずに終了)
	if (!AttachAnimation(next)) { return; }

	// ---- 以降、状態の確定 ----
	prePlayType_ = fromType;
	playType_ = type;

	isLoop_ = isLoop;
	isStop_ = false;

	next.isReversePlay = isReversePlay;
	playSpeed_ = ((playSpeed >= 0.0f) ? playSpeed : next.speed);

	// ブレンド初期化
	blendTime_ = blendTime;
	curBlendTime_ = 0.0f;
	blendRate_ = ((fromType == -1) ? 1.0f : 0.0f);
	MV1SetAttachAnimBlendRate(modelId_, next.attachNo, blendRate_);

	// 開始位置(順再生:先頭 / 逆再生:末尾)。総時間の取得後に設定する
	next.step = std::clamp((isReversePlay ? (next.totalTime - playPoint) : playPoint)
		, 0.0f, next.totalTime);
	MV1SetAttachAnimTime(modelId_, next.attachNo, next.step);
}

void AnimationController::Update(void)
{
	// 経過時間の取得
	const float deltaTime = SceneManager::GetInstance().GetDeltaTime() * speedPlayBack_;

	// 一時停止中
	if (isStop_ && timeStop_ > 0.0f)
	{
		timeStop_ -= deltaTime;
		if (timeStop_ <= 0.0f) { isStop_ = false; }
		return;
	}

	if (playType_ == -1) { return; }

	Animation& curAnimation = animations_.at(playType_);

	UpdatePlayStep(curAnimation, deltaTime);
	UpdateBlend(curAnimation, deltaTime);

	// ルートフレームの上書きをリセット
	MV1ResetFrameUserLocalMatrix(modelId_, frameRootNum_);

	// ブレンド元(ブレンド終了済みなら nullptr)
	Animation* preAnimation = ((prePlayType_ != -1) ? &animations_.at(prePlayType_) : nullptr);

	if (curAnimation.isInPlace || (preAnimation != nullptr && preAnimation->isInPlace))
	{
		// 遷移前/遷移後アニメーションが固定の場合、アニメーション位置固定処理
		AnimationInPlace(preAnimation, curAnimation, blendRate_);
	}
}

void AnimationController::UpdatePlayStep(Animation& cur, float deltaTime)
{
	if (IsReachedEnd(cur))
	{
		// ループ:先頭に戻す / 非ループ:終了ポーズのまま止める
		if (isLoop_) { ReStart(); }
		return;
	}

	// 方向に応じて加算/減算し、範囲内に収める
	const float dir = (cur.isReversePlay ? -1.0f : 1.0f);
	cur.step = std::clamp(cur.step + deltaTime * playSpeed_ * dir, 0.0f, cur.totalTime);

	MV1SetAttachAnimTime(modelId_, cur.attachNo, cur.step);
}

void AnimationController::UpdateBlend(Animation& cur, float deltaTime)
{
	// ブレンド元が無ければ常に100%
	if (prePlayType_ == -1)
	{
		blendRate_ = 1.0f;
		return;
	}

	curBlendTime_ += deltaTime;
	blendRate_ = ((blendTime_ > 0.0f) ? std::clamp(curBlendTime_ / blendTime_, 0.0f, 1.0f) : 1.0f);

	Animation& pre = animations_.at(prePlayType_);
	MV1SetAttachAnimBlendRate(modelId_, pre.attachNo, (1.0f - blendRate_));
	MV1SetAttachAnimBlendRate(modelId_, cur.attachNo, blendRate_);

	// ブレンド終了時、前アニメーションを外す
	if (blendRate_ >= 1.0f)
	{
		DetachAnimation(pre);
		prePlayType_ = -1;
		MV1SetAttachAnimBlendRate(modelId_, cur.attachNo, 1.0f);
	}
}

void AnimationController::AnimationInPlace(Animation* preAnimation, Animation& curAnimation, float rate)
{
	rate = std::clamp(rate, 0.0f, 1.0f);

	const VECTOR preBase = preAnimationLocalPos_;
	VECTOR curBase = UtilityMath::VECTOR_ZERO;

	if (curAnimation.isInPlace)
	{
		// 再生進行度に応じて 開始位置 → 終了位置 へ移動した目標位置
		curBase = GetInPlaceProgressPos(curAnimation);
	}
	else
	{
		curBase = GetRawAnimationRootPos(curAnimation, preAnimation);

		// ブレンド率を元に戻す
		if (curAnimation.attachNo != -1)
		{
			MV1SetAttachAnimBlendRate(modelId_, curAnimation.attachNo, rate);
		}
		if (preAnimation != nullptr && preAnimation->attachNo != -1)
		{
			MV1SetAttachAnimBlendRate(modelId_, preAnimation->attachNo, (1.0f - rate));
		}
	}

	const VECTOR localPos = LerpVector(preBase, curBase, rate);

	// 大きさ・回転はモデル本来の値を使用し、移動値のみ差し替える
	const MATRIX mat = MV1GetFrameLocalMatrix(modelId_, frameRootNum_);
	MATRIX mix = MGetIdent();
	mix = MMult(mix, MGetScale(MGetSize(mat)));
	mix = MMult(mix, MGetRotElem(mat));
	mix = MMult(mix, MGetTranslate(localPos));

	MV1SetFrameUserLocalMatrix(modelId_, frameRootNum_, mix);
}

VECTOR AnimationController::GetRawAnimationRootPos(Animation& target, Animation* other)const
{
	if (target.attachNo != -1)
	{
		MV1SetAttachAnimBlendRate(modelId_, target.attachNo, 1.0f);
	}
	if (other->attachNo != -1)
	{
		MV1SetAttachAnimBlendRate(modelId_, other->attachNo, 0.0f);
	}

	MATRIX mat = MV1GetFrameLocalMatrix(modelId_, frameRootNum_);
	return MGetTranslateElem(mat);
}

VECTOR AnimationController::GetInPlaceProgressPos(const Animation& animation) const
{
	// 総再生時間が未取得の間は開始位置をそのまま返す
	if (animation.totalTime <= 0.0f) { return animation.inPlaceLocalPos; }

	const float rate = std::clamp(animation.step / animation.totalTime, 0.0f, 1.0f);
	return LerpVector(animation.inPlaceLocalPos, animation.inPlaceLocalPosEnd, rate);
}


void AnimationController::DrawDebug(void)
{
#ifdef _DEBUG
	if (playType_ == -1) { return; }
	auto& animation = animations_.at(playType_);

	// アニメーションの描画
	DrawFormatString(0,64,0xFF0000,"animationTime:%.2f, term : %.2f",animation.step, blendRate_);
#endif // _DEBUG
}

void AnimationController::Release(void)
{
	if (animations_.empty()) { return; }

	// ロードしたアニメーションを解放
	for (auto& [type, animation] : animations_)
	{
		// アニメーションをリセット
		MV1DetachAnim(modelId_, animation.attachNo);

		// パス読み込みでの外部アニメーション時
		if (animation.type == ANIMATION_TYPE::EXTERNAL &&
			animation.isLoadPath)
		{
			// アニメーション解放
			MV1DeleteModel(animation.modelId);
		}
	}

	// リスト解放
	animations_.clear();
}

void AnimationController::ReStart(void)
{
	if (playType_ == -1) { return; }

	auto& animation = animations_.at(playType_);

	// 再生位置を初期位置に戻す
	animation.step = (animation.isReversePlay ? animation.totalTime : 0.0f);
	isStop_ = false;

	// 即時反映(次の Update を待たずに先頭ポーズにする)
	MV1SetAttachAnimTime(modelId_, animation.attachNo, animation.step);
}

bool AnimationController::IsEnd(void) const
{
	// アニメーションが再生されていない・ループアニメーション時、false
	if (playType_ == -1 || isLoop_) { return false; }

	return IsReachedEnd(animations_.at(playType_));
}

bool AnimationController::IsEndPoint(float pointStart, float pointEnd)
{
	if (playType_ == -1) { return false; }

	// 再生位置
	const float START = std::clamp(pointStart, 0.0f, 1.0f);

	// 終了位置
	const float END = std::clamp(pointEnd, 0.0f, 1.0f);

	// 再生位置の割合
	const float CUR_RATE = GetProgressRate(animations_.at(playType_));

	// 再生位置が指定の割合になったときtrue
	return (CUR_RATE >= START && CUR_RATE < END);
}

float AnimationController::GetPlayPointRate(void)
{
	if (playType_ == -1) { return 0.0f; }

	// アニメーション再生割合を取得
	return GetProgressRate(animations_.at(playType_));
}

bool AnimationController::IsReachedEnd(const Animation& animation) const
{
	return (animation.isReversePlay
			? (animation.step <= 0.0f)
			: (animation.step >= animation.totalTime));
}

float AnimationController::GetProgressRate(const Animation & animation) const
{
	if (animation.totalTime <= 0.0f) { return 0.0f; }
	
	float rate = (animation.step / animation.totalTime);
	return (animation.isReversePlay ? (1.0f - rate) : rate);
}

void AnimationController::Stop(float stopTime)
{
	isStop_ = true;
	timeStop_ = stopTime;
}

void AnimationController::SetAnimationStep(float rate)
{
	if (playType_ == -1) { return; }

	auto& animation = animations_.at(playType_);

	// 再生位置 = 総時間×割合
	animation.step = (animation.totalTime * std::clamp(rate, 0.0f, 1.0f));
}

void AnimationController::SetIsChangeReverse(void)
{
	if (playType_ == -1) { return; }

	// 再生方向を反転させる
	auto& animation = animations_.at(playType_);
	animation.isReversePlay = !animation.isReversePlay;
}

float AnimationController::GetPlayTime(void)
{
	auto& animation = animations_.at(playType_);
	float time = -1;
	if (playType_ != -1)
	{
		time = animation.step;
	}

#ifdef _DEBUG
	else
	{
		OutputDebugString("\nアニメーションが割り当てられていないため、再生時間が取得出来ませんでした；；\n");
		assert(false); // 例外スロー
	}
#endif

	return time;
}

float AnimationController::GetPlayTimeTotal(void)
{
	auto& animation = animations_.at(playType_);
	float time = -1;
	if (playType_ != -1)
	{
		time = animation.totalTime;
	}

#ifdef _DEBUG
	else
	{
		OutputDebugString("\nアニメーションが割り当てられていないため、総再生時間が取得出来ませんでした；；\n");
		assert(false); // 例外スロー
	}
#endif

	return time;
}

bool AnimationController::IsCurReverseAnimation(void)
{
	if (playType_ == -1) { return false; }

	return (animations_.at(playType_).isReversePlay);
}

bool AnimationController::AttachAnimation(Animation& animation)
{
	if (animation.type == ANIMATION_TYPE::INTERNAL)
	{
		// モデルと同じファイルからアタッチ
		animation.attachNo = MV1AttachAnim(modelId_, animation.animationIndex);
	}
	else
	{
		// 別モデルファイルからアタッチ(複数保存されている場合は番号1)
		const int animationIndex = (MV1GetAnimNum(animation.modelId) > 1) ? 1 : 0;
		animation.attachNo = MV1AttachAnim(modelId_, animationIndex, animation.modelId, true);
	}

	if (animation.attachNo == -1)
	{
#ifdef _DEBUG
		OutputDebugString("\nアタッチ番号割り当て時に失敗しました。\n");
#endif
		return false;
	}

	// 総再生時間の取得
	animation.totalTime = MV1GetAttachAnimTotalTime(modelId_, animation.attachNo);
	return true;
}

void AnimationController::DetachAnimation(Animation& animation)
{
	if (animation.attachNo == -1) { return; }

	// アニメーションをデタッチ
	MV1DetachAnim(modelId_, animation.attachNo);
	animation.attachNo = -1;
}
