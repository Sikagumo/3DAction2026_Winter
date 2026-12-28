#include "../Common/Pixel/PixelShader2DHeader.hlsli"

// スロット0 (tex) : 3D描画済み(道場ステージ＋主人公＋師匠)のゲームクリア時メインスクリーン

// 定数バッファ：スロット4番目 (PixelRenderer::CONSTANT_BUF_SLOT_BEGIN_PS)
cbuffer cbGameClearWafuPS : register(b4)
{
    float g_progress;   // 師匠討伐の瞬間からの進行度 (0.0 -> 1.0)
    float g_time;       // 灰燼・金箔・火の粉の連続時間
    float g_aspect;     // 画面アスペクト比 (SCREEN_SIZE_X / SCREEN_SIZE_Y)
    float g_ink_str;    // 濃墨・灰和紙の深さ (デフォルト 0.75)

    float g_gold_str;   // 金泥・金砂子の艶 (デフォルト 0.75)
    float g_ember_amt;  // 火の粉・黒灰の量 (デフォルト 0.30)
    float g_texel_x;    // 1.0 / SCREEN_SIZE_X
    float g_texel_y;    // 1.0 / SCREEN_SIZE_Y
}

float Hash21(float2 p)
{
    p = frac(p * float2(127.1f, 311.7f));
    p += dot(p, p + 34.23f);
    return frac(p.x * p.y);
}

float2 Hash22(float2 p)
{
    float2 q = float2(dot(p, float2(127.1f, 311.7f)), dot(p, float2(269.5f, 183.3f)));
    return frac(sin(q) * 43758.5453f);
}

float Noise2D(float2 p)
{
    float2 i = floor(p);
    float2 f = frac(p);
    float2 u = f * f * (3.0f - 2.0f * f);

    return lerp(
        lerp(Hash21(i), Hash21(i + float2(1.0f, 0.0f)), u.x),
        lerp(Hash21(i + float2(0.0f, 1.0f)), Hash21(i + float2(1.0f, 1.0f)), u.x),
        u.y
    );
}

float Fbm2D(float2 p)
{
    float s = 0.0f;
    float a = 0.5f;
    float2x2 r = float2x2(0.80f, 0.60f, -0.60f, 0.80f);

    [unroll]
    for (int i = 0; i < 4; ++i)
    {
        s += Noise2D(p) * a;
        p = mul(r, p) * 2.05f + float2(11.3f, 7.7f);
        a *= 0.5f;
    }
    return s;
}

// -------------------------------------------------------------------
// 焼け焦げた黒灰(灰燼)レイヤー（縁に熾火と微かな金泥・蒔絵片の照り返し）
// -------------------------------------------------------------------
float4 EvalCharredAshLayer(float2 uv, float t, float scale, float speed, float seedOff)
{
    float2 p = float2(uv.x * g_aspect, uv.y) * scale;
    float2 flow = float2(-t * speed * 0.42f, t * speed * 0.92f);
    p.x += sin(p.y * 0.9f + t * 1.1f + seedOff) * 0.24f;
    float2 q = p + flow;

    float2 cell = floor(q);
    float2 f = frac(q);

    float3 accumCol = float3(0.0f, 0.0f, 0.0f);
    float accumA = 0.0f;

    [unroll]
    for (int j = -1; j <= 1; ++j)
    {
        [unroll]
        for (int i = -1; i <= 1; ++i)
        {
            float2 nb = cell + float2((float)i, (float)j);
            float2 rnd = Hash22(nb + seedOff);
            if (rnd.x < clamp(0.34f * g_ember_amt, 0.0f, 0.86f))
            {
                float2 center = float2((float)i, (float)j) + 0.2f + 0.6f * Hash22(nb + 23.1f + seedOff);
                center.x += sin(t * (1.4f + rnd.y * 1.8f) + rnd.x * 6.28f) * 0.15f;
                center.y += cos(t * (1.2f + rnd.x * 1.5f) + rnd.y * 6.28f) * 0.12f;

                float2 rel = (f - center) * 2.75f;
                if (dot(rel, rel) < 0.85f)
                {
                    float rot = t * (1.3f + rnd.x * 2.4f) * ((rnd.y > 0.5f) ? 1.0f : -1.0f) + rnd.y * 6.28f;
                    float ca = cos(rot);
                    float sa = sin(rot);
                    float2 lp = float2(rel.x * ca - rel.y * sa, rel.x * sa + rel.y * ca);
                    float tumble = 0.28f + 0.72f * abs(cos(t * (2.0f + rnd.y * 2.2f) + rnd.x * 8.0f));
                    lp.x /= tumble;

                    float jag = Noise2D(lp * 7.0f + rnd * 19.0f) * 0.22f;
                    float dist = length(float2(lp.x * 1.35f, lp.y * 0.88f)) + jag;
                    float ashMask = smoothstep(0.45f, 0.30f, dist);

                    if (ashMask > 0.01f)
                    {
                        float rim = smoothstep(0.26f, 0.43f, dist) * step(0.38f, rnd.y);
                        // 一部の灰片の縁は古美た金箔(蒔絵片)として上品に煌めく
                        float3 goldRimCol = float3(0.86f, 0.69f, 0.32f) * (0.45f + 0.55f * tumble) * clamp(g_gold_str * 1.3f, 0.0f, 1.4f);
                        float3 emberRimCol = float3(0.84f, 0.18f, 0.06f);
                        float3 rimColor = (rnd.y > 0.72f) ? goldRimCol : emberRimCol;

                        float3 ashRgb = lerp(float3(0.04f, 0.036f, 0.035f), rimColor, rim * 0.92f);
                        accumCol = lerp(accumCol, ashRgb, ashMask);
                        accumA = saturate(accumA + ashMask * 0.86f);
                    }
                }
            }
        }
    }
    return float4(accumCol, accumA);
}

// -------------------------------------------------------------------
// 立ち昇る深紅の火の粉 ＋ 控えめに舞う古美た金箔・金砂子(Sunago)
// -------------------------------------------------------------------
float3 EvalEmbersAndAntiqueGold(float2 uv, float t)
{
    float2 p = float2(uv.x * g_aspect, uv.y) * 13.5f;
    float2 flow = float2(-t * 0.48f, t * 1.45f);
    p.x += sin(p.y * 0.7f + t * 1.5f) * 0.26f;
    float2 q = p + flow;
    float2 cell = floor(q);
    float2 f = frac(q);
    float3 light = float3(0.0f, 0.0f, 0.0f);

    [unroll]
    for (int j = -1; j <= 1; ++j)
    {
        [unroll]
        for (int i = -1; i <= 1; ++i)
        {
            float2 id = cell + float2((float)i, (float)j);
            float2 r = Hash22(id + 91.7f);
            if (r.x < clamp(0.27f * g_ember_amt, 0.0f, 0.82f))
            {
                float2 pos = float2((float)i, (float)j) + 0.2f + 0.6f * r;
                pos += 0.15f * float2(sin(t * 2.4f + r.y * 6.28f), cos(t * 1.9f + r.x * 6.28f));
                float2 d = f - pos;

                // 約3割を繊細な「青金・古美金箔」の微粒子にし、黒漆屏風のような高級感を添える
                if (r.y > 0.66f)
                {
                    float sVal = abs(sin(t * (2.6f + r.x * 3.2f) + r.y * 15.0f));
                    float glint = sVal * sVal * sVal * sVal;
                    float flake = smoothstep(0.068f, 0.012f, length(d));
                    float3 antiqueGold = lerp(float3(0.76f, 0.58f, 0.24f), float3(0.98f, 0.86f, 0.52f), glint);
                    light += antiqueGold * flake * (0.28f + 0.85f * glint) * g_gold_str;
                }
                else
                {
                    d.y *= 0.68f;
                    float fSin = abs(sin(t * (4.0f + r.y * 5.0f) + r.x * 11.0f));
                    float flicker = 0.35f + 0.65f * (fSin * fSin);
                    float dist = length(d);
                    float core = smoothstep(0.082f, 0.012f, dist);
                    float halo = smoothstep(0.19f, 0.02f, dist) * 0.32f;
                    float3 cCol = lerp(float3(0.76f, 0.09f, 0.05f), float3(0.98f, 0.46f, 0.15f), core);
                    light += cCol * (core + halo) * flicker * 0.88f;
                }
            }
        }
    }
    return light;
}

float4 main(PS_INPUT PSInput) : SV_TARGET
{
    float2 uv = PSInput.uv;
    float prog = saturate(g_progress);
    float2 texel = float2(g_texel_x, g_texel_y);
    float2 centered = (uv - 0.5f) * float2(g_aspect, 1.0f);

    // 1. 師匠を斬り伏せた「流派断絶の一閃」斜め食い違いズレ歪み
    float2 slashDir = normalize(float2(0.86f, -0.51f));
    float2 slashPerp = float2(-slashDir.y, slashDir.x);
    float slashDist = dot(centered - float2(0.02f, 0.03f), slashPerp);

    float severPulse = exp(-prog * 7.0f) * smoothstep(0.0f, 0.025f, prog);
    float sideSign = (slashDist >= 0.0f) ? 1.0f : -1.0f;
    float2 severShift = slashDir * sideSign * severPulse * 0.028f * smoothstep(0.35f, 0.0f, abs(slashDist));
    float2 sampleUv = clamp(uv + severShift, 0.002f, 0.998f);

    float3 liveScene = tex.Sample(texSampler, sampleUv).rgb;

    // 2. 荒々しい渇筆(かすれ毛筆)エッジの抽出
    float2 uvL = clamp(sampleUv - float2(texel.x * 1.8f, 0.0f), 0.002f, 0.998f);
    float2 uvR = clamp(sampleUv + float2(texel.x * 1.8f, 0.0f), 0.002f, 0.998f);
    float2 uvU = clamp(sampleUv - float2(0.0f, texel.y * 1.8f), 0.002f, 0.998f);
    float2 uvD = clamp(sampleUv + float2(0.0f, texel.y * 1.8f), 0.002f, 0.998f);

    const float3 lumaWeights = float3(0.299f, 0.587f, 0.114f);
    float lC = dot(liveScene, lumaWeights);
    float lL = dot(tex.Sample(texSampler, uvL).rgb, lumaWeights);
    float lR = dot(tex.Sample(texSampler, uvR).rgb, lumaWeights);
    float lU = dot(tex.Sample(texSampler, uvU).rgb, lumaWeights);
    float lD = dot(tex.Sample(texSampler, uvD).rgb, lumaWeights);
    float edge = saturate(length(float2(lR - lL, lD - lU)) * 4.2f);

    float angle = atan2(centered.y, centered.x);
    float radialStreak = Noise2D(float2(angle * 28.0f, length(centered) * 9.0f - prog * 1.5f));
    float dryBrush = 0.55f + 0.70f * Fbm2D(centered * 30.0f);
    float sumiOutline = smoothstep(0.12f, 0.46f, edge * dryBrush);

    // 3. 濃墨・焦げ灰和紙 ＋ 黒漆屏風のような「金泥(Kindei)・金砂子」の気品
    float washiGrain = Fbm2D(centered * 20.0f) * 0.65f + Noise2D(centered * 95.0f) * 0.35f;
    float3 darkAshPaper = lerp(float3(0.31f, 0.29f, 0.27f), float3(0.52f, 0.48f, 0.42f), washiGrain);
    darkAshPaper += float3(0.12f, 0.085f, 0.025f) * smoothstep(0.45f, 0.85f, washiGrain) * g_gold_str;

    float3 deepSumiInk = float3(0.035f, 0.032f, 0.036f);
    float inkTone = smoothstep(0.10f, 0.78f, lC + (washiGrain - 0.5f) * 0.12f - radialStreak * 0.06f);
    float starkWash = pow(max(inkTone, 0.0001f), 1.32f);
    float3 sumiWorld = lerp(deepSumiInk, darkAshPaper, starkWash);

    // 墨線の焼き込み ＋ 輪郭の光が当たる箇所に微かな「金泥の縁取り(蒔絵風の照り)」を宿す
    sumiWorld = lerp(sumiWorld, float3(0.015f, 0.012f, 0.015f), sumiOutline * 0.90f);
    float goldBrushHighlight = smoothstep(0.36f, 0.72f, edge) * smoothstep(0.42f, 0.75f, lC) * smoothstep(0.48f, 0.78f, dryBrush);
    sumiWorld = lerp(sumiWorld, float3(0.78f, 0.62f, 0.28f), clamp(goldBrushHighlight * 0.48f * g_gold_str, 0.0f, 0.65f));

    // 和紙表面に散らされた極小の「金砂子(きんすなご)」の静かな煌めき
    float sunagoSeed = Noise2D(centered * 165.0f);
    float sunagoShimmer = 0.4f + 0.6f * sin(g_time * 1.8f + sunagoSeed * 31.0f);
    float sunagoMask = smoothstep(0.925f, 0.985f, sunagoSeed) * (0.35f + 0.65f * starkWash);
    sumiWorld += float3(0.85f, 0.68f, 0.30f) * sunagoMask * sunagoShimmer * 0.55f * g_gold_str;

    // 4. 血朱(Chishu)抽出: 呪刀と血痕の赤みを深紅として残す（金泥と調和する深い茜朱）
    float redDominance = saturate((liveScene.r - max(liveScene.g, liveScene.b)) * 2.8f);
    float3 driedBlood = lerp(float3(0.42f, 0.03f, 0.03f), float3(0.76f, 0.07f, 0.06f), redDominance);
    sumiWorld = lerp(sumiWorld, driedBlood, clamp(redDominance * 0.85f, 0.0f, 0.94f));

    // 斬撃線に残る血墨と、金継ぎ(Kintsugi)を思わせる繊細な金脈の筋
    float splatterNoise = Fbm2D(centered * 14.0f + float2(3.7f, -2.1f));
    float slashTrace = abs(slashDist) + splatterNoise * 0.11f;
    float slashSplatter = smoothstep(0.15f, 0.0f, slashTrace) * smoothstep(0.05f, 0.35f, prog);
    sumiWorld = lerp(sumiWorld, float3(0.34f, 0.025f, 0.025f), slashSplatter * 0.48f);

    float kintsugiVein = exp(-abs(slashDist + (splatterNoise - 0.5f) * 0.035f) * 95.0f)
                       * smoothstep(0.15f, 0.50f, prog) * smoothstep(1.0f, 0.35f, prog * 0.55f);
    sumiWorld += float3(0.84f, 0.66f, 0.28f) * kintsugiVein * 0.42f * g_gold_str;

    // 5. 斬撃線から画面全体へ広がる濃墨侵食トランジション（広がり際に金泥と血朱の滲み）
    float bleed = Fbm2D(centered * 5.2f + 1.9f) * 0.32f;
    float spreadDist = abs(slashDist) * 0.65f + length(centered) * 0.55f;
    float expand = smoothstep(0.02f, 0.62f, prog) * 1.75f;
    float inkMask = smoothstep(expand, expand - 0.24f, spreadDist + bleed);
    float edgeRing = smoothstep(0.14f, 0.0f, abs((spreadDist + bleed) - expand))
                   * smoothstep(0.02f, 0.12f, prog) * smoothstep(0.74f, 0.42f, prog);

    float3 baseCol = lerp(liveScene, sumiWorld, inkMask * g_ink_str);
    float3 ringTint = lerp(float3(0.45f, 0.03f, 0.03f), float3(0.76f, 0.58f, 0.22f), 0.45f * saturate(g_gold_str));
    baseCol = lerp(baseCol, ringTint, edgeRing * 0.65f);

    // 6. 立ち昇る黒灰(灰燼) ＋ 深紅の火の粉 ＋ 控えめに煌めく古美金箔
    float ashFade = smoothstep(0.14f, 0.55f, prog);
    if (ashFade > 0.001f && g_ember_amt > 0.01f)
    {
        float4 ashBack  = EvalCharredAshLayer(uv, g_time, 5.6f, 0.52f, 17.3f);
        float4 ashFront = EvalCharredAshLayer(uv, g_time, 3.3f, 0.82f, 53.9f);
        float3 sparks   = EvalEmbersAndAntiqueGold(uv, g_time);

        baseCol = lerp(baseCol, ashBack.rgb,  ashBack.a  * 0.55f * ashFade);
        baseCol = lerp(baseCol, ashFront.rgb, ashFront.a * 0.84f * ashFade);
        baseCol += sparks * 0.88f * ashFade;
    }

    // 7. 黒漆・金泥絵巻風の重厚なビネット（暗闇の奥に微かな金泥の艶を残す）
    float burnNoise = Fbm2D(centered * 6.5f - g_time * 0.07f) * 0.18f;
    float vig = smoothstep(0.38f, 1.08f, length(centered * float2(0.88f, 1.08f)) + burnNoise);
    baseCol = lerp(baseCol, float3(0.022f, 0.018f, 0.016f), vig * 0.76f * inkMask);
    float gildedRim = smoothstep(0.90f, 0.60f, vig) * smoothstep(0.36f, 0.68f, vig);
    baseCol += lerp(float3(0.18f, 0.025f, 0.01f), float3(0.26f, 0.19f, 0.06f), saturate(g_gold_str)) * gildedRim * inkMask * 0.42f;

    // 8. 決着瞬間の一閃（白金〜真紅の鋭い太刀筋）
    float invertShock = exp(-prog * 16.0f) * smoothstep(0.0f, 0.015f, prog);
    float invLuma = 1.0f - dot(baseCol, float3(0.333f, 0.333f, 0.333f));
    baseCol = lerp(baseCol, float3(invLuma, invLuma, invLuma) * float3(1.0f, 0.93f, 0.82f), invertShock * 0.70f);

    float coreSlash = exp(-abs(slashDist) * 55.0f) * exp(-prog * 5.2f);
    float glowSlash = exp(-abs(slashDist) * 14.0f) * exp(-prog * 4.2f);
    float3 outerSlashCol = lerp(float3(0.80f, 0.06f, 0.05f), float3(0.88f, 0.66f, 0.24f), 0.35f * saturate(g_gold_str));
    baseCol += float3(1.0f, 0.95f, 0.84f) * coreSlash * 1.15f + outerSlashCol * glowSlash * 0.72f;

    return float4(saturate(baseCol), 1.0f);
}
