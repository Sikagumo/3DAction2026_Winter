#include "UIBase.h"
#include "UIImage.h"
#include "UIBer.h"
#include "../Utility/UtilityCommon.h"
#include <string>
#include <memory>
#include <map>
#include <DxLib.h>
#include "UIController.h"

UIController::UIController(void)
    : uiList_{}
{
}

UIController::~UIController(void)
{
}

void UIController::Update(void)
{
    for (auto& [type, ui] : uiList_)
    {
        if (!ui->IsVisible()) { continue; }
        ui->Update();
    }
}
void UIController::Draw(void)
{
    for (auto& [type, ui] : uiList_)
    {
        if (!ui->IsVisible()) { continue; }
        ui->Draw();
    }
}

void UIController::AddImage(const std::string& type, int handle, const Vector2& pos, float scale)
{
#ifdef _DEBUG
    if (handle == -1)
    {
        std::string text = "\nUI‚Ìƒnƒ“ƒhƒ‹‚ª–¢Š„‚è“–‚Ä‚Å‚·BUI”Ô†: ";
        text += std::to_string(static_cast<int>(uiList_.size()));
        OutputDebugString(text.c_str());
    }
#endif

    // •`‰æUIŠi”[
    std::unique_ptr<UIBase> ui;
    ui = std::make_unique<UIImage>(UIBase::UI_TYPE::IMAGE, handle, pos, scale);
    uiList_.emplace(type, std::move(ui));
}

void UIController::AddBer(const std::string& type, int handle, Vector2 pos
    , float scale, int handleBack, bool isVisibleBackImage
    , float berRemapLeft, float berRemapRight)
{
#ifdef _DEBUG
    if (handle == -1)
    {
        std::string text = "\nUI‚Ìƒnƒ“ƒhƒ‹‚ª–¢Š„‚è“–‚Ä‚Å‚·BUI”Ô†: ";
        text += std::to_string(static_cast<int>(uiList_.size()));
        OutputDebugString(text.c_str());
    }
#endif

    // •`‰æUIŠi”[
    std::unique_ptr<UIBase> ui;
    ui = std::make_unique<UIBer>(UIBase::UI_TYPE::BER, handle, pos
        , scale, handleBack, isVisibleBackImage
        , berRemapLeft, berRemapRight);

    uiList_.emplace(type, std::move(ui));
}

void UIController::ClearAll(void)
{
    uiList_.clear();
}

const std::unique_ptr<UIBase>& UIController::GetUI(const std::string& type)const
{
    auto it = uiList_.find(type);

    std::string text = "\nUI‚ª–¢“o˜^‚Ì‚½‚ßAæ“¾‚Å‚«‚Ü‚¹‚ñ‚Å‚µ‚½";
    text += type;
    UtilityCommon::SetAssert(text, (it != uiList_.end()));

    return uiList_.at(type);
}