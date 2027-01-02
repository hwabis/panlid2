import panlid2;

struct RoundedUniforms {
    float4 BorderColor;
    float2 UvOrigin;
    float2 UvExtent;
    float2 Size;
    float CornerRadius;
    float BorderWidth;
};

[[vk::binding(0, 2)]]
Sampler2D Texture;

[[vk::binding(0, 3)]]
ConstantBuffer<RoundedUniforms> Params;

[shader("fragment")]
float4 FragMain(VSOutput input) : SV_TARGET {
    float2 t = (input.Uv - Params.UvOrigin) / Params.UvExtent;
    float2 p = (t - 0.5) * Params.Size;
    float2 halfSize = Params.Size * 0.5;

    float dist = SdRoundedBox(p, halfSize, Params.CornerRadius);
    float aa = max(fwidth(dist), 1e-4);

    float outerAlpha = 1.0 - smoothstep(-aa * 0.5, aa * 0.5, dist);
    if (outerAlpha <= 0.0) {
        discard;
    }

    float4 fill = Texture.Sample(input.Uv) * input.Color;

    if (Params.BorderWidth > 0.0) {
        float innerCoverage =
            1.0 - smoothstep(-Params.BorderWidth - aa * 0.5, -Params.BorderWidth + aa * 0.5, dist);
        fill = lerp(Params.BorderColor, fill, innerCoverage);
    }

    return float4(fill.rgb, fill.a * outerAlpha);
}
