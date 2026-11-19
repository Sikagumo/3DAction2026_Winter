#pragma once
#include "UIBase.h"
#include "../Common/Vector2.h"
#include "../Utility/UtilityMath.h"

class UIImage : public UIBase
{
public:

    UIImage(UIBase::UI_TYPE uiType, int handle, const Vector2& pos, float scale = 1.0f);

    ~UIImage(void)override = default;

    void Draw(void)override;

};