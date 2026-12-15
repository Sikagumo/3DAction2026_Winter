// VS/PS共通 (タイトルステージ専用・ところどころに血が飛び散る3D血飛沫フィールド＆微細凝血変位・頂点シェーダ)
#include "../Common/VertexToPixelHeader.hlsli"

// IN (TitleStage.mv1の全15トライアングルリストは DX_MV1_VERTEX_TYPE_1FRAME)
#include "../Common/Vertex/VertexInputType.hlsli"
#define VERTEX_INPUT DX_MV1_VERTEX_TYPE_1FRAME

// OUT
#define VS_OUTPUT VertexToPixelTitleStage
#include "../Common/Vertex/VertexShader3DHeader.hlsli"

// 定数バッファ：スロット7番目 (ModelRenderer::CONSTANT_BUF_SLOT_BEGIN_VS)
cbuffer cbTitleStageVS : register(b7)
{
    float3 g_stage_origin;   // ステージ基準ワールド座標 (0, -100, 250)
    float  g_blood_amount;   // 血飛沫の全体強度倍率 (標準 1.0)

    float  g_clot_bump;      // 頂点法線方向への凝血盛り上がり変位量
    float  g_splatter_scale; // 3D血飛沫空間スケール
    float  g_time;           // 経過時間(濡れた血の微かな艶用)
    float  g_padding;
}

// 頂点シェーダ用3Dハッシュ・ノイズ
float VSHash31(float3 p)
{
    p = frac(p * 0.1031f);
    p += dot(p, p.yzx + 33.33f);
    return frac((p.x + p.y) * p.z);
}

float VSNoise3D(float3 p)
{
    float3 i = floor(p);
    float3 f = frac(p);
    float3 u = f * f * (3.0f - 2.0f * f);

    return lerp(
        lerp(lerp(VSHash31(i + float3(0, 0, 0)), VSHash31(i + float3(1, 0, 0)), u.x),
             lerp(VSHash31(i + float3(0, 1, 0)), VSHash31(i + float3(1, 1, 0)), u.x), u.y),
        lerp(lerp(VSHash31(i + float3(0, 0, 1)), VSHash31(i + float3(1, 0, 1)), u.x),
             lerp(VSHash31(i + float3(0, 1, 1)), VSHash31(i + float3(1, 1, 1)), u.x), u.y),
        u.z);
}

// 楕円体状の斬撃血飛沫ゾーン評価関数(中心座標・半径・飛散方向ベクトルから頂点ごとの被血強度と飛散ベクトルを算出)
void AccumulateBloodCluster(
    float3 worldPos,
    float3 clusterCenter,
    float3 radii,
    float3 slashDir,
    float  weight,
    inout float totalZone,
    inout float3 blendedDir)
{
    float3 d = (worldPos - clusterCenter) / radii;
    float distSq = dot(d, d);
    // ガウス＋滑らかな減衰で頂点密度の粗い石畳メッシュでも頂点間補間が途切れないようにする
    float influence = exp(-distSq * 1.45f) * weight;
    totalZone  += influence;
    blendedDir += slashDir * (influence + 0.001f);
}

VS_OUTPUT main(VS_INPUT VSInput)
{
    VS_OUTPUT ret;

    // 1. ローカル座標 → ワールド座標＆ワールド法線
    float4 lLocalPosition = float4(VSInput.pos, 1.0f);
    float3 worldPos = mul(lLocalPosition, g_base.localWorldMatrix);
    float3 worldNormal = normalize(mul(VSInput.norm, (float3x3)g_base.localWorldMatrix));

    // 2. スカイドーム(A_SkyDome)・背景樹木(C_Branch)・高所屋根への血付着を頂点シェーダ段階で除外
    float distFromStage = length(worldPos - g_stage_origin);
    float isNotSky      = step(distFromStage, 2550.0f);
    // C_Branchのみ material.diffuse.r == 1.00 (B_Mainは0.45, B_Waterは0.22, A_SkyDomeは0.40)
    float isNotTree     = step(g_common.material.diffuse.r, 0.80f);
    // 地面(Y≈-100)～障子・柱・外塀(Y≈+195)までの戦闘空間のみに血が飛び散るようにし、大屋根の上は汚さない
    float heightMask    = smoothstep(235.0f, 155.0f, worldPos.y) * smoothstep(-135.0f, -108.0f, worldPos.y);
    // 下向き天井面(軒裏など)には上から降る血が付きにくいよう法線補正
    float normalMask    = smoothstep(-0.65f, -0.10f, worldNormal.y);

    float surfaceEligible = isNotSky * isNotTree * heightMask * normalMask;

    // 3. 頂点シェーダによる3D斬撃血飛沫クラスター評価(石畳・庭石・生垣際・道場の障子や柱のところどころに配置)
    float  bloodZone = 0.0f;
    float3 sprayVec  = float3(0.707f, -0.15f, 0.69f);

    // [石畳手前～奥の道場入口前までの床面斬撃血痕クラスター]
    // 床メッシュ(Mesh[3])は頂点間隔が非常に広い長大ポリゴンを含むため、頂点法線・高さから床面頂点を判定して
    // 長大ポリゴンの中間(奥の石畳 Z≈350～950)でも頂点補間値が途切れないベース強度を頂点シェーダで付与する
    float isFloorSurface = smoothstep(0.65f, 0.90f, worldNormal.y)
                         * smoothstep(-115.0f, -103.0f, worldPos.y)
                         * smoothstep(-65.0f,  -86.0f,  worldPos.y);

    AccumulateBloodCluster(worldPos, float3(-125.0f, -96.0f, 120.0f), float3(250.0f, 95.0f, 230.0f), normalize(float3(-0.78f, 0.0f,  0.62f)), 0.90f, bloodZone, sprayVec);
    AccumulateBloodCluster(worldPos, float3( 130.0f, -96.0f, 195.0f), float3(250.0f, 95.0f, 240.0f), normalize(float3( 0.82f, 0.0f,  0.57f)), 0.92f, bloodZone, sprayVec);
    AccumulateBloodCluster(worldPos, float3( -45.0f, -96.0f, 480.0f), float3(420.0f, 95.0f, 480.0f), normalize(float3( 0.62f, 0.0f,  0.78f)), 0.95f, bloodZone, sprayVec);
    AccumulateBloodCluster(worldPos, float3(  55.0f, -96.0f, 780.0f), float3(480.0f, 95.0f, 520.0f), normalize(float3(-0.70f, 0.0f,  0.71f)), 1.02f, bloodZone, sprayVec);

    // 床面頂点には頂点間隔の粗さに負けず奥の床まで飛沫ゾーンが届くよう床ベースポテンシャルを保証
    bloodZone = max(bloodZone, isFloorSurface * 0.78f);

    // [左側の白い庭石の一部への鮮烈な血飛沫]
    AccumulateBloodCluster(worldPos, float3(-245.0f, -25.0f, 275.0f), float3(115.0f, 100.0f, 120.0f), normalize(float3(-0.65f, 0.42f, 0.63f)), 0.98f, bloodZone, sprayVec);

    // [右側の生垣・石畳縁へのワンポイント血飛沫]
    AccumulateBloodCluster(worldPos, float3( 245.0f, -40.0f, 355.0f), float3(155.0f, 110.0f, 165.0f), normalize(float3( 0.75f, 0.25f, 0.61f)), 1.02f, bloodZone, sprayVec);

    // [道場正面の白い漆喰壁・障子・柱への斬撃血飛沫(手前の障子Z≈950から奥の左右白壁Z≈1650までカバー)]
    AccumulateBloodCluster(worldPos, float3( -55.0f,  35.0f, 1180.0f), float3(195.0f, 140.0f, 380.0f), normalize(float3( 0.68f, 0.52f, 0.51f)), 1.15f, bloodZone, sprayVec);
    AccumulateBloodCluster(worldPos, float3(-445.0f,  90.0f, 1380.0f), float3(210.0f, 145.0f, 450.0f), normalize(float3(-0.72f, 0.58f, 0.38f)), 1.18f, bloodZone, sprayVec);
    AccumulateBloodCluster(worldPos, float3( 495.0f,  80.0f, 1380.0f), float3(210.0f, 145.0f, 450.0f), normalize(float3( 0.76f, 0.46f, 0.45f)), 1.16f, bloodZone, sprayVec);

    // [外塀や中庭のところどころに散る疎らなランダム3Dプロシージャル血飛沫パッチ]
    float3 scatterCoord = worldPos * (0.0052f * g_splatter_scale);
    float procPatch = smoothstep(0.68f, 0.90f, VSNoise3D(scatterCoord) * 0.68f + VSNoise3D(scatterCoord * 2.3f + 11.7f) * 0.32f);
    bloodZone = saturate((bloodZone * 0.84f + procPatch * 0.62f) * g_blood_amount) * surfaceEligible;

    // 4. 壁面・庭石側面など垂直に近い面では重力で血が下(-Y)へ垂れる係数を頂点法線から算出
    float wallVerticality = saturate(1.0f - abs(worldNormal.y) * 1.25f);

    // 5. 高密度メッシュ(庭石・柱・障子枠など)の濃厚な凝血箇所で頂点を法線方向へ微細に盛り上げる頂点変位
    float vertexClotNoise = VSNoise3D(worldPos * 0.085f);
    float clotBumpMask    = smoothstep(0.45f, 0.88f, bloodZone * vertexClotNoise) * surfaceEligible;
    worldPos += worldNormal * (clotBumpMask * g_clot_bump);

    // 6. DxLib標準マテリアル＆ライトと一致するステージ基本ライティングを頂点シェーダで計算
    // (スカイドーム・樹木は片側が黒く落ちないよう環境光ベースで均一に保つ)
    float3 viewNormal = normalize(mul(worldNormal, (float3x3)g_base.viewMatrix));
    float  ndotl      = saturate(dot(viewNormal, -g_common.light[0].direction));
    float  skyTreeNdotL = 0.65f + 0.35f * abs(dot(viewNormal, -g_common.light[0].direction));
    float3 litStandard = saturate(
        g_common.material.diffuse.rgb * g_common.light[0].diffuse * ndotl +
        g_common.material.ambientEmissive.rgb);
    float3 litSkyOrTree = saturate(
        g_common.material.diffuse.rgb * g_common.light[0].diffuse * skyTreeNdotL +
        g_common.material.ambientEmissive.rgb);
    float3 stageLight = (isNotSky * isNotTree > 0.5f) ? litStandard : litSkyOrTree;

    // 7. ビュー・プロジェクション変換
    float4 lWorldPosition = float4(worldPos, 1.0f);
    float4 lViewPosition;
    lViewPosition.w   = 1.0f;
    lViewPosition.xyz = mul(lWorldPosition, g_base.viewMatrix);
    ret.svPos = mul(lViewPosition, g_base.projectionMatrix);

    ret.uv         = VSInput.uv0.xy;
    ret.worldPos   = worldPos;
    ret.normal     = worldNormal;
    ret.stageLight = stageLight;
    ret.bloodField = float4(bloodZone, wallVerticality, clotBumpMask, surfaceEligible);
    ret.sprayDir   = normalize(sprayVec);
    ret.diffuse    = VSInput.diffuse;

    return ret;
}
