#include "ResourceManager.h"
#include "Resource.h"
#include <DxLib.h>
#include <string>
#include <unordered_map>
#include "../Application.h"
#include "../Utility/UtilityMath.h"

ResourceManager* ResourceManager::instance_ = nullptr;

namespace
{
	using LOAD_TYPE = Resource::LOAD_TYPE;

	// リソースファイルのパス
#ifdef _DEBUG
	const std::string PATH_DATA = "Data/";
#else
// 暗号化済みのリソースフォルダパス
	const std::string PATH_DATA = "ResourceData/";
#endif

};


// ファイルパスの割り当て
const std::string ResourceManager::PATH_EFFECT    = PATH_DATA + "Effect/";
const std::string ResourceManager::PATH_IMAGE     = PATH_DATA + "Image/";
const std::string ResourceManager::PATH_MODEL     = PATH_DATA + "Model/";
const std::string ResourceManager::PATH_ANIMATION = PATH_DATA + "Model/Animation/";
const std::string ResourceManager::PATH_SE        = PATH_DATA + "Sound/SE/";
const std::string ResourceManager::PATH_BGM       = PATH_DATA + "Sound/BGM/";
const std::string ResourceManager::PATH_CSV       = "CSV/";
const std::string ResourceManager::PATH_MOVIE     = PATH_DATA + "Movie/";
const std::string ResourceManager::PATH_SHADER    = PATH_DATA + "Shader/";


void ResourceManager::CreateInstance(void)
{
	if (instance_ == nullptr)
	{
		instance_ = new ResourceManager();
	}
}

ResourceManager::ResourceManager(void)
{
	
}


void ResourceManager::Initialize(void)
{
}
void ResourceManager::InitializeTitleScene(void)
{
	/* 画像 */

	// タイトル画像
	SetResource(LOAD_TYPE::IMAGE, SRC::IMAGE_TITLE, PATH_IMAGE + "Title.png");

	SetResource(LOAD_TYPE::IMAGE, SRC::IMAGE_UI_PUSH_SPACE, PATH_IMAGE + "PushSpace.png");

	// 刀オーラ用テクスチャ
	SetResource(LOAD_TYPE::IMAGE, SRC::IMAGE_AURA_NOISE, PATH_MODEL + "Gate/Noise2.png");
	SetResource(LOAD_TYPE::IMAGE, SRC::IMAGE_AURA_VEIN, PATH_MODEL + "Gate/Aura03_T.png");

	//SetResource(LOAD_TYPE::IMAGE, SRC::IMAGE_INFO, PATH_IMAGE + "sousa.png");

	/* 複数画像 */


	// 画像枚数
	int imagesAllNum = 0;

	// １画像の横枚数
	Vector2 imagesNum = UtilityMath::VECTOR2_ZERO;

	// プレイヤー対象HPバー
	imagesAllNum = 3;
	imagesNum.x = 1;
	imagesNum.y = 3;
	SetResource(LOAD_TYPE::IMAGES, SRC::IMAGES_HP, PATH_IMAGE + "HPBer.png"
		, imagesAllNum, imagesNum.x, imagesNum.y);

	// 
	imagesAllNum = 2;
	imagesNum.x = 2;
	imagesNum.y = 1;
	SetResource(LOAD_TYPE::IMAGES, SRC::IMAGES_TEXT_RESULT, PATH_IMAGE + "ResultText.png"
		, imagesAllNum, imagesNum.x, imagesNum.y);

	/*
	imagesAllNum = 11;
	imagesNumX = 1;
	imagesNumY = 11;
	SetResource(LOAD_TYPE::IMAGES, SRC::IMAGES_TEXTS, PATH_IMAGE + "Text.png"
				, imagesAllNum, imagesNumX, imagesNumY);

	// タイトル文字
	imagesAllNum = 8;
	imagesNumX = 1;
	imagesNumY = 8;
	SetResource(LOAD_TYPE::IMAGES, SRC::IMAGES_TITLE_TEXT, PATH_IMAGE + "TextsTitle.png"
				, imagesAllNum, imagesNumX, imagesNumY);

	// 選択文字
	imagesAllNum = 18;
	imagesNumX = 2;
	imagesNumY = 9;
	SetResource(LOAD_TYPE::IMAGES, SRC::IMAGES_SELECT, PATH_IMAGE + "SelectImages.png"
				, imagesAllNum, imagesNumX, imagesNumY);
	*/

	/* モデル */

	// 剣モデル
	SetResource(LOAD_TYPE::MODEL, SRC::MODEL_PLAYER_SWORD, PATH_MODEL + "Sword/Player/Sword.mv1");

	// ステージ
	SetResource(LOAD_TYPE::MODEL, SRC::MODEL_STAGE_TITLE, PATH_MODEL + "Stage/TitleStage.mv1");

	/* BGM */
	SetResource(LOAD_TYPE::SOUND, SRC::BGM_TITLE, PATH_BGM + "TitleBGM.mp3");

	/* 効果音 */
	SetResource(LOAD_TYPE::SOUND, SRC::SE_SELECT, PATH_SE + "Select.mp3");
	SetResource(LOAD_TYPE::SOUND, SRC::SE_UI_CANCEL, PATH_SE + "Cancel.mp3");


	/* シェーダ */
	//SetResource(LOAD_TYPE::PIXEL_SHADER, SRC::PS_NORMAL_MAP, PATH_SHADER + "NormalMap.cso");
	//SetResource(LOAD_TYPE::PIXEL_SHADER, SRC::PS_RAINY, PATH_SHADER + "Rainy.cso");
	//SetResource(LOAD_TYPE::PIXEL_SHADER, SRC::PS_TEX_SCALE, PATH_SHADER + "TexScalePS.cso");
	//SetResource(LOAD_TYPE::VERTEX_SHADER, SRC::VS_TEX_SCALE, PATH_SHADER + "TexScaleVS.cso");
}
void ResourceManager::InitializeGameScene(void)
{
	using LOAD_TYPE = Resource::LOAD_TYPE;

	/* 画像 */

	// 刀オーラ用テクスチャ
	SetResource(LOAD_TYPE::IMAGE, SRC::IMAGE_AURA_NOISE, PATH_MODEL + "Gate/Noise2.png");
	SetResource(LOAD_TYPE::IMAGE, SRC::IMAGE_AURA_VEIN, PATH_MODEL + "Gate/Aura03_T.png");

	//SetResource(LOAD_TYPE::IMAGE, SRC::IMAGE_INFO, PATH_IMAGE + "sousa.png");

	/* 複数画像 */


	// 画像枚数
	int imagesAllNum = 0;

	// １画像の横枚数
	Vector2 imagesNum = UtilityMath::VECTOR2_ZERO;

	// プレイヤー対象HPバー
	imagesAllNum = 3;
	imagesNum.x = 1;
	imagesNum.y = 3;
	SetResource(LOAD_TYPE::IMAGES, SRC::IMAGES_HP, PATH_IMAGE + "HPBer.png"
		, imagesAllNum, imagesNum.x, imagesNum.y);

	// 
	imagesAllNum = 2;
	imagesNum.x = 2;
	imagesNum.y = 1;
	SetResource(LOAD_TYPE::IMAGES, SRC::IMAGES_TEXT_RESULT, PATH_IMAGE + "ResultText.png"
		, imagesAllNum, imagesNum.x, imagesNum.y);

	/*
	imagesAllNum = 11;
	imagesNumX = 1;
	imagesNumY = 11;
	SetResource(LOAD_TYPE::IMAGES, SRC::IMAGES_TEXTS, PATH_IMAGE + "Text.png"
				, imagesAllNum, imagesNumX, imagesNumY);

	// タイトル文字
	imagesAllNum = 8;
	imagesNumX = 1;
	imagesNumY = 8;
	SetResource(LOAD_TYPE::IMAGES, SRC::IMAGES_TITLE_TEXT, PATH_IMAGE + "TextsTitle.png"
				, imagesAllNum, imagesNumX, imagesNumY);

	// 選択文字
	imagesAllNum = 18;
	imagesNumX = 2;
	imagesNumY = 9;
	SetResource(LOAD_TYPE::IMAGES, SRC::IMAGES_SELECT, PATH_IMAGE + "SelectImages.png"
				, imagesAllNum, imagesNumX, imagesNumY);

	// ゲームシーンの文字
	imagesAllNum = 1;
	imagesNumX = 1;
	imagesNumY = 1;
	SetResource(LOAD_TYPE::IMAGES, SRC::IMAGES_GAME_TEXT, PATH_IMAGE + "TextsGame.png"
				, imagesAllNum, imagesNumX, imagesNumY);

	// 武器説明の文字
	imagesAllNum = 4;
	imagesNumX = 1;
	imagesNumY = 4;
	SetResource(LOAD_TYPE::IMAGES, SRC::IMAGES_PLAYER_WEAPON_INFO, PATH_IMAGE + "WeaponInfo.png"
		, imagesAllNum, imagesNumX, imagesNumY);

	// ポーズシーンの文字
	imagesAllNum = 4;
	imagesNumX = 1;
	imagesNumY = 4;
	SetResource(LOAD_TYPE::IMAGES, SRC::IMAGES_POUSE_TEX, PATH_IMAGE + "PauseNomal.png"
		, imagesAllNum, imagesNumX, imagesNumY);

	// ポーズシーンの選択時の文字
	imagesAllNum = 4;
	imagesNumX = 1;
	imagesNumY = 4;
	SetResource(LOAD_TYPE::IMAGES, SRC::IMAGES_SELECT_PUSE_TEX, PATH_IMAGE + "PauseRain.png"
		, imagesAllNum, imagesNumX, imagesNumY);
	*/

	/* エフェクト */
	SetResource(LOAD_TYPE::EFFECT, SRC::EFFECT_SLAMDOWN, PATH_MODEL + "SlamDown.efk");
	SetResource(LOAD_TYPE::EFFECT, SRC::EFFECT_STABBING_STAND, PATH_MODEL + "StabbingStand.efk");
	SetResource(LOAD_TYPE::EFFECT, SRC::EFFECT_STABBING_HOLD, PATH_MODEL + "Stabbing.efk");
	SetResource(LOAD_TYPE::EFFECT, SRC::EFFECT_HIT_DEFENSE, PATH_MODEL + "DefenseHit.efk");
	SetResource(LOAD_TYPE::EFFECT, SRC::EFFECT_HIT_PARRY, PATH_MODEL + "ParryHit.efk");

	/* モデル */
	SetResource(LOAD_TYPE::MODEL, SRC::MODEL_SKYDOME, PATH_MODEL + "SkyDome/SkyDome.mv1");

	// プレイヤーモデル
	SetResource(LOAD_TYPE::MODEL, SRC::MODEL_PLAYER, PATH_MODEL + "Player/Player.mv1");

	// ステージモデル
	SetResource(LOAD_TYPE::MODEL, SRC::MODEL_STAGE, PATH_MODEL + "Stage/Stage.mv1");
	SetResource(LOAD_TYPE::MODEL, SRC::MODEL_STAGE_COLLISION, PATH_MODEL + "Stage/StageCollision.mv1");

	// ボスモデル
	SetResource(LOAD_TYPE::MODEL, SRC::MODEL_BOSS, PATH_MODEL + "Boss/Boss.mv1");

	// 剣モデル
	SetResource(LOAD_TYPE::MODEL, SRC::MODEL_PLAYER_SWORD, PATH_MODEL + "Sword/Player/Sword.mv1");
	SetResource(LOAD_TYPE::MODEL, SRC::MODEL_ENEMY_SWORD, PATH_MODEL + "Sword/Enemy/Sword.mv1");

	// 鞘モデル
	SetResource(LOAD_TYPE::MODEL, SRC::MODEL_PLAYER_SCABBARD, PATH_MODEL + "SwordScabbard/Player/Scabbard.mv1");
	SetResource(LOAD_TYPE::MODEL, SRC::MODEL_ENEMY_SCABBARD, PATH_MODEL + "SwordScabbard/Enemy/Scabbard.mv1");

	/* BGM */
	SetResource(LOAD_TYPE::SOUND, SRC::BGM_GAME, PATH_BGM + "GameBGM.mp3");

	/* 効果音 */
	SetResource(LOAD_TYPE::SOUND, SRC::SE_SELECT, PATH_SE + "Select.mp3");
	SetResource(LOAD_TYPE::SOUND, SRC::SE_PARRY, PATH_SE + "Parry.mp3");
	SetResource(LOAD_TYPE::SOUND, SRC::SE_SLASH_LIGHT, PATH_SE + "SlashLight.mp3");
	SetResource(LOAD_TYPE::SOUND, SRC::SE_RECOVERY, PATH_SE + "Recovery.mp3");
	SetResource(LOAD_TYPE::SOUND, SRC::SE_UI_CANCEL, PATH_SE + "Cancel.mp3");

	/* エフェクト */
	//SetResource(LOAD_TYPE::EFFECT, SRC::EFFECT_STABBING, PATH_SE + "Stabbing.mp3");
	SetResource(LOAD_TYPE::EFFECT, SRC::EFFECT_SLAMDOWN, PATH_SE + "SlamDown.efk");

	/* シェーダ */
	//SetResource(LOAD_TYPE::PIXEL_SHADER, SRC::PS_NORMAL_MAP, PATH_SHADER + "NormalMap.cso");
	//SetResource(LOAD_TYPE::PIXEL_SHADER, SRC::PS_RAINY, PATH_SHADER + "Rainy.cso");
	//SetResource(LOAD_TYPE::PIXEL_SHADER, SRC::PS_TEX_SCALE, PATH_SHADER + "TexScalePS.cso");
	//SetResource(LOAD_TYPE::VERTEX_SHADER, SRC::VS_TEX_SCALE, PATH_SHADER + "TexScaleVS.cso");
}

void ResourceManager::SetResource(Resource::LOAD_TYPE loadType, SRC src, std::string path
								   , int allNum, int numX, int numY)
{
	if (allNum == -1)
	{
		// その他読み込み
		resourcesMap_.emplace(src, Resource(loadType, path));
	}
	else
	{
		// 複数画像読み込み
		resourcesMap_.emplace(src,
			Resource(loadType, path, allNum, numX, numY));
	}
	
}

void ResourceManager::ReleaseAll(void)
{
	/* メモリ解放処理 */

	if (!resourcesMap_.empty())
	{
		// リソースリストをクリア(空の時は行わない)
		resourcesMap_.clear();
	}

	ReleaseLoadedAll();
}

void ResourceManager::ReleaseLoadedAll(void)
{
	if (loadedMap_.empty()) { return; }

	for (auto& [src, resource] : loadedMap_)
	{
		// 読み込み済みリソース解放
		resource->Release();
		delete resource;
	}

	// 読み込み済みリソースリストをクリア
	loadedMap_.clear();
}

void ResourceManager::ReleaseTarget(Resource::LOAD_TYPE loadType)
{
	/* 指定種別の読み込み済みリソースを解放 */
	for (auto it = loadedMap_.begin(); it != loadedMap_.end(); )
	{
		if (it->second->GetLoadType() != loadType)
		{
			++it;
			continue;
		}

		// 読み込み済みリソース解放とマップからの削除
		it->second->Release();
		delete it->second;
		it = loadedMap_.erase(it);
	}
}

void ResourceManager::ReleaseTarget(SRC src)
{
	/* 指定リソース単体を解放 */
	auto it = loadedMap_.find(src);
	if (it == loadedMap_.end()) { return; }

	it->second->Release();
	delete it->second;
	loadedMap_.erase(it);
}

void ResourceManager::ReleaseTargets(const std::vector<SRC>& srcs)
{
	/* 指定リソース群をまとめて部分解放 */
	for (SRC src : srcs)
	{
		ReleaseTarget(src);
	}
}

void ResourceManager::DestroyInstance(void)
{
	/*　インスタンス削除処理　*/
	instance_->ReleaseAll();
	delete instance_;
}


Resource ResourceManager::Load(SRC src)
{
	/* 読み込み処理 */
	Resource* res = _Load(src);

	if (res == nullptr) return Resource();

	return *res;
}
const int ResourceManager::LoadHandleId(SRC src)
{
	// リソースの
	return Load(src).LoadHandleId();
}
void ResourceManager::LoadHandleIds(SRC src, int* target)
{
	// 複数画像ではない場合、処理終了
	Resource::LOAD_TYPE loadType = resourcesMap_[src].GetLoadType();
	if (loadType != Resource::LOAD_TYPE::IMAGES) { return; }

	// 複数画像の対象にコピー
	Load(src).CopyHandle(target);

#ifdef _DEBUG
	if (*target == -1)
	{
		OutputDebugString("\n複数画像が読み込まれませんでした。画像数/画像１枚のサイズ/画像パス名を確認してください。\n");
	}
#endif
}

std::string ResourceManager::GetHandlePath(SRC src)
{
	return Load(src).GetHandlePath();
}

Resource* ResourceManager::_Load(SRC src)
{
	// 読み込み済みリストを検索
	const auto& loaded = loadedMap_.find(src);

	//読み込み済みリストに対象がある時、要素を返す
	if (loaded != loadedMap_.end()) return loaded->second;


	// リソースリスト内を検索
	const auto& resource = resourcesMap_.find(src);

	// リソースリストに登録されてない時、NULLを返す
	if (resource == resourcesMap_.end()) return nullptr;


	// リソースリスト登録済み時、読み込み処理
	resource->second.Load();

	// 念のためにコピーコンストラクタ
	Resource* ret = new Resource(resource->second);

	// 読み込み済みリストに格納
	loadedMap_.emplace(src, ret);

	return ret;
}


const int ResourceManager::LoadHandleIdsOnce(SRC src, int imageNum)
{
	return Load(src).GetHandleImagesId(imageNum);
}

int ResourceManager::LoadModelDuplicate(SRC src)
{
	/* 3Dモデル重複利用時の読み込み */

	// 読み込み処理
	Resource* resource = _Load(src);

	// 読み込み失敗
	if (resource == nullptr)
	{
		return -1;
	}

	// 重複するモデルのハンドルを取得
	int id = MV1DuplicateModel(resource->LoadHandleId());

	// 重複モデルリストにハンドル追加
	resource->SetDuplicateModelId(id);

	return id;
}

std::vector<std::string> ResourceManager::GetAsyncLoadingPaths(void) const
{
	std::vector<std::string> paths;
	for (const auto& [src, resource] : loadedMap_)
	{
		if (resource != nullptr && resource->IsAsyncLoading())
		{
			paths.push_back(resource->GetHandlePath());
		}
	}
	return paths;
}