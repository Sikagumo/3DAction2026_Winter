#include "UIBase.h"
#include "../Utility/UtilityMath.h"
#include "UIBer.h"

namespace
{
	constexpr int BLEND_SUB_NUM = 100;
};

UIBer::UIBer(UIBase::UI_TYPE uiType, int handle, const Vector2& pos
	, float scale, int handleBack, bool isVisibleBackImage
	, float remapRangeLeft, float remapRangeRight)
		: UIBase(UI_TYPE::BER, handle, pos, scale)
		, handleBack_(handleBack)
		, isVisibleBackImage_(isVisibleBackImage)
		, remapRangeMin_(remapRangeLeft)
		, remapRangeMax_(remapRangeRight)
{
}

void UIBer::Draw(void)
{
	// 画像サイズ
	Vector2 imageSize = UtilityMath::VECTOR2_ZERO;
	GetGraphSize(handle_, &imageSize.x, &imageSize.y);

	// スクリーン上でのゲージ画像全体のサイズ（スケール倍）
	const Vector2F BER_SIZE = { (imageSize.x * scale_), (imageSize.y * scale_) };


	// HP割合を範囲にリマップ
	const float DISPLAY_RATIO = std::lerp(remapRangeMin_, remapRangeMax_, rate_);

	// スクリーン上でのゲージ画像全体のサイズ
	const float SCALED_W = (imageSize.x * BER_SIZE.x);
	const float SCALED_H = (imageSize.y * BER_SIZE.y);

	// 左上座標
	const Vector2 POS_UPPER_LEFT
		= { static_cast<int>(pos_.x - (BER_SIZE.x / 2)),
			static_cast<int>(pos_.y - (BER_SIZE.y / 2)) };

	// 右下座標
	const Vector2 POS_LOWER_RIGHT
		= { (POS_UPPER_LEFT.x + static_cast<int>(BER_SIZE.x * rate_)),
			(POS_UPPER_LEFT.y + static_cast<int>(BER_SIZE.y)) };

	// 切り取り幅 (HP割合分)
	const int IMAGE_WIDTH = static_cast<int>(imageSize.x * rate_);	

	if (isVisibleBackImage_)
	{
		int backImage = handleBack_;

		if (handleBack_ == -1)
		{
			// 画像未割当時、変動バー画像を暗くして利用
			SetDrawBlendMode(DX_BLENDMODE_SUB, BLEND_SUB_NUM);
			backImage = handle_;
		}

		// 背景画像
		DrawRectExtendGraph(
			POS_UPPER_LEFT.x, POS_UPPER_LEFT.y,
			(POS_UPPER_LEFT.x + static_cast<int>(BER_SIZE.x)), POS_LOWER_RIGHT.y,
			0, 0,
			imageSize.x, imageSize.y,
			backImage,
			true
		);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	}

	if (IMAGE_WIDTH > 0)
	{
		// バー変動画像
		DrawRectExtendGraph(
			POS_UPPER_LEFT.x, POS_UPPER_LEFT.y,
			POS_LOWER_RIGHT.x, POS_LOWER_RIGHT.y,
			0, 0,
			IMAGE_WIDTH, imageSize.y,
			handle_,
			true
		);
	}
}