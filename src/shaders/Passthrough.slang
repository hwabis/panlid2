import ViewUniforms;

struct VSInput
{
    float2 Position : POS;
    float2 Uv : UV;
    float4 Color : COLOR_RGBA;
};

struct VSOutput
{
    float4 Position : SV_Position;
    float2 Uv : UV;
    float4 Color : COLOR_RGBA;
};

[shader("vertex")]
VSOutput VertMain(VSInput input)
{
    float2 ndc = (input.Position / View.WindowSize) * 2.0 - 1.0;
    ndc.y = -ndc.y;

    VSOutput output;
    output.Position = float4(ndc, 0.0, 1.0);
    output.Uv = input.Uv;
    output.Color = input.Color;
    return output;
}

[[vk::binding(0, 2)]]
Sampler2D Texture;

[shader("fragment")]
float4 FragMain(VSOutput input) : SV_TARGET
{
    return Texture.Sample(input.Uv) * input.Color;
}
