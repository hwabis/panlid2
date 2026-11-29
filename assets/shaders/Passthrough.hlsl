struct VSInput
{
    float2 pos : POS;
    // todo use rectangle pos, size, rot
};

[shader("vertex")]
float4 VertMain(VSInput input) : SV_POSITION
{
    return float4(input.pos, 0.0, 1.0);
}

[shader("fragment")]
float4 FragMain() : SV_TARGET
{
    return float4(1.0, 0.0, 0.0, 1.0);
}
