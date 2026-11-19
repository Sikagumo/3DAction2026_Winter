#pragma once
#include "../Common/Vector2.h"
#include "../Utility/UtilityMath.h"
#include <string>

class UIBase
{
public:

    // ---- UI‚ÌŽí—Þ ----
    enum class UI_TYPE
    {
        NONE = -1,
        IMAGE,
        GAUGE,
        BER,
        SLIDER,
        BUTTON
    };


    UIBase(UI_TYPE uiType, int handle, const Vector2& pos, float scale = 1.0f)
        : uiType_(uiType)
        , handle_(handle)
        , pos_(pos)
        , scale_(scale) { };

    virtual ~UIBase(void) = default;

    virtual void Update(void) {};

    virtual void Draw(void) = 0;

    int  GetLayer(void) const { return layer_; }

    void SetPos(const Vector2& pos) { pos_ = pos; }

    void SetVisible(bool isVisible) { isVisible_ = isVisible; }

    bool IsVisible(void) const { return isVisible_; }


protected:

    UI_TYPE uiType_= UI_TYPE::NONE;
    Vector2 pos_ = UtilityMath::VECTOR2_ZERO;
    int layer_ = 0;
    int handle_ = -1;
    float scale_ = 1.0f;
    bool isVisible_ = true;
};