#pragma once
#include <map>
#include <string>
#include <memory>
#include "../Common/Vector2.h"
#include "../Utility/UtilityMath.h"

class UIBase;

class UIController
{
public:

	UIController(void);

	~UIController(void);

	void Update(void);

	void Draw(void);

	void AddImage(const std::string& type, int handle, const Vector2& pos, float scale = 1.0f);

	void AddBer(const std::string& type, int handle, Vector2 pos
		, float scale = 1.0f, int handleBack = -1, bool isVisibleBackImage = true
		, float berRemapLeft = 0.0f, float berRemapRight = 1.0f);

	void ClearAll(void);

	const std::unique_ptr<UIBase>& GetUI(const std::string& type)const;


private:

	std::map<std::string, std::unique_ptr<UIBase>> uiList_;

	std::unique_ptr<UIBase> dummyUI_ = nullptr;
};