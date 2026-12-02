[[vk::binding(0, 1)]]
cbuffer ViewUniforms
{
    float2 WindowSize;
};

struct VSInput
{
    float2 Position : POS;
    float4 ColorRgba : COLOR_RGBA;
    // todo use rectangle pos, size, rot
};

struct VSOutput
{
    float4 Position : SV_Position;
    float4 ColorRgba : COLOR_RGBA;
};

[shader("vertex")]
VSOutput VertMain(VSInput input)
{
    float2 ndc = (input.Position / WindowSize) * 2.0 - 1.0;
    ndc.y = -ndc.y;

    VSOutput output;
    output.Position = float4(ndc, 0.0, 1.0);
    output.ColorRgba = input.ColorRgba;
    return output;
}

[shader("fragment")]
float4 FragMain(VSOutput input) : SV_TARGET
{
    return input.ColorRgba;
}
