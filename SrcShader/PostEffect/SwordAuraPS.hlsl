// VS/PS共通
#include "../Common/VertexToPixelHeader.hlsli"

// IN
#define PS_INPUT VertexToPixelAura

// PS
#include "../Common/Pixel/PixelShader3DHeader.hlsli"

// 呪詛ノイズ・オーラ模様テクスチャ(ModelMaterial::SetTextureBufでスロット3,4に割当)
SamplerState g_noiseSampler : register(s3);
Texture2D    g_noiseTexture : register(t3);

SamplerState g_auraSampler  : register(s4);
Texture2D    g_auraTexture  : register(t4);

// 定数バッファ：スロット4番目 (ModelRenderer::CONSTANT_BUF_SLOT_BEGIN_PS)
cbuffer cbSwordAuraPS : register(b4)
{
    float3 g_camera_pos;   // カメラのワールド座標
    float  g_time;         // 経過時間

    float4 g_core_color;   // 呪いの深紅カラー(rgb) + 基本アルファ倍率(a)
    float4 g_dark_color;   // 漆黒の瘴気カラー(rgb) + リム減衰指数(a)
    float4 g_aura_param;   // x:UVスケール, y:スクロール速度, z:浸食しきい値, w:レイヤー種別(0:外層黒瘴気, 1:中層赤黒炎, 2:内層深紅核)
}

// プロシージャルな呪炎タービュランス(刀身全体で途切れず細かい炎の揺らぎを生成)
float CalcCurseFlameNoise(float2 p, float t)
{
    float n = 0.0f;
    n += (1.0f - abs(sin(p.x * 6.2831f + sin(p.y * 4.5f - t * 1.7f) * 1.6f))) * 0.45f;
    n += (1.0f - abs(sin(p.y * 9.4247f - t * 2.9f + cos(p.x * 11.0f + t) * 1.3f))) * 0.32f;
    n += (0.5f + 0.5f * sin((p.x * 17.0f - p.y * 13.0f) - t * 4.3f)) * 0.23f;
    return saturate(n);
}

float4 main(PS_INPUT PSInput) : SV_TARGET
{
    // 柄の部分は描画しない
    if (PSInput.bladeMask <= 0.005f)
    {
        discard;
    }

    float3 norm = normalize(PSInput.normal);
    float3 toEye = normalize(g_camera_pos - PSInput.worldPos);
    float ndotv = abs(dot(norm, toEye));

    // 刀身ローカル座標に沿った連続呪詛UV (z:鍔→切っ先、xy:刀身断面周囲)
    float bladeU = -PSInput.localPos.z * g_aura_param.x;
    float aroundV = (atan2(PSInput.localPos.y, PSInput.localPos.x) * 0.1591549f + 0.5f) * 2.0f
                  + (PSInput.localPos.y * 10.0f);

    float t = g_time * g_aura_param.y;

    // テクスチャノイズ + プロシージャル呪炎タービュランスを融合
    float2 uvN1 = frac(float2(aroundV * 0.55f + sin(bladeU * 2.2f - t) * 0.15f, bladeU - t * 0.90f));
    float2 uvN2 = frac(float2(aroundV * 0.95f - t * 0.31f, bladeU * 1.65f - t * 1.55f));
    float texSmoke = g_noiseTexture.Sample(g_noiseSampler, uvN1).r * 0.60f
                   + g_noiseTexture.Sample(g_noiseSampler, uvN2).r * 0.40f;

    float procFlame = CalcCurseFlameNoise(float2(aroundV * 0.45f, bladeU), t * 2.2f);
    float miasma = saturate(texSmoke * 0.50f + procFlame * 0.50f);

    // 呪いの血管・稲妻状の亀裂模様
    float2 uvVein = frac(float2(aroundV * 0.70f + (miasma - 0.5f) * 0.40f, bladeU * 1.25f - t * 1.30f));
    float texVein = g_auraTexture.Sample(g_auraSampler, uvVein).r;
    float procVein = pow(1.0f - abs(sin(aroundV * 4.5f + sin(bladeU * 5.5f - t * 3.1f) * 2.1f)), 3.0f);
    float vein = saturate(max(texVein * 0.85f, procVein * 0.75f));

    // シルエット境界(ndotv→0)をノイズで激しく食い千切り、丸い輪郭ではなく「千切れ飛ぶ黒い瘴気と赤い炎」にする
    float silhouetteErode = saturate(ndotv * 1.75f + (miasma - 0.48f) * 1.15f + PSInput.waveFactor * 0.25f);
    float edgeWisp = smoothstep(0.08f, 0.58f, silhouetteErode);

    float rimFactor = pow(saturate(1.0f - ndotv), max(g_dark_color.a, 0.5f));
    float curseDensity = saturate(miasma * 0.50f + vein * 0.30f + PSInput.waveFactor * 0.35f);

    // 不気味な明滅
    float flicker = 0.88f + 0.12f * sin(g_time * 7.1f + bladeU * 3.5f);

    float3 finalRgb = float3(0.0f, 0.0f, 0.0f);
    float  finalAlpha = 0.0f;

    if (g_aura_param.w < 0.5f)
    {
        // [レイヤー0: 外層・漆黒の瘴気] 刀身の周囲を黒煙のように包み込み、縁に暗い血の色が滲む
        float mask = smoothstep(g_aura_param.z, g_aura_param.z + 0.36f, curseDensity);
        float darkCrimsonEdge = saturate(pow(vein, 1.8f) * 0.55f + (1.0f - edgeWisp) * 0.35f);
        finalRgb = lerp(g_dark_color.rgb, g_core_color.rgb * 0.55f, darkCrimsonEdge);
        finalAlpha = mask * edgeWisp * PSInput.bladeMask * g_core_color.a * flicker;
    }
    else if (g_aura_param.w < 1.5f)
    {
        // [レイヤー1: 中層・赤黒い呪いの炎] 刀身全体に沿って深紅の呪炎と漆黒の影が絡み合う主オーラ
        float mask = smoothstep(g_aura_param.z, g_aura_param.z + 0.30f, curseDensity + rimFactor * 0.22f);
        float crimsonFlame = saturate(pow(saturate(vein * 0.65f + procFlame * 0.55f + PSInput.waveFactor * 0.40f), 1.35f));
        // 黒い瘴気の筋をしっかり残しつつ鮮やかな深紅の炎を浮かび上がらせる
        finalRgb = lerp(g_dark_color.rgb, g_core_color.rgb, crimsonFlame) * flicker;
        finalAlpha = mask * edgeWisp * PSInput.bladeMask * g_core_color.a;
    }
    else
    {
        // [レイヤー2: 内層・灼熱する呪血の核(加算合成)] 刀身の刃筋に沿って走る真紅の呪紋・閃光
        float veinCore = pow(saturate(vein * 0.75f + procFlame * 0.45f), 1.75f);
        float intensity = (0.40f + 0.60f * veinCore) * (0.55f + 0.45f * PSInput.waveFactor + rimFactor * 0.65f);
        float mask = smoothstep(g_aura_param.z, g_aura_param.z + 0.28f, curseDensity + 0.12f);
        float3 hotCrimson = g_core_color.rgb + float3(0.30f, 0.06f, 0.03f) * pow(vein, 2.6f);
        finalRgb = hotCrimson * intensity * flicker;
        finalAlpha = saturate(mask * edgeWisp * PSInput.bladeMask * g_core_color.a);
    }

    if (finalAlpha < 0.005f)
    {
        discard;
    }

    return float4(finalRgb, saturate(finalAlpha));
}
