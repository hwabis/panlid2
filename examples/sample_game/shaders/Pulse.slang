import panlid2;

struct PulseUniforms {
    float Time;
};

[[vk::binding(0, 3)]]
ConstantBuffer<PulseUniforms> Params;

[shader("fragment")]
float4 FragMain(VSOutput input) : SV_TARGET {
    float wave = 0.5 + 0.5 * sin(Params.Time * 4.0);
    return float4(input.Color.rgb * (0.4 + 0.6 * wave), input.Color.a);
}
