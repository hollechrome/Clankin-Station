// Shader Module for 2D ui

struct VertexInput {
	float2 inPosition;
	float4 inColor;
	float2 inTexCoord;
	uint inBindID;
};

/*struct BindedBuffer {
	float4 pos_scale;
	float4 uv_rect;
	float4 color;
};*/

[[vk::binding(0, 0)]] Sampler2D SharedSampler;

[[vk::binding(1, 0)]] Texture2D textures[];

// [[vk::binding(2, 0)]] StructuredBuffer<BindedBuffer> sb;

struct VertexOutput {
	float4 pos : SV_POSITION;
	float4 color;
	float2 fragTexCoord;
	nointerpolation uint BindID;
};

[shader("vertex")]
VertexOutput vertMain(VertexInput input) {
	VertexOutput output;
	output.pos = float4(input.inPosition, 0.0, 1.0);
	output.BindID = input.inBindID;
	output.color = input.inColor;
	output.fragTexCoord = input.inTexCoord;
	return output;
}

[shader("fragment")]
float4 fragMain(VertexOutput vertIn) : SV_Target
{	
	return float4(textures[vertIn.BindID].Sample(SharedSampler, vertIn.fragTexCoord)); 
}

