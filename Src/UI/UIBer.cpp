#include "UIBase.h"
#include "../Utility/UtilityMath.h"
#include "UIBer.h"

UIBer::UIBer(UIBase::UI_TYPE uiType, int handle, const Vector2& pos
			, float scale, float remapRangeLeft, float remapRangeRight)
	: UIBase(UI_TYPE::BER, handle, pos, scale)
	, remapRangeLeft_(remapRangeLeft)
	, remapRangeRight_(remapRangeRight)
{
}

void UIBer::Draw(void)
{
	// 表示幅としてのRATIOのリマップ範囲（数値で調整可能）
	constexpr float DISPLAY_RATIO_MIN = 0.3f;
	constexpr float DISPLAY_RATIO_MAX = 0.9f;

	// 画像サイズ
	Vector2 imageSize = UtilityMath::VECTOR2_ZERO;
	GetGraphSize(handle_, &imageSize.x, &imageSize.y);

	// スクリーン上でのゲージ画像全体のサイズ（スケール倍）
	const Vector2F BER_SIZE = { (imageSize.x * scale_), (imageSize.y * scale_) };


	// HP割合を範囲にリマップ
	const float DISPLAY_RATIO = std::lerp(DISPLAY_RATIO_MIN, DISPLAY_RATIO_MAX, rate_);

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

	if (IMAGE_WIDTH > 0)
	{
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