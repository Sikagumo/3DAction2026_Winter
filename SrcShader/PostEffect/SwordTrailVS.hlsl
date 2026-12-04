// VS/PS共通
#include "../Common/VertexToPixelHeader.hlsli"

// IN (DrawPolygonIndexed3DToShader用のVERTEX3DSHADER構造体を使用)
#include "../Common/Vertex/VertexInputType.hlsli"
#define VERTEX_INPUT DX_VERTEX3DSHADER

// OUT
#define VS_OUTPUT VertexToPixelTrail
#include "../Common/Vertex/VertexShader3DHeader.hlsli"

// 軌道の履歴ノード数
#define TRAIL_NODE_MAX 8

// 定数バッファ：スロット7番目
cbuffer cbSwordTrailVS : register(b7)
{
    float4 g_root_pos[TRAIL_NODE_MAX]; // 刀の根元(鍔)のワールド座標履歴 [0:最新 ～ 7:最古]
    float4 g_tip_pos[TRAIL_NODE_MAX];  // 刀の切っ先のワールド座標履歴 [0:最新 ～ 7:最古]
    float4 g_trail_color;              // 軌道のカラー(rgb) + 全体アルファ(a)
    float  g_taper_rate;               // 末尾に向かう軌道幅の先細り率(0.0～1.0)
    float3 g_padding;
}

// Catmull-Romスプライン補間：離散的なフレーム座標から滑らかな円弧軌道を生成する
float3 CatmullRom(float3 p0, float3 p1, float3 p2, float3 p3, float t)
{
    float t2 = t * t;
    float t3 = t2 * t;
    return 0.5f * (
        (2.0f * p1) +
        (-p0 + p2) * t +
        (2.0f * p0 - 5.0f * p1 + 4.0f * p2 - p3) * t2 +
        (-p0 + 3.0f * p1 - 3.0f * p2 + p3) * t3
    );
}

VS_OUTPUT main(VS_INPUT VSInput)
{
    VS_OUTPUT ret;

    // 静的グリッド頂点のUVを取得
    // u : 0.0(現在の刀位置) ～ 1.0(軌道の末尾)
    // v : 0.0(鍔・根元側)   ～ 1.0(切っ先側)
    float u = saturate(VSInput.TexCoords0.x);
    float v = saturate(VSInput.TexCoords0.y);

    // u(0～1)を履歴配列のインデックス(0～7)へ対応付け、前後4制御点でスプライン補間する
    float scaled = u * (float)(TRAIL_NODE_MAX - 1);
    int idx = min((int)floor(scaled), TRAIL_NODE_MAX - 1);
    float localT = scaled - (float)idx;

    int i0 = max(idx - 1, 0);
    int i1 = idx;
    int i2 = min(idx + 1, TRAIL_NODE_MAX - 1);
    int i3 = min(idx + 2, TRAIL_NODE_MAX - 1);

    float3 rootPos = CatmullRom(
        g_root_pos[i0].xyz, g_root_pos[i1].xyz, g_root_pos[i2].xyz, g_root_pos[i3].xyz, localT);
    float3 tipPos = CatmullRom(
        g_tip_pos[i0].xyz, g_tip_pos[i1].xyz, g_tip_pos[i2].xyz, g_tip_pos[i3].xyz, localT);

    // 末尾(u→1)ほど根元を切っ先側へ寄せ、三日月状の鋭い剣閃シルエットに変形する
    float3 taperedRoot = lerp(rootPos, tipPos, u * g_taper_rate);

    // v(0:根元 ～ 1:切っ先)で線形補間してリボン上の3Dワールド頂点座標を決定
    float4 lWorldPosition;
    lWorldPosition.xyz = lerp(taperedRoot, tipPos, v);
    lWorldPosition.w = 1.0f;

    // ワールド座標 → ビュー座標 → 射影座標変換
    float4 lViewPosition;
    lViewPosition.xyz = mul(lWorldPosition, g_base.viewMatrix);
    lViewPosition.w = 1.0f;
    ret.svPos = mul(lViewPosition, g_base.projectionMatrix);

    // ピクセルシェーダへUVとカラーを引き継ぐ
    ret.uv = float2(u, v);
    ret.color = g_trail_color;

    return ret;
}
