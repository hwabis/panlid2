import panlid2;

[[vk::binding(0, 2)]]
Sampler2D Texture;

[shader("fragment")]
float4 FragMain(VSOutput input) : SV_TARGET { return Texture.Sample(input.Uv) * input.Color; }
