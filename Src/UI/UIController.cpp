#include "UIBase.h"
#include "UIImage.h"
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
}
void UIController::Draw(void)
{
    for (auto& [type, ui] : uiList_)
    {
        ui->Draw();
    }
}

void UIController::AddImage(const std::string& type, int handle, const Vector2& pos, float scale)
{
#ifdef _DEBUG
    if (handle == -1)
    {
        std::string text = "\nUIÇ™ñ¢äÑÇËìñÇƒÇ≈Ç∑ÅBUIî‘çÜ: ";
        text += std::to_string(static_cast<int>(uiList_.size()));
        OutputDebugString(text.c_str());
    }
#endif

    // ï`âÊUIäiî[
    std::unique_ptr<UIBase> ui;
    ui = std::make_unique<UIImage>(UIBase::UI_TYPE::IMAGE, handle, pos, scale);
    uiList_.emplace(type, std::move(ui));
}

void UIController::AddBer(int handle, Vector2 offset, float berRateLeft, float berRateRight)
{
}

void UIController::ClearAll(void)
{
    uiList_.clear();
}

UIBase& UIController::GetUI(const std::string& type)
{
    if (!IsSuccessFind(type)) { return *dummyUI_; }

    return *uiList_.at(type);
}

bool UIController::IsSuccessFind(const std::string& type)
{
    auto it = uiList_.find(type);
    return (it != uiList_.end());
}
