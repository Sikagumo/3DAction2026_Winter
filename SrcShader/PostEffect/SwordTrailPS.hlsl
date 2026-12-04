// VS/PS共通
#include "../Common/VertexToPixelHeader.hlsli"

// IN
#define PS_INPUT VertexToPixelTrail

// PS
#include "../Common/Pixel/PixelShader3DHeader.hlsli"

float4 main(PS_INPUT PSInput) : SV_TARGET
{
    float u = PSInput.uv.x; // 0.0:最新(刃の位置) ～ 1.0:過去(軌道の末尾)
    float v = PSInput.uv.y; // 0.0:根元(鍔側)     ～ 1.0:切っ先(外周側)

    // 1. 時間経過(u)に応じて振り始めから末尾へ向かって滑らかにフェードアウト
    float timeFade = pow(saturate(1.0f - u), 1.8f);

    // 2. 内周の根元側(v=0)を透過させ、外周の切っ先側(v=1)ほど強く発光させる
    float bladeGrad = smoothstep(0.0f, 0.85f, v);
    float tipEdge = pow(saturate(v), 4.5f);

    // 3. 切っ先の外周エッジに鋭い白紅のハイライトを乗せる
    float3 edgeHighlight = float3(1.0f, 0.80f, 0.80f) * tipEdge * pow(saturate(1.0f - u), 2.2f);
    float3 rgb = PSInput.color.rgb * (0.55f + 0.45f * bladeGrad) + edgeHighlight;

    float alpha = timeFade * bladeGrad * PSInput.color.a;
    if (alpha < 0.005f)
    {
        discard;
    }

    return float4(rgb, saturate(alpha));
}
