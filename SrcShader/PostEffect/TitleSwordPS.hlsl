// VS/PS共通 (タイトル近接カメラ専用・高解像度PBR金属結晶反射＆マルチスケール法線刀身PS)
#include "../Common/VertexToPixelHeader.hlsli"

// IN
#define PS_INPUT VertexToPixelTitleSword
#define BUMPMAP 1

// PS
#include "../Common/Pixel/PixelShader3DHeader.hlsli"

// 定数バッファ：スロット4番目
cbuffer cbTitleSwordPS : register(b4)
{
    float3 g_camera_pos;
    float  g_time;

    float3 g_light_dir;
    float  g_detail_scale; // 高精細ディテールタイリング倍率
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

// 鍛造ダマスカス・玉鋼の微細地肌パターン(ピクセル単位でボケない3Dプロシージャル鍛造目)
float ForgedDamascus3D(float3 p)
{
    float n1 = Noise3D(p);
    float n2 = Noise3D(p * 2.35f + float3(7.3f, 13.1f, 5.7f));
    float n3 = Noise3D(p * 5.10f + float3(19.7f, 3.9f, 11.3f));
    float warp = n1 * 0.60f + n2 * 0.30f + n3 * 0.10f;
    // 折り返し鍛錬の繊細な層模様
    float fold = 0.5f + 0.5f * sin((p.z * 0.45f + p.y * 1.8f) + warp * 9.5f);
    return lerp(warp, fold, 0.55f);
}

float4 main(PS_INPUT PSInput) : SV_TARGET
{
    // 1. マルチスケール高解像度テクスチャサンプリング(近接拡大によるテクスチャボケを解消)
    float2 uvBase   = PSInput.uv;
    float2 uvMid    = frac(PSInput.uv * g_detail_scale);
    float2 uvFine   = frac(PSInput.uv * (g_detail_scale * 3.4f));

    float4 baseTex = diffuseMapTexture.Sample(diffuseMapSampler, uvBase);
    float3 midTex  = diffuseMapTexture.Sample(diffuseMapSampler, uvMid).rgb;
    float3 fineTex = diffuseMapTexture.Sample(diffuseMapSampler, uvFine).rgb;

    if (baseTex.a < 0.01f)
    {
        discard;
    }

    // 2. 3Dローカル空間での超高精細・折り返し鍛造地肌＆微細結晶グレイン
    float3 steelPos   = float3(PSInput.localPos.x * 950.0f, PSInput.localPos.y * 780.0f, PSInput.localPos.z * 260.0f);
    float damascus    = ForgedDamascus3D(steelPos);
    float microGrain  = Noise3D(steelPos * 4.2f);

    // ベーステクスチャの赤み濃淡を抽出し、黒鉄(Obsidian Steel)と呪血結晶(Crimson Ruby)のコントラストを鮮明化
    float baseRed  = baseTex.r;
    float midRed   = midTex.r;
    float fineRed  = fineTex.r;

    // 暗部も潰れず金属光沢を持つ黒鉄色、明部は重厚で暗い血晶色(暗赤色)へ高精細リマップ
    float crystalFacet = saturate(baseRed * 0.55f + midRed * 0.30f + fineRed * 0.15f);
    float3 darkForgedSteel = float3(0.09f, 0.075f, 0.085f) * (0.75f + 0.55f * damascus);
    float3 crimsonCrystal  = float3(0.48f, 0.022f, 0.035f) * (0.68f + 0.65f * midRed) * (0.85f + 0.30f * fineRed);
    float  rubyMix         = smoothstep(0.10f, 0.42f, crystalFacet);

    float3 albedo = lerp(darkForgedSteel, crimsonCrystal, rubyMix);
    albedo *= (0.86f + 0.28f * damascus) * (0.92f + 0.16f * microGrain);

    // 3. マルチスケール法線マップ ＋ 鍛造ダマスカス微細凹凸の合成
    float3 nBase = normalMapTexture.Sample(normalMapSampler, uvBase).xyz * 2.0f - 1.0f;
    float3 nMid  = normalMapTexture.Sample(normalMapSampler, uvMid).xyz  * 2.0f - 1.0f;
    float3 nFine = normalMapTexture.Sample(normalMapSampler, uvFine).xyz * 2.0f - 1.0f;

    // 鍛造目の微細な勾配を法線へ加算して1px単位のシャープな金属質感を作る
    float dGx = ForgedDamascus3D(steelPos + float3(0.08f, 0.0f, 0.0f)) - damascus;
    float dGy = ForgedDamascus3D(steelPos + float3(0.0f, 0.08f, 0.0f)) - damascus;
    float2 forgedBump = float2(dGx, dGy) * 2.2f;

    float3 tangentNormal = normalize(float3(
        nBase.xy * 1.9f + nMid.xy * 1.35f + nFine.xy * 0.65f + forgedBump,
        max(nBase.z, 0.30f)));

    float3 N = normalize(PSInput.normal);
    float3 worldNormal = N;
    float tanLenSq = dot(PSInput.tangent, PSInput.tangent);
    if (tanLenSq > 1e-6f)
    {
        float3 T = normalize(PSInput.tangent - N * dot(PSInput.tangent, N));
        float3 B = normalize(cross(N, T));
        worldNormal = normalize(T * tangentNormal.x + B * tangentNormal.y + N * tangentNormal.z);
    }

    // 4. 高解像度PBR風メタリックライティング ＋ 擬似環境リフレクション
    float3 V = normalize(g_camera_pos - PSInput.worldPos);
    // 両面・急角度でも確実に法線の彫りを捉えるようabs併用＋3点スタジオライト
    float3 L1 = normalize(float3(-0.32f, 0.58f, -0.74f)); // 左上フロントキーライト
    float3 L2 = normalize(float3( 0.55f, -0.25f, -0.79f)); // 右下エッジキーライト
    float3 H1 = normalize(L1 + V);
    float3 H2 = normalize(L2 + V);

    float ndotl1 = saturate(dot(worldNormal, L1) * 0.7f + 0.3f);
    float ndotl2 = saturate(dot(worldNormal, L2) * 0.6f + 0.4f);
    float ndoth1 = saturate(abs(dot(worldNormal, H1)));
    float ndoth2 = saturate(abs(dot(worldNormal, H2)));
    float ndotv  = saturate(abs(dot(worldNormal, V)));

    float3 diffuse = albedo * (ndotl1 * 0.85f + ndotl2 * 0.35f);

    // 疑似環境マップ反射(鍛造金属と結晶ファセットが周囲の夜気・月光と呪いの赤光を鋭く映し込む)
    float3 R = reflect(-V, worldNormal);
    float skyGrad  = saturate(R.y * 0.5f + 0.5f);
    float horizBand = pow(saturate(1.0f - abs(R.y * 1.6f - 0.15f)), 4.0f);
    float3 envColor = lerp(float3(0.04f, 0.01f, 0.015f), float3(0.20f, 0.18f, 0.22f), skyGrad)
                    + float3(0.48f, 0.26f, 0.28f) * horizBand * 0.40f;

    float roughness = lerp(0.24f, 0.38f, microGrain) * (1.0f - 0.30f * midRed);
    float fresnel   = 0.18f + 0.82f * pow(1.0f - ndotv, 3.2f);
    float3 F0       = lerp(float3(0.42f, 0.38f, 0.40f), float3(0.62f, 0.08f, 0.11f), rubyMix * 0.75f);
    float3 envReflect = envColor * F0 * (0.45f + 0.75f * fresnel) * (1.0f - roughness * 0.5f);

    // 結晶ファセットと鎬筋に走るカミソリのように鋭い二段スペキュラ(ピンク白飛びを抑え重厚な暗紅金属光沢に)
    float glossMask = (0.55f + 0.75f * midRed) * (0.80f + 0.40f * damascus);
    float specRazor1 = pow(ndoth1, 160.0f) * glossMask;
    float specBroad1 = pow(ndoth1, 26.0f)  * 0.30f * glossMask;
    float specRazor2 = pow(ndoth2, 96.0f)  * 0.60f * glossMask;

    float3 specular = float3(0.82f, 0.42f, 0.45f) * specRazor1 * 1.20f
                    + float3(0.62f, 0.05f, 0.08f) * specBroad1
                    + float3(0.65f, 0.48f, 0.52f) * specRazor2;

    // 刀身の刃縁を鋭く縁取る暗紅リムライト ＋ 微細呪血脈動
    float bladeMask = smoothstep(0.015f, -0.045f, PSInput.localPos.z);
    float3 rimLight = float3(0.62f, 0.03f, 0.05f) * pow(1.0f - ndotv, 3.6f) * (0.30f + 0.70f * bladeMask);

    // 結晶の亀裂ラインだけが繊細に暗赤く脈打つ高解像度エミッシブ
    float pulse     = 0.5f + 0.5f * sin(g_time * 3.7f - PSInput.localPos.z * 18.0f);
    float crackVein = pow(saturate(midRed * 1.25f * fineRed * 1.45f), 2.2f) * bladeMask;
    float3 emissive = float3(0.45f + 0.30f * pulse, 0.012f, 0.018f) * crackVein;

    float3 finalCol = diffuse + envReflect + specular + rimLight + emissive;
    return float4(saturate(finalCol), 1.0f);
}
