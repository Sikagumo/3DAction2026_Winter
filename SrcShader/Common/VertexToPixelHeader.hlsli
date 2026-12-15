
struct VertexToPixel
{
    float4 svPos		: SV_POSITION;
    float4 diffuse		: COLOR0;
    float4 specular		: COLOR1;
    float2 uv			: TEXCOORD;
};

struct VertexToPixelLit
{
	float4 svPos		: SV_POSITION;	// 座標( プロジェクション空間 )
	float2 uv			: TEXCOORD0;	// テクスチャ座標
	float3 vwPos		: TEXCOORD1;	// 座標( ビュー座標 )
	float3 normal       : TEXCOORD2;	// 法線( ビュー座標 )
	float4 diffuse      : COLOR0;		// ディフューズカラー
	float3 lightDir     : TEXCOORD3;	// ライト方向(ローカル)
	float3 lightAtPos   : TEXCOORD4;	// ライトから見た座標
    float3 worldPos		: TEXCOORD5;	// ワールド座標
    float fogFactor		: TEXCOORD6;	// フォグの係数
    float3 lightColor	: TEXCOORD7;
};

struct VertexToPixelShadow
{
	float4 svPos		: SV_POSITION;	// 座標( プロジェクション空間 )
	float2 uv			: TEXCOORD0;	// テクスチャ座標
	float4 vwPos		: TEXCOORD1;	// 座標( ビュー座標 )
};

struct VertexToPixelAura
{
	float4 svPos		: SV_POSITION;	// 座標( プロジェクション空間 )
	float2 uv			: TEXCOORD0;	// テクスチャ座標
	float3 worldPos		: TEXCOORD1;	// ワールド座標
	float3 normal		: TEXCOORD2;	// 法線( ワールド空間 )
	float3 localPos		: TEXCOORD3;	// 変形前ローカル座標
	float  bladeMask	: TEXCOORD4;	// 刀身マスク( 0.0:柄 ～ 1.0:刀身 )
	float  waveFactor	: TEXCOORD5;	// 頂点シェーダで算出した呪詛波の強さ
	float4 diffuse		: COLOR0;		// ディフューズカラー
};

struct VertexToPixelTrail
{
	float4 svPos		: SV_POSITION;	// 座標( プロジェクション空間 )
	float2 uv			: TEXCOORD0;	// x:軌道の経過率(0:最新 ～ 1:末尾), y:刀身位置(0:根元 ～ 1:切っ先)
	float4 color		: COLOR0;		// ベースカラー・全体アルファ
};

struct VertexToPixelTitleSword
{
	float4 svPos		: SV_POSITION;	// 座標( プロジェクション空間 )
	float2 uv			: TEXCOORD0;	// テクスチャ座標
	float3 worldPos		: TEXCOORD1;	// ワールド座標
	float3 normal		: TEXCOORD2;	// 法線( ワールド空間 )
	float3 tangent		: TEXCOORD3;	// 接線( ワールド空間 )
	float3 binormal		: TEXCOORD4;	// 従法線( ワールド空間 )
	float3 localPos		: TEXCOORD5;	// ローカル座標
	float4 diffuse		: COLOR0;		// ディフューズカラー
};

struct VertexToPixelTitleStage
{
	float4 svPos		: SV_POSITION;	// 座標( プロジェクション空間 )
	float2 uv			: TEXCOORD0;	// テクスチャ座標
	float3 worldPos		: TEXCOORD1;	// ワールド座標
	float3 normal		: TEXCOORD2;	// 法線( ワールド空間 )
	float3 stageLight	: TEXCOORD3;	// 頂点シェーダで算出したステージ基本ライティング
	float4 bloodField	: TEXCOORD4;	// x:血飛沫ゾーン強度, y:壁面垂れ係数, z:凝血盛り上がり度, w:対象面マスク
	float3 sprayDir		: TEXCOORD5;	// 頂点シェーダで算出した斬撃血飛沫の飛散方向ベクトル
	float4 diffuse		: COLOR0;		// 頂点ディフューズカラー
};

struct VertexToPixelAfterimage
{
	float4 svPos		: SV_POSITION;	// 座標( プロジェクション空間 )
	float2 uv			: TEXCOORD0;	// テクスチャ座標
	float3 worldPos		: TEXCOORD1;	// ワールド座標
	float3 normal		: TEXCOORD2;	// スキニング後ワールド法線
	float4 ghostParam	: TEXCOORD3;	// x:実効アルファ, y:背面引き伸ばし係数, z:残像世代率(0:新～1:古), w:時間
	float4 diffuse		: COLOR0;		// 頂点ディフューズカラー
};
