#include "UIBase.h"
#include "../Utility/UtilityCollision.h"
#include "../Utility/UtilityMath.h"
#include <DxLib.h>
#include "UIButton.h"

UIButton::UIButton(UIBase::UI_TYPE uiType, int handle, const Vector2& pos, float scale)
	: UIBase(UI_TYPE::BER, handle, pos, scale)
{
}

void UIButton::Update(void)
{
}

void UIButton::Draw(void)
{
}
