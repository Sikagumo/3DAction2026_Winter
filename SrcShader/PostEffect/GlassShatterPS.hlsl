#include "../Common/Pixel/PixelShader2DHeader.hlsli"

// スロット0 (tex)          : 現在のゲーム画面(暗めの半透明背景として表示)
// スロット1 (g_captureTex) : 撃破瞬間のキャプチャ画面(飛び散るガラス破片に映り込む映像)
Texture2D    g_captureTex     : register(t1);
SamplerState g_captureSampler : register(s1);

// 定数バッファ：スロット4番目 (PixelRenderer::CONSTANT_BUF_SLOT_BEGIN_PS)
cbuffer cbGlassShatter : register(b4)
{
    float g_progress;      // 全体進行度 (0.0:開始 ～ 0.28:ひび割れ完了 ～ 1.0:破片飛散完了)
    float g_refract_scale; // 破片のUV屈折ズレ倍率
    float g_bg_dark_alpha; // 背景の暗め半透明アルファ (例: 0.62 = 62%の黒半透明オーバーレイ)
    float g_aspect;        // 画面アスペクト比 (width / height)

    float g_seed;          // 乱数シードオフセット
    float g_blood_scale;   // 亀裂の赤黒い血滲み強度
    float2 g_padding;
}

#define SHARD_GRID_SCALE 5.2f

float2 Hash22(float2 p)
{
    float2 q = float2(dot(p, float2(127.1f, 311.7f)), dot(p, float2(269.5f, 183.3f)));
    return frac(sin(q + g_seed) * 43758.5453f);
}

float Hash21(float2 p)
{
    return frac(sin(dot(p, float2(41.3f, 289.1f)) + g_seed) * 43758.5453f);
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

// 破片内部に走る細かいヒビ用の軽量ボロノイ境界距離
float FineCrackDist(float2 x)
{
    float2 n = floor(x);
    float2 f = frac(x);
    float d1 = 8.0f;
    float d2 = 8.0f;

    [unroll]
    for (int j = -1; j <= 1; j++)
    {
        [unroll]
        for (int i = -1; i <= 1; i++)
        {
            float2 g = float2((float)i, (float)j);
            float2 o = 0.15f + 0.70f * Hash22(n + g + 31.0f);
            float2 r = g + o - f;
            float d = length(r);
            if (d < d1)
            {
                d2 = d1;
                d1 = d;
            }
            else if (d < d2)
            {
                d2 = d;
            }
        }
    }
    return (d2 - d1);
}

float4 main(PS_INPUT PSInput) : SV_TARGET
{
    float prog = saturate(g_progress);

    // 1. 背景レイヤー：現在のゲーム画面に「暗めの半透明」黒レイヤーを重ねた色
    float3 liveScene = tex.Sample(texSampler, PSInput.uv).rgb;
    float bgDarkRate = saturate(g_bg_dark_alpha) * smoothstep(0.0f, 0.25f, prog);
    float3 darkOverlayColor = float3(0.02f, 0.015f, 0.025f);
    float3 bgColor = lerp(liveScene, darkOverlayColor, bgDarkRate);

    if (prog <= 0.001f)
    {
        return float4(liveScene, 1.0f);
    }

    // 進行度を2フェーズに分割
    // フェーズ1 (0.00 ～ 0.11): 一瞬で画面全体に鋭いひびが入る
    // フェーズ2 (0.11 ～ 1.00): すぐにガラス破片が回転・落下しながら勢いよく飛び散る
    float crackPhase   = saturate(prog / 0.09f);
    float scatterPhase = saturate((prog - 0.11f) / 0.89f);
    float impactFlash  = exp(-prog * 22.0f) * smoothstep(0.0f, 0.02f, prog);

    // 全ての破片が画面外へ飛び散り終えた後は暗めの半透明背景のみを返す
    if (scatterPhase >= 0.999f)
    {
        return float4(saturate(bgColor), 1.0f);
    }

    float2 aspectVec = float2(g_aspect, 1.0f);
    float2 centered  = (PSInput.uv - 0.5f) * aspectVec;

    // 自然なガラス割れ形状にするための微小ドメインワープ
    float2 warp = float2(
        Noise2D(centered * 5.0f + 3.1f) - 0.5f,
        Noise2D(centered * 5.0f + 11.7f) - 0.5f
    ) * 0.035f;
    float2 wp = centered + warp;

    // 飛散中の破片の逆軌道推定によって探索中心セルを求め、周囲5x5セルの破片を判定する
    float2 estOrig = (wp - float2(0.0f, 1.28f * scatterPhase * scatterPhase)) / (1.0f + 0.78f * scatterPhase);
    float2 baseCell = floor(estOrig * SHARD_GRID_SCALE);

    bool   hitShard       = false;
    float  bestDepth      = -999.0f;
    float  hitEdgeDist    = 1.0f;
    float2 hitOrigWP      = wp;
    float2 hitTilt        = float2(0.0f, 0.0f);
    float  hitTumbleGlint = 0.0f;
    float  hitShardAlpha  = 1.0f;
    float  hitSt          = 0.0f;

    [unroll]
    for (int cy = -2; cy <= 2; cy++)
    {
        [unroll]
        for (int cx = -2; cx <= 2; cx++)
        {
            float2 cell = baseCell + float2((float)cx, (float)cy);
            float2 rnd2 = Hash22(cell);
            float  rnd1 = Hash21(cell + 19.3f);

            // 破片の元シード位置(wp空間)
            float2 seedGrid = cell + 0.14f + 0.72f * rnd2;
            float2 seedOrig = seedGrid / SHARD_GRID_SCALE;

            // 中央に近い破片から素早く弾け飛ぶ時間差(staggerを短くして即座に飛散させる)
            float stagger = saturate(length(seedOrig) * 0.07f + rnd1 * 0.05f);
            float st = (scatterPhase <= 0.0f) ? 0.0f : saturate((scatterPhase - stagger) / max(1.0f - stagger, 0.001f));

            if (st < 0.995f)
            {
                // 放射状の飛散初速 ＋ ランダムばらつき ＋ 重力落下(+Y方向)
                float2 radialDir = normalize(seedOrig + float2(0.0001f, 0.0001f));
                float2 randDir   = Hash22(cell + 73.1f) * 2.0f - 1.0f;
                float2 vel       = radialDir * (0.52f + 0.54f * rnd1) + randDir * 0.24f;
                float2 grav      = float2(0.0f, 1.42f * st * st);

                float2 seedNow = seedOrig + vel * st + grav;
                float2 rel     = wp - seedNow;

                // バウンディング半径による高速カリング
                if (dot(rel, rel) < 0.062f)
                {
                    // 2D回転 ＋ 3D回転(タンブルによる幅の伸縮) ＋ 奥行き縮小
                    float spinSpeed = (rnd2.x - 0.5f) * 7.5f;
                    float rotAngle  = spinSpeed * st;
                    float ca = cos(-rotAngle);
                    float sa = sin(-rotAngle);
                    float2 localP = float2(rel.x * ca - rel.y * sa, rel.x * sa + rel.y * ca);

                    float tumble    = cos(st * (3.2f + 5.0f * rnd2.y));
                    float tiltScale = (st > 0.0f) ? max(0.20f, abs(tumble)) : 1.0f;
                    float shrink    = 1.0f - st * 0.22f;

                    localP.x /= (tiltScale * shrink);
                    localP.y /= shrink;

                    // 飛散前の元のガラス平面座標へ逆変換
                    float2 origWP   = seedOrig + localP;
                    float2 origGrid = origWP * SHARD_GRID_SCALE;

                    // この破片のボロノイ多角形内部に入っているか厳密境界距離を算出
                    float2 mr = seedGrid - origGrid;
                    float minBorder = 8.0f;

                    [unroll]
                    for (int ny = -1; ny <= 1; ny++)
                    {
                        [unroll]
                        for (int nx = -1; nx <= 1; nx++)
                        {
                            if (nx != 0 || ny != 0)
                            {
                                float2 nb = cell + float2((float)nx, (float)ny);
                                float2 nbSeed = nb + 0.14f + 0.72f * Hash22(nb);
                                float2 r = nbSeed - origGrid;
                                float border = dot(0.5f * (mr + r), normalize(r - mr));
                                minBorder = min(minBorder, border);
                            }
                        }
                    }

                    // minBorder > 0 ならこのガラス破片のポリゴン内部
                    if (minBorder > 0.0f && rnd1 > bestDepth)
                    {
                        hitShard       = true;
                        bestDepth      = rnd1;
                        hitEdgeDist    = minBorder / SHARD_GRID_SCALE;
                        hitOrigWP      = origWP - warp;
                        hitTilt        = randDir;
                        hitTumbleGlint = (st > 0.0f) ? pow(saturate(1.0f - abs(tumble)), 3.0f) : 0.0f;
                        hitShardAlpha  = 1.0f - smoothstep(0.75f, 0.99f, st);
                        hitSt          = st;
                    }
                }
            }
        }
    }

    // 破片が存在しない隙間ピクセルは「暗めの半透明背景」をそのまま表示
    if (!hitShard)
    {
        return float4(saturate(bgColor), 1.0f);
    }

    // 破片が保持している元の画面UV ＋ 破片ごとの屈折ズレ・RGB色収差
    float2 origUV = hitOrigWP / aspectVec + 0.5f;

    // 画面中央の斜め主亀裂ラインからの距離でひび伝播タイミングを制御
    float2 slashDir    = normalize(float2(0.90f, 0.43f));
    float2 slashPerp   = float2(-slashDir.y, slashDir.x);
    float  distToSlash = abs(dot(hitOrigWP, slashPerp));
    float  crackAppear = smoothstep(distToSlash * 0.65f - 0.05f, distToSlash * 0.65f + 0.15f, crackPhase * 1.35f);

    float2 uvShift = hitTilt * 0.018f * g_refract_scale * crackAppear;
    float2 uvR = clamp(origUV + uvShift * 1.15f, 0.002f, 0.998f);
    float2 uvG = clamp(origUV + uvShift * 1.00f, 0.002f, 0.998f);
    float2 uvB = clamp(origUV + uvShift * 0.85f, 0.002f, 0.998f);

    float3 shardCol;
    shardCol.r = g_captureTex.Sample(g_captureSampler, uvR).r;
    shardCol.g = g_captureTex.Sample(g_captureSampler, uvG).g;
    shardCol.b = g_captureTex.Sample(g_captureSampler, uvB).b;

    // 破片内部に走る細かい副次ヒビ(破片と一緒に回転・移動する)
    float subCrack = FineCrackDist((hitOrigWP + warp) * 13.5f) / 13.5f;
    float combinedEdge = min(hitEdgeDist, subCrack * 1.35f);

    // ガラスらしい僅かな冷色ティントと断面ベベル反射
    float luma = dot(shardCol, float3(0.299f, 0.587f, 0.114f));
    shardCol = lerp(shardCol, float3(luma, luma, luma) * float3(0.95f, 0.92f, 0.98f), 0.28f * crackAppear);

    // 破片の縁の白いガラス反射・亀裂の隙間・赤黒い血滲み
    float crackGap  = (1.0f - smoothstep(0.0f, 0.0028f, hitEdgeDist)) * crackAppear * (1.0f - saturate(hitSt * 3.0f));
    float whiteRim  = (1.0f - smoothstep(0.0005f, 0.0055f, combinedEdge)) * crackAppear;
    float bevelGlow = exp(-hitEdgeDist * 95.0f) * crackAppear;

    shardCol = lerp(shardCol, float3(0.03f, 0.005f, 0.01f), crackGap * 0.80f);
    shardCol += float3(0.65f, 0.05f, 0.07f) * bevelGlow * g_blood_scale * 0.65f;
    shardCol += float3(0.95f, 0.86f, 0.88f) * whiteRim * 0.85f;

    // 破片が回転・落下する際のキラッと光るガラス面反射
    shardCol += float3(0.85f, 0.80f, 0.85f) * hitTumbleGlint * 0.55f;

    // 撃破瞬間の衝撃フラッシュ
    shardCol += float3(0.60f, 0.12f, 0.14f) * impactFlash;

    // 破片の境界アンチエイリアスと終盤フェードで背景(暗め半透明)と合成
    float edgeAA = (hitSt > 0.01f) ? smoothstep(0.0f, 0.0022f, hitEdgeDist) : 1.0f;
    float finalShardAlpha = saturate(edgeAA * hitShardAlpha);

    float3 outCol = lerp(bgColor, shardCol, finalShardAlpha);
    return float4(saturate(outCol), 1.0f);
}
