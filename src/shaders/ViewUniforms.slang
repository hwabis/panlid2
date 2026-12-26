struct ViewUniforms {
    float2 WindowSize;
};

[[vk::binding(0, 1)]]
ConstantBuffer<ViewUniforms> View;
