// Shader Module for 2D ui

#define CLS_CURVE   0x00000001
#define CLS_CHAMFER 0x00000002

struct VertexInput {
	float2 inPosition;
	float2 inTexCoord;
	uint inBindID;
};

struct InteractiveIdBuffer {
	float4 pos_scale;
	float4 color;
	float4 roundRadius;
	float4 uv_rect;
	uint texture;
	uint flags;
	uint frameId;
};

struct FrameIdBuffer {
	float4 pos_scale;
	float4 uv_rect;
	float4 roundRadius;
	float4 backgroundColor;
	uint flags;
};

[[vk::binding(0, 0)]] Sampler2D SharedSampler;

[[vk::binding(1, 0)]] Texture2D textures[];

[[vk::binding(2, 0)]] StructuredBuffer<InteractiveIdBuffer> IIB;

[[vk::binding(3, 0)]] StructuredBuffer<FrameIdBuffer> FIB;

struct VertexOutput {
	float4 pos : SV_POSITION;
	float2 fragTexCoord : TEXCOORD0;
	nointerpolation uint BindID;
};

float getCornerD(uint interactId, float2 p, float4 r) {
	float finalResult;

	uint flags = IIB[interactId].flags;

	uint isBothOrNone = ((flags & CLS_CURVE) && (flags & CLS_CHAMFER)) || ((flags ~ CLS_CURVE) && (flags ~ CLS_CHAMFER));

	if (isBothOrNone) {
		finalResult = 0;
		return finalResult;
	}
	
	if (flags & CLS_CURVE) {
		r.xy = (p.x>0.0) ? r.xy : r.zw;
		r.x = (p.y>0.0) ? r.x : r.y;
		float2 b = float2(abs(IIB[interactId].uv_rect.x - IIB[interactId].uv_rect.y), abs(IIB[interactId].uv_rect.z - IIB[interactId].uv_rect.w)) - r;
		float2 q = abs(p) - b + r.x;
		finalResult = min(max(q.x, q.y), 0.0) + length(max(q, 0.0)) - r.x;
	}
	
	return finalResult;
}

[shader("vertex")]
VertexOutput vertMain(VertexInput input) {
	VertexOutput output;
	output.pos = float4(input.inPosition, 0.0, 1.0);
	output.BindID = input.inBindID;
	output.fragTexCoord = input.inTexCoord;
	return output;
}

[shader("fragment")]
float4 fragMain(VertexOutput vertIn) : SV_Target
{	
	uint InteractId = vertIn.BindID;
	uint frameId = IIB[InteractId].frameId;

	float4 finalColor;

	float d = getCornerD(InteractId, vertIn.fragTexCoord, IIB[InteractId].roundRadius);
	float cornerAlpha = 1.0 - smoothstep(-0.5, 0.5, d);
	if (cornerAlpha <= 0.0)
		discard;

	finalColor = float4(IIB[InteractId].color.rgb, IIB[InteractId].color.a * cornerAlpha);
	
	return finalColor; 
}

