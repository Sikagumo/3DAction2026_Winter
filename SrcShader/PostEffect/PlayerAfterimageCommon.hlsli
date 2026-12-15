// プレイヤーモデル(Player.mv1)残像用・4ボーン/8ボーン共通スキニング＆残像頂点変位実装
#include "../Common/VertexToPixelHeader.hlsli"
#include "../Common/Vertex/VertexInputType.hlsli"

#define VS_OUTPUT VertexToPixelAfterimage
#include "../Common/Vertex/VertexShader3DHeader.hlsli"

// 定数バッファ：スロット7番目 (ModelRenderer::CONSTANT_BUF_SLOT_BEGIN_VS)
cbuffer cbPlayerAfterimageVS : register(b7)
{
    float3 g_ghost_offset;   // 現在位置から過去の回避軌跡位置へのワールドオフセット
    float  g_ghost_alpha;    // この残像レイヤーの基本不透明度

    float3 g_trail_dir;      // 残像が尾を引く方向ベクトル(回避進行方向の逆ベクトル)
    float  g_stretch_len;    // 背面頂点を残像方向へ引き伸ばすスピードストリーク長

    float  g_shell_expand;   // 輪郭をわずかに膨張させる幻影シェル厚
    float  g_time;           // 経過時間
    float  g_inv_progress;   // 回避無敵の残り時間フェード係数 (1.0 ～ 0.0)
    float  g_layer_rate;     // 残像インデックス率 (0.0:最新 ～ 1.0:最古)
}

VS_OUTPUT main(VS_INPUT VSInput)
{
    VS_OUTPUT ret;

    // 1. DxLib標準のスキニング行列配列(b3: g_localWorldMatrix.lwMatrix)を用いたボーン変形
    float4 lLocalWorldMatrix[3];
    lLocalWorldMatrix[0]  = g_localWorldMatrix.lwMatrix[VSInput.blendIndices0.x + 0] * VSInput.blendWeight0.x;
    lLocalWorldMatrix[1]  = g_localWorldMatrix.lwMatrix[VSInput.blendIndices0.x + 1] * VSInput.blendWeight0.x;
    lLocalWorldMatrix[2]  = g_localWorldMatrix.lwMatrix[VSInput.blendIndices0.x + 2] * VSInput.blendWeight0.x;

    lLocalWorldMatrix[0] += g_localWorldMatrix.lwMatrix[VSInput.blendIndices0.y + 0] * VSInput.blendWeight0.y;
    lLocalWorldMatrix[1] += g_localWorldMatrix.lwMatrix[VSInput.blendIndices0.y + 1] * VSInput.blendWeight0.y;
    lLocalWorldMatrix[2] += g_localWorldMatrix.lwMatrix[VSInput.blendIndices0.y + 2] * VSInput.blendWeight0.y;

    lLocalWorldMatrix[0] += g_localWorldMatrix.lwMatrix[VSInput.blendIndices0.z + 0] * VSInput.blendWeight0.z;
    lLocalWorldMatrix[1] += g_localWorldMatrix.lwMatrix[VSInput.blendIndices0.z + 1] * VSInput.blendWeight0.z;
    lLocalWorldMatrix[2] += g_localWorldMatrix.lwMatrix[VSInput.blendIndices0.z + 2] * VSInput.blendWeight0.z;

    lLocalWorldMatrix[0] += g_localWorldMatrix.lwMatrix[VSInput.blendIndices0.w + 0] * VSInput.blendWeight0.w;
    lLocalWorldMatrix[1] += g_localWorldMatrix.lwMatrix[VSInput.blendIndices0.w + 1] * VSInput.blendWeight0.w;
    lLocalWorldMatrix[2] += g_localWorldMatrix.lwMatrix[VSInput.blendIndices0.w + 2] * VSInput.blendWeight0.w;

#if (VERTEX_INPUT == DX_MV1_VERTEX_TYPE_NMAP_8FRAME)
    lLocalWorldMatrix[0] += g_localWorldMatrix.lwMatrix[VSInput.blendIndices1.x + 0] * VSInput.blendWeight1.x;
    lLocalWorldMatrix[1] += g_localWorldMatrix.lwMatrix[VSInput.blendIndices1.x + 1] * VSInput.blendWeight1.x;
    lLocalWorldMatrix[2] += g_localWorldMatrix.lwMatrix[VSInput.blendIndices1.x + 2] * VSInput.blendWeight1.x;

    lLocalWorldMatrix[0] += g_localWorldMatrix.lwMatrix[VSInput.blendIndices1.y + 0] * VSInput.blendWeight1.y;
    lLocalWorldMatrix[1] += g_localWorldMatrix.lwMatrix[VSInput.blendIndices1.y + 1] * VSInput.blendWeight1.y;
    lLocalWorldMatrix[2] += g_localWorldMatrix.lwMatrix[VSInput.blendIndices1.y + 2] * VSInput.blendWeight1.y;

    lLocalWorldMatrix[0] += g_localWorldMatrix.lwMatrix[VSInput.blendIndices1.z + 0] * VSInput.blendWeight1.z;
    lLocalWorldMatrix[1] += g_localWorldMatrix.lwMatrix[VSInput.blendIndices1.z + 1] * VSInput.blendWeight1.z;
    lLocalWorldMatrix[2] += g_localWorldMatrix.lwMatrix[VSInput.blendIndices1.z + 2] * VSInput.blendWeight1.z;

    lLocalWorldMatrix[0] += g_localWorldMatrix.lwMatrix[VSInput.blendIndices1.w + 0] * VSInput.blendWeight1.w;
    lLocalWorldMatrix[1] += g_localWorldMatrix.lwMatrix[VSInput.blendIndices1.w + 1] * VSInput.blendWeight1.w;
    lLocalWorldMatrix[2] += g_localWorldMatrix.lwMatrix[VSInput.blendIndices1.w + 2] * VSInput.blendWeight1.w;
#endif

    float4 lLocalPosition = float4(VSInput.pos, 1.0f);
    float3 skinnedWorldPos;
    skinnedWorldPos.x = dot(lLocalPosition, lLocalWorldMatrix[0]);
    skinnedWorldPos.y = dot(lLocalPosition, lLocalWorldMatrix[1]);
    skinnedWorldPos.z = dot(lLocalPosition, lLocalWorldMatrix[2]);

    float3 skinnedWorldNorm;
    skinnedWorldNorm.x = dot(VSInput.norm, lLocalWorldMatrix[0].xyz);
    skinnedWorldNorm.y = dot(VSInput.norm, lLocalWorldMatrix[1].xyz);
    skinnedWorldNorm.z = dot(VSInput.norm, lLocalWorldMatrix[2].xyz);
    float normLen = length(skinnedWorldNorm);
    skinnedWorldNorm = (normLen > 1e-5f) ? (skinnedWorldNorm / normLen) : float3(0.0f, 1.0f, 0.0f);

    // 2. 過去の回避軌跡オフセット適用 ＋ 背面側の頂点を残像方向へ引き伸ばすスピードストリーク頂点変位
    float3 trailDir = g_trail_dir;
    float  tLen = length(trailDir);
    trailDir = (tLen > 1e-4f) ? (trailDir / tLen) : float3(0.0f, 0.0f, -1.0f);

    // 回避進行方向の背面側(残像が尾を引く側)に向いている頂点ほど後方へ滑らかに引き伸ばす
    float wakeAlign = saturate(dot(skinnedWorldNorm, trailDir) * 0.80f + 0.20f);
    float windWave1 = 0.5f + 0.5f * sin(skinnedWorldPos.y * 0.24f - g_time * 26.0f + g_layer_rate * 4.2f);
    float windWave2 = 0.5f + 0.5f * cos((skinnedWorldPos.x + skinnedWorldPos.z) * 0.18f - g_time * 19.0f);
    float streakWave = 0.55f + 0.45f * (windWave1 * 0.65f + windWave2 * 0.35f);

    float streakPull = pow(wakeAlign, 1.45f) * g_stretch_len * streakWave;

    float3 ghostWorldPos = skinnedWorldPos
                         + g_ghost_offset
                         + trailDir * streakPull
                         + skinnedWorldNorm * g_shell_expand;

    // 3. ビュー・プロジェクション変換
    float4 lWorldPosition = float4(ghostWorldPos, 1.0f);
    float4 lViewPosition;
    lViewPosition.w   = 1.0f;
    lViewPosition.xyz = mul(lWorldPosition, g_base.viewMatrix);
    ret.svPos = mul(lViewPosition, g_base.projectionMatrix);

    ret.uv         = VSInput.uv0.xy;
    ret.worldPos   = ghostWorldPos;
    ret.normal     = skinnedWorldNorm;
    ret.ghostParam = float4(saturate(g_ghost_alpha * g_inv_progress), wakeAlign, g_layer_rate, g_time);
    ret.diffuse    = VSInput.diffuse;

    return ret;
}
