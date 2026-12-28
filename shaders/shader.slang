static float2 positions[3] = float2[](
    float2(0.0, -0.5),
    float2(0.5, 0.5),
    float2(-0.5, 0.5)
);
static float3 colors[3] = float3[](
    float3(1.0, 0.0, 0.0),
	float3(0.0, 1.0, 0.0),
	float3(0.0, 0.0, 1.0)
);
static float alphas[3] = float[](
    float(0.5),
    float(1),
    float(0.25)
);

struct VertexOutput {
    float4 sv_position : SV_Position;
    float3 color;
    float alpha;
};

[shader("vertex")]
VertexOutput vertMain(uint vid: SV_VertexID) {
    VertexOutput output;
    output.sv_position = float4(positions[vid], 0.0, 1.0);
    output.color = colors[vid];
    output.alpha = alphas[vid];
    return output;
}

[shader("fragment")]
float4 fragMain(VertexOutput inVert) : SV_Target {
    float3 color = inVert.color;
    float alpha = inVert.alpha;
    return float4(color, alpha);
}