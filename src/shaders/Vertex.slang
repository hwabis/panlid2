import panlid2;

struct ViewUniforms {
    float2 WindowSize;
};

[[vk::binding(0, 1)]]
ConstantBuffer<ViewUniforms> View;

struct VSInput {
    float2 Position : POS;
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
