// todo share VSInput/VSOutput/VertMain with Passthrough.slang via a common Slang module
import ViewUniforms;

struct VSInput {
    float2 Position : POS;
    float2 Uv : UV;
    float4 Color : COLOR_RGBA;
};

struct VSOutput {
    float4 Position : SV_Position;
    float2 Uv : UV;
    float4 Color : COLOR_RGBA;
};

[shader("vertex")]
VSOutput VertMain(VSInput input) {
    float2 ndc = (input.Position / View.WindowSize) * 2.0 - 1.0;
    ndc.y = -ndc.y;

    VSOutput output;
    output.Position = float4(ndc, 0.0, 1.0);
    output.Uv = input.Uv;
    output.Color = input.Color;
    return output;
}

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

float SdRoundedBox(float2 p, float2 halfSize, float radius) {
    float r = min(radius, min(halfSize.x, halfSize.y));
    float2 q = abs(p) - (halfSize - r);
    return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r;
}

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
