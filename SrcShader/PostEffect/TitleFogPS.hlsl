#include "../Common/Pixel/PixelShader2DHeader.hlsli"

// スロット0 (tex) : 3D描画済み(ステージ血飛沫＋高解像度呪刀)のタイトル画面メインスクリーン

// 定数バッファ：スロット4番目 (PixelRenderer::CONSTANT_BUF_SLOT_BEGIN_PS)
cbuffer cbTitleFogPS : register(b4)
{
    float  g_time;          // 経過時間(霧の流動・渦巻きアニメーション用)
    float  g_fog_density;   // 画面全体の霧の濃さ (標準 1.0)
    float  g_flow_speed;    // 霧が流れる速度倍率 (標準 1.0)
    float  g_aspect;        // 画面アスペクト比 (1600.0 / 900.0)

    float3 g_crimson_color; // 赤黒い霧の暗赤色成分
    float  g_refract_amp;   // 霧の揺らぎによる背景の微細屈折量

    float3 g_miasma_color;  // 赤黒い霧の漆黒成分
    float  g_vignette_str;  // 画面外周から立ち込める濃霧ビネット強度
}

float Hash21(float2 p)
{
    p = frac(p * float2(123.34f, 456.21f));
    p += dot(p, p + 45.32f);
    return frac(p.x * p.y);
}

float Noise2D(float2 p)
{
    float2 i = floor(p);
    float2 f = frac(p);
    float2 u = f * f * (3.0f - 2.0f * f);

    float a = Hash21(i);
    float b = Hash21(i + float2(1.0f, 0.0f));
    float c = Hash21(i + float2(0.0f, 1.0f));
    float d = Hash21(i + float2(1.0f, 1.0f));

    return lerp(lerp(a, b, u.x), lerp(c, d, u.x), u.y);
}

// 回転行列を挟んだ5オクターブFBM(格子アーティファクトのない滑らかな霧の流体模様)
float FogFbm(float2 p)
{
    float sum = 0.0f;
    float amp = 0.50f;
    float2x2 rot = float2x2(0.80f, -0.60f, 0.60f, 0.80f);

    [unroll]
    for (int i = 0; i < 5; ++i)
    {
        sum += Noise2D(p) * amp;
        p = mul(p, rot) * 2.04f + float2(13.7f, 9.2f);
        amp *= 0.50f;
    }
    return sum;
}

// 鋭く筋状にたなびく霧の帯用リッジFBM
float FogRidgedFbm(float2 p)
{
    float sum = 0.0f;
    float amp = 0.50f;
    float2x2 rot = float2x2(0.78f, 0.62f, -0.62f, 0.78f);

    [unroll]
    for (int i = 0; i < 4; ++i)
    {
        float n = 1.0f - abs(Noise2D(p) * 2.0f - 1.0f);
        sum += (n * n) * amp;
        p = mul(p, rot) * 2.12f + float2(7.1f, 19.3f);
        amp *= 0.50f;
    }
    return saturate(sum);
}

float4 main(PS_INPUT PSInput) : SV_TARGET
{
    float2 uv = PSInput.uv;
    float  t  = g_time * g_flow_speed;

    // アスペクト比補正済みの霧空間座標(横にたなびく自然な霧の比率に調整)
    float2 p = float2(uv.x * g_aspect, uv.y);

    // -------------------------------------------------------------------------
    // 1. 3層パララックス＋2段階ドメインワーピングによる「生き物のように渦巻き流れる霧」
    // -------------------------------------------------------------------------
    // [遠景層] 画面全体をゆったりと大きくうねりながら左方向＋僅かに上へ流れる濃霧
    float2 flowBack = float2(-t * 0.110f, -t * 0.028f);
    float2 warp1 = float2(
        FogFbm(p * 1.45f + flowBack * 0.8f),
        FogFbm(p * 1.45f + flowBack * 0.8f + float2(5.2f, 1.3f))
    ) - 0.5f;
    float fogBack = smoothstep(0.32f, 0.68f, FogFbm(p * 1.85f + warp1 * 1.45f + flowBack));

    // [中景層] 異なる速度と渦で画面全体を横切る赤黒い霧の雲海(遠景と干渉して常に形がダイナミックに変化する)
    float2 flowMid = float2(-t * 0.225f, sin(t * 0.55f + p.x * 1.6f) * 0.055f - t * 0.048f);
    float2 warp2 = float2(
        FogFbm(p * 2.55f + warp1 * 0.85f + flowMid),
        FogFbm(p * 2.55f - warp1 * 0.85f + flowMid + float2(11.4f, 7.8f))
    ) - 0.5f;
    float fogMid = smoothstep(0.31f, 0.69f, FogFbm(float2(p.x * 2.30f, p.y * 3.00f) + warp2 * 1.65f + flowMid * 1.25f));

    // [前景層] 手前を素早く流れてたなびく繊細な赤黒い霧の帯・怨念の筋
    float2 flowFront = float2(-t * 0.360f, -t * 0.085f);
    float fogWisps = FogRidgedFbm(float2(p.x * 3.00f, p.y * 4.20f) + warp2 * 2.00f + flowFront);

    // -------------------------------------------------------------------------
    // 2. 霧の揺らぎによる背景の微細な空間屈折(陽炎・瘴気の空気感)
    // -------------------------------------------------------------------------
    float2 refractOffset = (warp1 * 0.45f + warp2 * 0.55f) * g_refract_amp;
    float2 sceneUV = clamp(uv + refractOffset, 0.001f, 0.999f);
    float3 sceneCol = tex.Sample(texSampler, sceneUV).rgb;

    // -------------------------------------------------------------------------
    // 3. 画面全体への霧の分布プロファイル(上部～中央～足元まで全体に漂わせつつ立体的な濃淡を作る)
    // -------------------------------------------------------------------------
    // 3層のコントラスト伸長済み流体ノイズを合成し、濃い霧の塊と晴れ間をはっきり作って「霧のうねり・移動」を鮮明に見せる
    float rawFog = fogBack * 0.42f + fogMid * 0.40f + pow(fogWisps, 1.25f) * 0.34f;
    float billowFog = smoothstep(0.16f, 0.82f, rawFog);

    // 画面全体(空～道場～石畳)に霧を漂わせつつ、地面側と外周では一層濃く立ち込める分布
    float groundMist = lerp(0.80f, 1.22f, smoothstep(0.10f, 0.96f, uv.y));
    float2 centeredUV = (uv - 0.5f) * float2(g_aspect, 1.0f);
    float vignette = smoothstep(0.26f, 1.05f, length(centeredUV)) * g_vignette_str;

    // 最終的な霧の不透明度(背景ステージをより重厚な暗闇と赤黒い霧で包み込む)
    float fogAlpha = saturate((billowFog * groundMist * 0.78f + vignette * (0.34f + 0.50f * fogBack)) * g_fog_density);

    // -------------------------------------------------------------------------
    // 4. 「より暗い赤黒い霧」の色調設計(深い漆黒の闇霧と重厚な暗血色の霧帯)
    // -------------------------------------------------------------------------
    // 漆黒の領域を広めにとり、うねりの尾根のみが暗く不気味な血色に浮かび上がるようにする
    float crimsonSwirl = smoothstep(0.32f, 0.84f, fogMid * 0.54f + fogWisps * 0.62f);

    float pulse = 0.90f + 0.10f * sin(t * 1.35f + p.x * 2.0f);
    float crimsonMix = saturate(crimsonSwirl * 0.78f * pulse);

    float3 fogColor = lerp(g_miasma_color, g_crimson_color, crimsonMix);
    // 霧の筋のハイライトも明るくなりすぎない渋い暗赤色に抑える
    fogColor += g_crimson_color * pow(fogWisps, 2.6f) * 0.28f * billowFog;

    // 背景ステージ全体の露出をもう一段暗く落とし、手前に描画される剣シェーダが鮮烈に際立つようにする
    float3 darkenedScene = sceneCol * lerp(0.74f, 0.30f, saturate(fogAlpha * (1.05f - crimsonMix * 0.25f)));
    float3 finalCol = lerp(darkenedScene, fogColor, fogAlpha);

    return float4(saturate(finalCol), 1.0f);
}
