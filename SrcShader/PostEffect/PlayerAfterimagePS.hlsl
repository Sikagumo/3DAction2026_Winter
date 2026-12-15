// VS/PS共通 (回避成功時の無敵中にプレイヤーの軌跡へ浮かび上がる幻影残像ピクセルシェーダ)
#include "../Common/VertexToPixelHeader.hlsli"

// IN
#define PS_INPUT VertexToPixelAfterimage

// PS
#include "../Common/Pixel/PixelShader3DHeader.hlsli"

// 定数バッファ：スロット4番目 (ModelRenderer::CONSTANT_BUF_SLOT_BEGIN_PS)
cbuffer cbPlayerAfterimagePS : register(b4)
{
    float3 g_camera_pos;
    float  g_rim_power;      // フレネル輪郭強調指数

    float3 g_core_color;     // 残像のメイン幻影カラー(蒼白シアン)
    float  g_tex_blend;      // 元モデルのテクスチャ模様を残す割合

    float3 g_edge_color;     // 輪郭エッジの発光カラー
    float  g_scan_freq;      // 高速移動風の微細スピードライン密度
}

float4 main(PS_INPUT PSInput) : SV_TARGET
{
    float baseAlpha  = PSInput.ghostParam.x;
    float wakeAlign  = PSInput.ghostParam.y;
    float layerRate  = PSInput.ghostParam.z;
    float time       = PSInput.ghostParam.w;

    if (baseAlpha <= 0.005f)
    {
        discard;
    }

    float4 texColor = diffuseMapTexture.Sample(diffuseMapSampler, PSInput.uv);
    if (texColor.a < 0.05f)
    {
        discard;
    }

    float3 N = normalize(PSInput.normal);
    float3 V = normalize(g_camera_pos - PSInput.worldPos);
    float  ndotv = saturate(abs(dot(N, V)));

    // 輪郭(フレネルリム)ほど強く発光し、中心部は半透明に透ける幻影シルエット構造
    float fresnel = pow(1.0f - ndotv, max(g_rim_power, 0.5f));

    // 高速回避の風切りスピードライン波(古い残像ほど細かく霞んで消えていく)
    float speedLine = 0.78f + 0.22f * sin(PSInput.worldPos.y * g_scan_freq - time * 28.0f + layerRate * 5.0f);

    // 元の衣装テクスチャの陰影をわずかに残すことで「プレイヤー自身の残像」としてのディテールを保つ
    float texLuma = dot(texColor.rgb, float3(0.299f, 0.587f, 0.114f));
    float3 phantomBase = lerp(g_core_color * (0.45f + 0.75f * texLuma), texColor.rgb * g_core_color * 1.4f, g_tex_blend);

    // 古い世代の残像(layerRate→1)は深い蒼藍へシフトし、最新の残像(layerRate→0)は鋭く蒼白に輝く
    float3 ageTint = lerp(float3(1.0f, 1.0f, 1.0f), float3(0.45f, 0.65f, 1.05f), layerRate);
    float3 finalRgb = (phantomBase * ageTint + g_edge_color * fresnel * (0.85f + 0.40f * wakeAlign)) * speedLine;

    // 背面引き伸ばし側は尾の先へ向かって滑らかにフェードさせ、輪郭をくっきり浮かび上がらせる
    float silhouetteAlpha = lerp(0.38f, 1.0f, fresnel) * lerp(1.0f, 0.72f, wakeAlign * layerRate);
    float finalAlpha = saturate(baseAlpha * silhouetteAlpha * speedLine);

    if (finalAlpha <= 0.005f)
    {
        discard;
    }

    return float4(saturate(finalRgb), finalAlpha);
}
