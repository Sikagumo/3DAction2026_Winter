// VS/PS共通 (頂点シェーダが算出した3D血飛沫フィールド・飛散方向・垂れ係数を受け取りリアルな血痕と飛沫を描画するPS)
#include "../Common/VertexToPixelHeader.hlsli"

// IN
#define PS_INPUT VertexToPixelTitleStage

// PS
#include "../Common/Pixel/PixelShader3DHeader.hlsli"

// 定数バッファ：スロット4番目 (ModelRenderer::CONSTANT_BUF_SLOT_BEGIN_PS)
cbuffer cbTitleStagePS : register(b4)
{
    float3 g_camera_pos;
    float  g_wet_gloss;      // 血の濡れた艶・反射強度

    float3 g_blood_fresh;    // 鮮血～暗赤色カラー
    float  g_droplet_freq;   // 飛沫ディテール密度

    float3 g_blood_dried;    // 凝固した黒血カラー
    float  g_splatter_cutoff;// ところどころに散らす閾値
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
    for (int i = 0; i < 4; i++)
    {
        sum += Noise3D(p) * amp;
        p   = p * 2.11f + float3(17.1f, 9.7f, 23.3f);
        amp *= 0.50f;
    }
    return sum;
}

// セルラーボロノイ風の鋭い飛沫ドロップレット(大小の丸い血滴・飛び散った飛沫粒を生成)
float DropletCells3D(float3 p)
{
    float3 cell = floor(p);
    float3 fracP = frac(p);
    float best = 0.0f;

    [unroll]
    for (int z = -1; z <= 1; ++z)
    {
        [unroll]
        for (int y = -1; y <= 1; ++y)
        {
            [unroll]
            for (int x = -1; x <= 1; ++x)
            {
                float3 offset = float3(x, y, z);
                float3 id = cell + offset;
                float rnd = Hash31(id);
                // 一部のセル(約32%)だけにランダムサイズの血滴を発生させることで「飛び散った粒感」を出す
                if (rnd > 0.68f)
                {
                    float3 jitter = float3(
                        Hash31(id + 11.3f),
                        Hash31(id + 27.9f),
                        Hash31(id + 43.1f));
                    float dist = length(offset + jitter - fracP);
                    float radius = lerp(0.10f, 0.36f, frac(rnd * 13.7f));
                    float drop = smoothstep(radius, radius * 0.32f, dist);
                    best = max(best, drop);
                }
            }
        }
    }
    return best;
}

float4 main(PS_INPUT PSInput) : SV_TARGET
{
    float4 texColor = diffuseMapTexture.Sample(diffuseMapSampler, PSInput.uv);
    // 樹木などのアルファ抜きを維持
    if (texColor.a < 0.10f)
    {
        discard;
    }

    // 頂点シェーダで計算済みのステージ標準ライティングを適用
    float3 baseStageRgb = texColor.rgb * PSInput.stageLight;

    float vsZone     = PSInput.bloodField.x;
    float wallDrip   = PSInput.bloodField.y;
    float vsClot     = PSInput.bloodField.z;
    float eligible   = PSInput.bloodField.w;

    // 頂点シェーダで血飛沫対象外と判定された領域(空・樹木・屋根・血ゾーン外)はそのまま高速出力
    if (eligible <= 0.005f || vsZone <= 0.015f)
    {
        return float4(baseStageRgb, texColor.a);
    }

    float3 N = normalize(PSInput.normal);
    float3 sprayDir = normalize(PSInput.sprayDir);
    // 面上の飛散接線ベクトル(斬撃方向に引き伸ばされたスプラッシュ形状を作る)
    float3 tangentSpray = sprayDir - N * dot(sprayDir, N);
    float  tLen = length(tangentSpray);
    tangentSpray = (tLen > 1e-4f) ? (tangentSpray / tLen) : float3(1.0f, 0.0f, 0.0f);

    float3 wp = PSInput.worldPos * g_droplet_freq;

    // 1. ところどころに不規則な血溜まりパッチを作る中周波FBMワープ
    float3 warp = float3(
        Fbm3D(wp * 0.022f),
        Fbm3D(wp * 0.022f + 19.7f),
        Fbm3D(wp * 0.022f + 41.3f)) - 0.5f;

    float patchNoise = Fbm3D(wp * 0.032f + warp * 1.45f);

    // 2. 斬撃方向に長く尾を引くスプラッシュストリーク(飛散方向へ座標を圧縮して筋状に伸ばす)
    float3 streakPos = wp * 0.075f - tangentSpray * (dot(wp * 0.052f, tangentSpray));
    float splashStreak = Fbm3D(streakPos + warp * 1.80f);

    // 3. 壁面・庭石・障子で重力方向(-Y)へツツーッと垂れる血の筋(VSのwallDrip係数で自動発動)
    float3 dripPos = float3(wp.x * 0.16f, wp.y * 0.024f, wp.z * 0.16f);
    float gravityDrip = smoothstep(0.58f, 0.80f, Fbm3D(dripPos + float3(warp.x, 0.0f, warp.z) * 0.8f)) * wallDrip;

    // 4. 周囲に飛び散る大小の血滴ドロップレット(中粒＋細かい霧状飛沫)
    float mediumDrops = DropletCells3D(wp * 0.13f + warp * 0.55f);
    float fineDrops   = DropletCells3D(wp * 0.34f);

    // 5. 床面および縁石などの地面付近(Y < -85)の長大ポリゴン内部(手前～奥の石畳・中庭床 Z≈100～950)で
    // 全面ベタ塗りや縁石の直線帯にならず「ところどころに飛び散った血溜まり・斬撃痕」になる空間クラスター変調
    float isGroundLevel = max(smoothstep(0.65f, 0.90f, N.y), smoothstep(-80.0f, -91.0f, PSInput.worldPos.y));
    if (isGroundLevel > 0.01f)
    {
        float3 p = PSInput.worldPos;
        // 手前～中程～奥の石畳・奥の左右床に点在する血飛沫スポット
        float c1 = exp(-dot((p.xz - float2(-105.0f, 115.0f)) / float2(105.0f,  95.0f), (p.xz - float2(-105.0f, 115.0f)) / float2(105.0f,  95.0f)));
        float c2 = exp(-dot((p.xz - float2(  95.0f, 185.0f)) / float2(100.0f, 100.0f), (p.xz - float2(  95.0f, 185.0f)) / float2(100.0f, 100.0f)));
        float c3 = exp(-dot((p.xz - float2( -55.0f, 385.0f)) / float2(115.0f, 110.0f), (p.xz - float2( -55.0f, 385.0f)) / float2(115.0f, 110.0f)));
        float c4 = exp(-dot((p.xz - float2(  75.0f, 535.0f)) / float2(125.0f, 115.0f), (p.xz - float2(  75.0f, 535.0f)) / float2(125.0f, 115.0f)));
        float c5 = exp(-dot((p.xz - float2( -40.0f, 705.0f)) / float2(135.0f, 120.0f), (p.xz - float2( -40.0f, 705.0f)) / float2(135.0f, 120.0f)));
        float c6 = exp(-dot((p.xz - float2(  55.0f, 845.0f)) / float2(145.0f, 120.0f), (p.xz - float2(  55.0f, 845.0f)) / float2(145.0f, 120.0f)));
        // 奥の生垣向こう・縁側前の床や脇の芝/地面にもところどころ散らす
        float macroScatter = smoothstep(0.58f, 0.82f, Fbm3D(float3(p.x * 0.0048f, 0.0f, p.z * 0.0048f)));
        float floorClusters = saturate(max(max(max(c1, c2), max(c3, c4)), max(max(c5, c6) * 1.18f, macroScatter * 0.85f)));
        vsZone = lerp(vsZone, vsZone * (0.18f + 1.18f * floorClusters), isGroundLevel);
    }

    // 頂点シェーダのbloodZone強度に応じて、中心部は濃い血痕＋外縁部は飛び散った細かい飛沫粒だけが残るように合成
    float mainSplatter = saturate(patchNoise * 0.56f + splashStreak * 0.48f + gravityDrip * 0.42f + vsClot * 0.20f);
    float localCutoff  = lerp(0.84f, g_splatter_cutoff, saturate(vsZone * 1.25f));
    float blotchMask   = smoothstep(localCutoff, localCutoff + 0.09f, mainSplatter);

    // 血痕の周囲に飛び散る独立した飛沫ドロップレット
    float dropWindow   = smoothstep(0.08f, 0.45f, vsZone);
    float satelliteMask = saturate(mediumDrops * 0.95f + fineDrops * 0.72f)
                        * smoothstep(localCutoff - 0.18f, localCutoff + 0.05f, mainSplatter + 0.14f)
                        * dropWindow;

    float bloodMask = saturate(max(blotchMask, satelliteMask)) * eligible;
    if (bloodMask <= 0.01f)
    {
        return float4(baseStageRgb, texColor.a);
    }

    // 5. 血の質感表現(下地の石畳目地や障子・木目をわずかに透かしつつ、凝血した黒赤の外縁と濡れた鮮血の芯を描く)
    float thickness = saturate((mainSplatter - localCutoff) / 0.22f + mediumDrops * 0.35f + vsClot * 0.30f);

    // 薄い縁は黒ずんだ乾燥血、厚い中心部は重厚な暗赤色
    float3 bloodAlbedo = lerp(g_blood_dried, g_blood_fresh, smoothstep(0.15f, 0.78f, thickness));

    // 下地テクスチャの凹凸明暗を乗算して、石畳の目地や木の繊維に血が染み込んだリアルな質感にする
    float substrateLuma = saturate(dot(texColor.rgb, float3(0.333f, 0.333f, 0.333f)) * 1.45f + 0.25f);
    float3 stainedBlood = bloodAlbedo * substrateLuma * (0.45f + 0.65f * PSInput.stageLight);

    // 濡れた血の鋭いスペキュラハイライト(凝固していない厚みのある部分ほど濡れ艶が光る)
    float3 V = normalize(g_camera_pos - PSInput.worldPos);
    float3 L = normalize(float3(-0.35f, 0.65f, -0.67f));
    // 血膜の微細な表面うねり法線
    float3 bloodNorm = normalize(N + warp * 0.45f);
    float3 H = normalize(L + V);
    float wetSpec = pow(saturate(dot(bloodNorm, H)), 72.0f) * smoothstep(0.25f, 0.85f, thickness) * g_wet_gloss;
    stainedBlood += float3(0.55f, 0.12f, 0.14f) * wetSpec;

    // ステージ下地と血痕を合成(濃い部分は不透明な血膜、薄い飛沫縁は染み込み乗算ブレンド)
    float3 mulStain = baseStageRgb * lerp(float3(1.0f, 1.0f, 1.0f), g_blood_dried * 2.2f, bloodMask);
    float3 finalRgb = lerp(mulStain, stainedBlood, saturate(bloodMask * (0.68f + 0.32f * thickness)));

    return float4(saturate(finalRgb), texColor.a);
}
