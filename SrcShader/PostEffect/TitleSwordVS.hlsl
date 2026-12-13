// VS/PS共通
#include "../Common/VertexToPixelHeader.hlsli"

// IN
#include "../Common/Vertex/VertexInputType.hlsli"
#define VERTEX_INPUT DX_MV1_VERTEX_TYPE_NMAP_1FRAME

// OUT
#define VS_OUTPUT VertexToPixelTitleSword
#include "../Common/Vertex/VertexShader3DHeader.hlsli"

VS_OUTPUT main(VS_INPUT VSInput)
{
    VS_OUTPUT ret;

    float4 lLocalPosition = float4(VSInput.pos, 1.0f);

    float4 lWorldPosition;
    lWorldPosition.w = 1.0f;
    lWorldPosition.xyz = mul(lLocalPosition, g_base.localWorldMatrix);
    ret.worldPos = lWorldPosition.xyz;

    float4 lViewPosition;
    lViewPosition.w = 1.0f;
    lViewPosition.xyz = mul(lWorldPosition, g_base.viewMatrix);
    ret.svPos = mul(lViewPosition, g_base.projectionMatrix);

    float3x3 worldRot = (float3x3)g_base.localWorldMatrix;
    ret.normal   = normalize(mul(VSInput.norm, worldRot));
    ret.tangent  = normalize(mul(VSInput.tan,  worldRot));
    ret.binormal = normalize(mul(VSInput.bin,  worldRot));
    ret.localPos = VSInput.pos;
    ret.uv       = VSInput.uv0.xy;
    ret.diffuse  = VSInput.diffuse;

    return ret;
}
