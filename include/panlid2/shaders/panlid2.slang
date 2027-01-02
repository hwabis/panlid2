module panlid2;

public struct VSOutput {
    public float4 Position : SV_Position;
    public float2 Uv : UV;
    public float4 Color : COLOR_RGBA;
};

public float SdRoundedBox(float2 p, float2 halfSize, float radius) {
    float r = min(radius, min(halfSize.x, halfSize.y));
    float2 q = abs(p) - (halfSize - r);
    return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r;
}
