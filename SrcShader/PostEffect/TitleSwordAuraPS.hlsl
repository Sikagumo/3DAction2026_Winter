// VS/PS共通 (タイトル近接カメラ専用・峰と刃先の双方から激しく立ち昇る高解像度な暗赤＆漆黒の呪炎PS)
#include "../Common/VertexToPixelHeader.hlsli"

// IN
#define PS_INPUT VertexToPixelAura

// PS
#include "../Common/Pixel/PixelShader3DHeader.hlsli"

SamplerState g_auraSampler : register(s4);
Texture2D    g_auraTexture : register(t4);

cbuffer cbTitleSwordAuraPS : register(b4)
{
    float3 g_camera_pos;
    float  g_time;

    float4 g_core_color;   // 呪炎の暗赤カラー(rgb) + 基本アルファ倍率(a)
    float4 g_dark_color;   // 漆黒の瘴気カラー(rgb) + コントラスト係数(a)
    float4 g_aura_param;   // x:空間周波数スケール, y:流速, z:炎基準しきい値, w:レイヤー種別(0:外層黒紅炎, 1:中層暗赤主炎, 2:内層濃血炎核)
}

float Hash31(float3 p)
{
    p = frac(p * 0.1031f);
    p += dot(p, p.yzx + 33.33f);
    return frac((p.x + p.y) * p.z);
}

float Noise3D(float3 p)
{
    float3 i = floor(p);
    float3 f = frac(p);
    float3 u = f * f * (3.0f - 2.0f * f);

    return lerp(
        lerp(lerp(Hash31(i + float3(0, 0, 0)), Hash31(i + float3(1, 0, 0)), u.x),
             lerp(Hash31(i + float3(0, 1, 0)), Hash31(i + float3(1, 1, 0)), u.x), u.y),
        lerp(lerp(Hash31(i + float3(0, 0, 1)), Hash31(i + float3(1, 0, 1)), u.x),
             lerp(Hash31(i + float3(0, 1, 1)), Hash31(i + float3(1, 1, 1)), u.x), u.y),
        u.z);
}

float Fbm3D(float3 p)
{
    float sum = 0.0f;
    float amp = 0.50f;
    [unroll]
    for (int i = 0; i < 5; i++)
    {
        sum += Noise3D(p) * amp;
        p   = p * 2.07f + float3(13.7f, 7.3f, 19.1f);
        amp *= 0.50f;
    }
    return sum;
}

float RidgedFbm3D(float3 p)
{
    float sum    = 0.0f;
    float amp    = 0.52f;
    float weight = 1.0f;
    [unroll]
    for (int i = 0; i < 5; i++)
    {
        float n = 1.0f - abs(Noise3D(p) * 2.0f - 1.0f);
        n = n * n * weight;
        weight = saturate(n * 1.95f);
        sum += n * amp;
        p   = p * 2.13f + float3(5.9f, 17.3f, 11.7f);
        amp *= 0.50f;
    }
    return saturate(sum);
}

float4 main(PS_INPUT PSInput) : SV_TARGET
{
    // edgeRatio: 0.0(刀身中心軸) ～ 1.0(最外周ポリゴン境界)
    float edgeRatio = saturate(PSInput.waveFactor);

    if (PSInput.bladeMask <= 0.005f || edgeRatio >= 0.985f)
    {
        discard;
    }

    float t = g_time * g_aura_param.y;

    // 1. 反り補正済みの刀身空間(PSInput.localPos = {relX, relY, z})で評価する超高精細3D炎流体
    // 外側へ噴き出しつつ切っ先方向へ激しく流れる炎のベクトル
    float outwardSign = (PSInput.localPos.y >= 0.0f) ? 1.0f : -1.0f;

    float3 pTongue = float3(
        PSInput.localPos.x * 110.0f,
        PSInput.localPos.y * 115.0f,
        -PSInput.localPos.z * 24.0f
    ) * g_aura_param.x;

    float3 pFine = float3(
        PSInput.localPos.x * 230.0f,
        PSInput.localPos.y * 240.0f,
        -PSInput.localPos.z * 56.0f
    ) * g_aura_param.x;

    // 刀身から外側へ噴き出しながら切っ先方向へ駆け上がるアドベクション(移流)
    float3 flowTongue = float3(0.0f, -outwardSign * t * 1.35f, -t * 3.10f);
    float3 flowFine   = float3(t * 0.45f, -outwardSign * t * 2.30f, -t * 4.90f);

    float warp1 = Fbm3D(pTongue * 0.85f + flowTongue);
    float warp2 = Fbm3D(pTongue * 0.85f + flowTongue + float3(23.7f, 41.3f, 13.1f));
    float3 warpVec = float3(warp1 - 0.5f, warp2 - 0.5f, (warp1 - 0.5f) * 0.85f);

    // 0～1フルレンジの明確な炎の舌マップ＋高精細フィラメント
    float rawTongue = Fbm3D(pTongue * 1.15f + warpVec * 1.95f + flowTongue * 1.15f);
    float tongueMap = smoothstep(0.30f, 0.70f, rawTongue);

    float ridgeMap  = RidgedFbm3D(pFine * 1.05f + warpVec * 2.65f + flowFine);
    float wispMap   = smoothstep(0.28f, 0.72f, Fbm3D(pFine * 1.90f + flowFine * 1.30f));

    // Aura03_Tテクスチャも反りに沿ったUVで高密度合成
    float bladeU  = -PSInput.localPos.z * (g_aura_param.x * 11.5f);
    float aroundV = (PSInput.localPos.y * 46.0f + PSInput.localPos.x * 32.0f) * g_aura_param.x;
    float2 uvVein = frac(float2(aroundV + (warp1 - 0.5f) * 0.70f, bladeU - t * 1.95f));
    float texVein = g_auraTexture.Sample(g_auraSampler, uvVein).r;

    float filament = saturate(max(ridgeMap, pow(saturate(texVein), 1.5f) * 0.88f));

    // 総合的な炎エネルギー[0.0 ～ 1.0]
    float fireField = saturate(tongueMap * 0.52f + pow(filament, 1.30f) * 0.36f + wispMap * 0.18f - 0.04f);

    // 2. カメラ角度に依存しない厳密なedgeRatioベースの炎切り出し！
    // edgeRatio = 0.0(刀身中心) ～ 0.45(刃縁) ～ 1.0(最外周ポリゴン境界)
    // 外周(edgeRatio -> 1.0)へ向かうほど閾値が0.92まで上昇するため、強い炎の舌だけが鋭く突き出し、
    // かつedgeRatio = 0.98手前で100%確実にalpha = 0へ収束する(ポリゴン直線エッジが絶対に出ない！)
    float outerProgress    = smoothstep(0.32f, 0.96f, edgeRatio);
    float dynamicThresh    = lerp(g_aura_param.z, 0.90f, pow(outerProgress, 1.25f));
    float softPolygonGuard = smoothstep(0.985f, 0.76f, edgeRatio);
    float flameTongueAlpha = smoothstep(dynamicThresh, dynamicThresh + 0.12f, fireField) * softPolygonGuard;

    // 刀身中心(edgeRatio < 0.42)は高解像度な黒鉄・血晶の刀身ディテールが鮮明に映えるよう抜き、鋭い暗紅の炎筋だけを這わせる
    float rimRing      = smoothstep(0.24f, 0.58f, edgeRatio);
    float bladeLicks   = pow(filament, 2.8f) * 0.48f;
    float centerHollow = saturate(rimRing * 1.25f + bladeLicks);

    // 暗血色の火の粉
    float emberNoise = Noise3D(pFine * 3.8f + flowFine * 1.9f);
    float darkEmber  = smoothstep(0.86f, 0.96f, emberNoise) * filament;

    // 炎内部が単色ベタ塗りにならず、高解像度な「漆黒の煙の谷間」と「暗赤色の炎の尾根」が鮮明に浮き出る3段階コントラスト
    float tongueHeat = saturate((fireField - dynamicThresh) / 0.32f);
    float coreHeat   = saturate(pow(filament, 1.75f) * 0.68f + pow(tongueMap, 1.4f) * 0.32f + tongueHeat * 0.25f);
    float flicker    = 0.88f + 0.12f * sin(g_time * 7.6f - PSInput.localPos.z * 24.0f);

    float3 finalRgb   = float3(0.0f, 0.0f, 0.0f);
    float  finalAlpha = 0.0f;

    if (g_aura_param.w < 0.5f)
    {
        // [外層: 漆黒の瘴気煙を主体に、暗血色の炎脈が走る重厚な外炎]
        float darkRedRatio = smoothstep(0.42f, 0.95f, coreHeat);
        finalRgb   = lerp(g_dark_color.rgb, g_core_color.rgb * 0.90f, darkRedRatio) * flicker;
        finalAlpha = saturate(flameTongueAlpha * centerHollow * PSInput.bladeMask * g_core_color.a * 1.25f);
    }
    else if (g_aura_param.w < 1.5f)
    {
        // [中層: 漆黒の谷間と濃厚な暗赤色の炎筋が高精細に絡み合う主呪炎]
        float darkRedRatio = smoothstep(0.32f, 0.88f, coreHeat);
        float3 deepCrimson = g_core_color.rgb * (0.65f + 0.75f * pow(filament, 1.85f));
        finalRgb   = lerp(g_dark_color.rgb, deepCrimson, darkRedRatio) * flicker;
        finalRgb  += float3(0.52f, 0.014f, 0.022f) * darkEmber * 1.10f;
        finalAlpha = saturate(flameTongueAlpha * centerHollow * PSInput.bladeMask * g_core_color.a * 1.35f);
    }
    else
    {
        // [内層: 刀身際で鋭く脈打つ暗血の炎芯フィラメント(高精細な炎の筋を際立たせる)]
        float veinCore  = pow(saturate(filament * 0.96f + tongueHeat * 0.20f), 2.35f);
        float innerMask = flameTongueAlpha * saturate(rimRing * 0.95f + pow(filament, 2.2f) * 0.90f);
        float3 darkBloodFire = g_core_color.rgb * (0.20f + 1.25f * veinCore)
                             + float3(0.38f, 0.010f, 0.016f) * pow(filament, 2.8f)
                             + float3(0.56f, 0.016f, 0.024f) * darkEmber;
        finalRgb   = darkBloodFire * flicker;
        finalAlpha = saturate(innerMask * PSInput.bladeMask * g_core_color.a * 1.25f);
    }

    if (finalAlpha < 0.005f)
    {
        discard;
    }

    return float4(finalRgb, saturate(finalAlpha));
}
