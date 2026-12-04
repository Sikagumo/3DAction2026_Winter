// VS/PS共通
#include "../Common/VertexToPixelHeader.hlsli"

// IN
#include "../Common/Vertex/VertexInputType.hlsli"
#define VERTEX_INPUT DX_MV1_VERTEX_TYPE_NMAP_1FRAME

// OUT
#define VS_OUTPUT VertexToPixelAura
#include "../Common/Vertex/VertexShader3DHeader.hlsli"

// 定数バッファ：スロット7番目 (ModelRenderer::CONSTANT_BUF_SLOT_BEGIN_VS)
cbuffer cbSwordAuraVS : register(b7)
{
    float g_time;          // 経過時間
    float g_shell_expand;  // 法線方向への基本オーラ膨張量(ローカル空間)
    float g_wave_amp;      // 呪いの炎・突起振幅(ローカル空間)
    float g_wave_freq;     // 刀身方向の呪詛波の周波数

    float g_wave_speed;    // 呪いが刀身を這い上がる速度
    float g_rise_pow;      // ワールド上方向(+Y)へ立ち昇る瘴気量
    float g_tip_boost;     // 切っ先に向かう増幅率
    float g_twist_amp;     // 刀身に絡みつく螺旋変位量
}

VS_OUTPUT main(VS_INPUT VSInput)
{
    VS_OUTPUT ret;

    float3 origPos = VSInput.pos;
    float3 localNorm = normalize(VSInput.norm);

    // 刀モデル(Sword.mv1)は z > 0 が柄、z ≈ 0 が鍔、z < 0 (-0.365まで) が刀身～切っ先
    // 柄の部分ではオーラを抑え、鍔から刀身・切っ先にかけて禍々しく噴き出させる
    float guardFade = smoothstep(0.020f, -0.025f, origPos.z);
    float bladeProgress = saturate(-origPos.z / 0.365f);
    float bladeMask = guardFade * (0.55f + 0.45f * pow(bladeProgress, 0.60f));

    // リッジ波(1 - abs(sin))を多段合成し、丸い膨らみではなく鋭く逆立つ「呪いの炎の舌」を頂点変位で作る
    float t = g_time * g_wave_speed;
    float p1 = (-origPos.z * g_wave_freq) - t * 1.45f + (origPos.y * 55.0f) + (origPos.x * 40.0f);
    float p2 = (-origPos.z * g_wave_freq * 2.31f) - t * 2.60f - (origPos.y * 110.0f) + sin(-origPos.z * 35.0f - t);
    float p3 = (-origPos.z * g_wave_freq * 4.47f) - t * 4.10f + (origPos.x * 170.0f - origPos.y * 130.0f);
    float p4 = (-origPos.z * g_wave_freq * 7.73f) - t * 5.80f + (origPos.y * 210.0f);

    float r1 = 1.0f - abs(sin(p1));
    float r2 = 1.0f - abs(sin(p2));
    float r3 = 1.0f - abs(sin(p3));
    float r4 = 0.5f + 0.5f * sin(p4);

    // 鋭い炎の尾根係数 (0.0 ～ 1.0)
    float ridge = saturate(pow(r1, 1.8f) * 0.48f + pow(r2, 2.0f) * 0.32f + pow(r3, 2.2f) * 0.20f);
    ridge = saturate(ridge * (0.80f + 0.35f * r4));

    // 禍々しい不規則な鼓動
    float pulse = 0.85f + 0.15f * sin(g_time * 4.1f) * cos(g_time * 2.3f);
    float tipFactor = 1.0f + g_tip_boost * bladeProgress * bladeProgress;

    // 法線方向への膨張 + 鋭く脈動する呪炎突起
    float expand = (g_shell_expand + g_wave_amp * ridge * tipFactor) * bladeMask * pulse;
    float3 displacedLocal = origPos + localNorm * expand;

    // 2. 刀身に絡みつく螺旋状の怨念うねり
    float twistAngle = (-origPos.z * 26.0f) - t * 2.4f;
    float2 swirl = float2(cos(twistAngle), sin(twistAngle)) * (g_twist_amp * (0.35f + 0.65f * ridge) * bladeMask * tipFactor);
    displacedLocal.x += swirl.x;
    displacedLocal.y += swirl.y;

    // 3. ローカル座標 → ワールド座標変換
    float4 lWorldPosition;
    lWorldPosition.w = 1.0f;
    lWorldPosition.xyz = mul(float4(displacedLocal, 1.0f), g_base.localWorldMatrix);

    // 4. ワールド上方向(+Y)へ陽炎・怨念のように立ち昇る変位(モデルのスケールに自動追従)
    float modelWorldScale = length(mul(float3(1.0f, 0.0f, 0.0f), (float3x3)g_base.localWorldMatrix));
    float upwardFlicker = (0.25f + 0.75f * pow(ridge, 1.3f)) * bladeMask * tipFactor;
    lWorldPosition.y += g_rise_pow * upwardFlicker * modelWorldScale;

    ret.worldPos = lWorldPosition.xyz;

    // ワールド座標 → ビュー座標 → 射影座標変換
    float4 lViewPosition;
    lViewPosition.w = 1.0f;
    lViewPosition.xyz = mul(lWorldPosition, g_base.viewMatrix);
    ret.svPos = mul(lViewPosition, g_base.projectionMatrix);

    // ピクセルシェーダへの引き継ぎ
    ret.uv = VSInput.uv0.xy;
    ret.normal = normalize(mul(localNorm, (float3x3)g_base.localWorldMatrix));
    ret.localPos = origPos;
    ret.bladeMask = bladeMask;
    ret.waveFactor = ridge;
    ret.diffuse = VSInput.diffuse;

    return ret;
}
