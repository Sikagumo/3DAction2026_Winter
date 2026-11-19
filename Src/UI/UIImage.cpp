#include "UIBase.h"
#include "../Common/Vector2.h"
#include <DxLib.h>
#include "UIImage.h"

UIImage::UIImage(UI_TYPE uiType, int handle, const Vector2& pos, float scale)
    : UIBase::UIBase(uiType, handle, pos, scale)
{
}

void UIImage::Draw(void)
{
    if (handle_ == -1) { return; }

    DrawRotaGraph(pos_.x, pos_.y, scale_, 0.0, handle_, true);
}
