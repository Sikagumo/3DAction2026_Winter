#pragma once

#include <unordered_map>
#include <string>
#include "Resource.h"

class ResourceManager
{
public:

	/// @brief リソース識別列挙
	enum class SRC
	{
		NONE = -1,

		/* 単一画像 */
		IMAGE_TITLE,  // タイトル画像
		IMAGE_SHADOW,

		IMAGE_INFO,
		IMAGE_GAME_ICON,
		IMAGE_OPERATION,

		IMAGE_UI_PUSH_SPACE,

		IMAGE_AURA_NOISE, // 呪いオーラ用ノイズテクスチャ
		IMAGE_AURA_VEIN,  // 呪いオーラ用亀裂テクスチャ

		/* 複数画像 */
		IMAGES_TEXTS,
		IMAGES_TITLE_TEXT,
		IMAGES_SELECT,
		IMAGES_GAME_TEXT,
		IMAGES_HP,
		IMAGES_RESULT,
		IMAGES_PLAYER_WEAPON_INFO, // プレイヤーの武器説明
		IMAGES_POUSE_TEX,
		IMAGES_SELECT_PUSE_TEX,

		/* モデル */
		MODEL_SKYDOME,         // スカイドーム
		MODEL_PLAYER,          // プレイヤー
		MODEL_PLAYER_SWORD,    // プレイヤー刀
		MODEL_PLAYER_SCABBARD, // プレイヤー鞘
		MODEL_BOSS,            // ボス
		MODEL_ENEMY,           // 雑魚敵
		MODEL_ENEMY_SWORD,     // 敵の刀
		MODEL_ENEMY_SCABBARD,  // 敵の鞘

		MODEL_STAGE,           // ステージ
		MODEL_STAGE_COLLISION, // ステージの当たり判定

		/* アニメーション */

		ANIMATION_DAMAGE,        // 被ダメージアニメーション
		ANIMATION_DEFEAT,        // 撃破アニメーション
		ANIMATION_DRAWING_SWORD, // 抜刀アニメーション
		ANIMATION_STAND_UP,      // 立ち上がりアニメーション
		ANIMATION_IDLE,          // 待機アニメーション
		ANIMATION_WALK,          // 歩行アニメーション
		ANIMATION_RUN,           // ダッシュアニメーション
		ANIMATION_DODGE,         // 回避アニメーション
		ANIMATION_DEFENSE,       // 防御アニメーション
		ANIMATION_SLASH_LIGHT_ACTIVE, // 初回弱攻撃アニメーション
		ANIMATION_SLASH_LIGHT_1,   // 弱攻撃１アニメーション
		ANIMATION_SLASH_LIGHT_2,   // 弱攻撃２アニメーション
		ANIMATION_SLASH_LIGHT_3,   // 弱攻撃３アニメーション
		ANIMATION_SLASH_HEAVY,     // 強攻撃アニメーション
		ANIMATION_STABBING_STAND,      // 突き刺し１アニメーション
		ANIMATION_STABBING_HOLD,      // 突き刺し２アニメーション

		/* エフェクト */
		EFFECT_BOSS_HIT,
		EFFECT_SLASH,
		EFFECT_STABBING,
		EFFECT_SLAMDOWN,

		/* シェーダ */
		VS_NORMAL_MAP,
		PS_NORMAL_MAP,
		PS_RAINY,
		PS_TEX_SCALE,
		VS_TEX_SCALE,

		/* 映像 */

		/* BGM */
		BGM_TITLE,
		BGM_GAME,
		BGM_RESULT,
		BGM_LOBBY,

		/* 効果音 */
		SE_SELECT,
		SE_PARRY,
		SE_SLASH_LIGHT,
		SE_RECOVERY,
		SE_HIT_BLAST,
		SE_LOBBY_SELCET,
		SE_UI_SELECT,
		SE_UI_CANCEL,
	};


	/*　各ハンドルパス　*/

	// エフェクトファイルパス
	static const std::string PATH_EFFECT;

	// 画像ファイルパス
	static const std::string PATH_IMAGE;

	// 3Dモデルファイルパス
	static const std::string PATH_MODEL;

	// アニメーションファイルパス
	static const std::string PATH_ANIMATION;

	// BGMファイルパス
	static const std::string PATH_BGM;

	// 効果音ファイルパス
	static const std::string PATH_SE;

	// CSVファイルパス
	static const std::string PATH_CSV;

	// 動画ファイルパス
	static const std::string PATH_MOVIE;

	// シェーダファイルパス
	static const std::string PATH_SHADER;


	static void CreateInstance(void);
	static ResourceManager& GetInstance(void) { return *instance_; };
	void DestroyInstance(void);

	void Initialize(void);
	void InitializeTitleScene(void);
	void InitializeGameScene(void);


	/// @brief リソースのハンドルを取得
	/// @param src 読み込み対象
	const int LoadHandleId(SRC src);
	const int LoadHandleId(int src) { return LoadHandleId(static_cast<SRC>(src)); };

	/// @brief 複数画像のハンドルを画像ハンドルに割り当て
	/// @param src 読み込み対象
	/// @param target 複数画像配列の先頭パス
	void LoadHandleIds(SRC src, int* target);

	/// @brief 複数画像のハンドルを画像ハンドルの部分割り当て
	/// @param src 複数画像の読み込み対象
	/// @param imageNum 画像対象
	const int LoadHandleIdsOnce(SRC src, int imageNum);

	/// @brief 3Dモデル重複利用時の読み込み
	/// @param src 読み込み対象
	int LoadModelDuplicate(SRC src);

	/// @brief リソースのハンドルを取得
	/// @param src 読み込み対象
	std::string GetHandlePath(SRC src);
	std::string GetHandlePath(int src) { return GetHandlePath(static_cast<SRC>(src)); };


private:

	//静的インスタンス
	static ResourceManager* instance_;

	// リソース管理対象
	std::unordered_map<SRC, Resource> resourcesMap_;

	// 読み込み済みリソース
	std::unordered_map<SRC, Resource*> loadedMap_;


	/// @brief 解放処理
	void Release(void);


	ResourceManager(void);
	~ResourceManager(void) = default;

	/* コピーコンストラクタ対策 */
	ResourceManager(const ResourceManager&)			   = delete;
	ResourceManager& operator=(const ResourceManager&) = delete;
	ResourceManager(ResourceManager&&)			  = delete;
	ResourceManager& operator=(ResourceManager&&) = delete;
	

	/// @brief リソースのロード
	/// @param src 読み込み対象
	Resource Load(SRC src);

	/// @brief リソース取得処理(複数画像)
	/// @param loadType 読み込み方法
	/// @param src リソース対象
	/// @param path パス
	/// @param allNum 画像の数
	/// @param numX 最大横画像数
	/// @param numY 最大縦画像数
	void _SetResource(Resource::LOAD_TYPE loadType, SRC src, std::string path
					  , int allNum = -1, int numX = -1, int numY = -1);

	/// @brief 内部ロード処理
	/// @param source 読み込み対象
	Resource* _Load(SRC source);
};