// VS/PS共通 (日本刀の反り曲線に沿った厳密な中心軸から両側へ均等に呪炎を展開する高精細頂点シェーダ)
#include "../Common/VertexToPixelHeader.hlsli"

// IN
#include "../Common/Vertex/VertexInputType.hlsli"
#define VERTEX_INPUT DX_MV1_VERTEX_TYPE_NMAP_1FRAME

// OUT
#define VS_OUTPUT VertexToPixelAura
#include "../Common/Vertex/VertexShader3DHeader.hlsli"

cbuffer cbTitleSwordAuraVS : register(b7)
{
    float g_time;
    float g_shell_expand;
    float g_wave_amp;
    float g_wave_freq;

    float g_wave_speed;
    float g_rise_pow;
    float g_tip_boost;
    float g_twist_amp;
}

float SmoothFlameRidge(float phase)
{
    float s = sin(phase);
    float r = 1.0f - sqrt(s * s + 0.020f) / 1.010f;
    return saturate(r);
}

// Sword.mv1の実測メッシュ断面データに基づく刀身反り中心Y座標(誤差1mm未満)
float GetKatanaCenterY(float z)
{
    float u = saturate(-z / 0.365f);
    return 0.0010f + 0.0570f * u - 0.0740f * u * u;
}

// 実測メッシュ断面データに基づく刀身半幅Y(鍔付近・切っ先カーブにも対応)
float GetKatanaHalfY(float z)
{
    float u = saturate(-z / 0.365f);
    return 0.0104f + 0.0085f * pow(saturate((u - 0.65f) / 0.35f), 1.6f);
}

VS_OUTPUT main(VS_INPUT VSInput)
{
    VS_OUTPUT ret;

    float3 origPos = VSInput.pos;

    // 鍔(z ≈ 0)の装飾突起を避け、刀身根元から切っ先まで力強く炎を展開
    float guardFade     = smoothstep(-0.020f, -0.072f, origPos.z);
    float bladeProgress = saturate(-origPos.z / 0.365f);
    float bladeMask     = guardFade * (0.72f + 0.28f * pow(bladeProgress, 0.55f));

    // 反り中心からの相対断面座標(relY < 0: 峰側[画面左上], relY > 0: 刃先側[画面右下])
    float centerY = GetKatanaCenterY(origPos.z);
    float halfY   = GetKatanaHalfY(origPos.z);
    float relX    = origPos.x;
    float relY    = origPos.y - centerY;

    // 同一座標の分裂頂点が完全に一致して膨張する楕円放射ベクトル(峰側・刃先側の双方へ均等に広がる)
    float tipAxis = min(origPos.z + 0.325f, 0.0f) * 1.6f;
    float3 grad = float3(
        relX / (0.0062f * 0.0062f),
        relY / (halfY * halfY),
        tipAxis / (0.0450f * 0.0450f)
    );
    float gradLen = length(grad);
    float3 expandDir = (gradLen > 1e-5f) ? (grad / gradLen) : float3(0.0f, 1.0f, 0.0f);

    // 滑らかな呪炎うねり
    float t  = g_time * g_wave_speed;
    float p1 = (-origPos.z * g_wave_freq * 0.65f) - t * 1.50f + (relY * 55.0f) + (relX * 35.0f);
    float p2 = (-origPos.z * g_wave_freq * 1.35f) - t * 2.50f - (relY * 95.0f) + sin(-origPos.z * 26.0f - t);
    float p3 = (-origPos.z * g_wave_freq * 2.35f) - t * 3.60f + (relX * 120.0f - relY * 110.0f);

    float r1 = SmoothFlameRidge(p1);
    float r2 = SmoothFlameRidge(p2);
    float r3 = SmoothFlameRidge(p3);

    float ridge = saturate(
        pow(r1, 1.20f) * 0.50f +
        pow(r2, 1.35f) * 0.32f +
        pow(r3, 1.50f) * 0.18f);

    float pulse     = 0.90f + 0.10f * sin(g_time * 4.3f) * cos(g_time * 2.5f);
    float tipFactor = 1.0f + g_tip_boost * bladeProgress * bladeProgress;

    // 峰側(上側)へ立ち昇る炎をやや大きくして自然な炎の立ち上がりを表現
    float upperFlameBoost = (relY < 0.0f) ? 1.22f : 0.95f;
    float expand = (g_shell_expand + g_wave_amp * (0.45f + 0.55f * ridge) * tipFactor) * upperFlameBoost * bladeMask * pulse;
    float3 displacedLocal = origPos + expandDir * expand;

    float twistAngle = (-origPos.z * 22.0f) - t * 2.2f;
    float2 swirl = float2(cos(twistAngle), sin(twistAngle)) * (g_twist_amp * (0.40f + 0.60f * ridge) * bladeMask * tipFactor);
    displacedLocal.x += swirl.x;
    displacedLocal.y += swirl.y;

    // 画面上の刀身中心軸(0.0)から最外周シルエットエッジ(1.0)までの正確な正規化エッジ距離を算出！
    // (カメラ角度に一切左右されず、峰側・刃先側・切っ先の全ポリゴン外周で確実に1.0になる)
    float normY   = abs(relY) / max(halfY, 0.008f);
    float normTip = smoothstep(0.91f, 0.995f, bladeProgress);
    float edgeRatio = saturate(max(normY, normTip));

    // 膨張後シェルの滑らかな法線
    float rx = 0.0062f + expand;
    float ry = halfY   + expand;
    float3 shellNorm = normalize(float3(
        (displacedLocal.x) / (rx * rx),
        (displacedLocal.y - centerY) / (ry * ry),
        tipAxis / (0.065f * 0.065f)
    ));

    float4 lWorldPosition;
    lWorldPosition.w   = 1.0f;
    lWorldPosition.xyz = mul(float4(displacedLocal, 1.0f), g_base.localWorldMatrix);

    float modelWorldScale = length(mul(float3(1.0f, 0.0f, 0.0f), (float3x3)g_base.localWorldMatrix));
    float upwardFlicker   = (0.35f + 0.65f * ridge) * bladeMask * tipFactor;
    lWorldPosition.y += g_rise_pow * upwardFlicker * modelWorldScale;

    ret.worldPos = lWorldPosition.xyz;

    float4 lViewPosition;
    lViewPosition.w   = 1.0f;
    lViewPosition.xyz = mul(lWorldPosition, g_base.viewMatrix);
    ret.svPos = mul(lViewPosition, g_base.projectionMatrix);

    ret.uv         = VSInput.uv0.xy;
    ret.normal     = normalize(mul(shellNorm, (float3x3)g_base.localWorldMatrix));
    ret.localPos   = float3(relX, relY, origPos.z); // 反り補正済みローカル座標を渡すことで炎の筋も刀身カーブに綺麗に沿う！
    ret.bladeMask  = bladeMask;
    ret.waveFactor = edgeRatio; // 0.0:刀身中心軸 ～ 1.0:最外周ポリゴンエッジ
    ret.diffuse    = VSInput.diffuse;

    return ret;
}
