cbuffer Projection : register(b0)
{
	row_major matrix proj;
}

cbuffer Transform : register(b1)
{
	row_major matrix world;
}

struct VertexInput 
{
	float3 pos : POSITION;
	float3 col : COLOR;
};

struct VertexOutput 
{
	float3 col : COLOR;
	float4 pos : SV_POSITION;
};

VertexOutput TestVertexShader(VertexInput input) 
{
	VertexOutput output;

	matrix vp = mul(world, proj);
	output.pos = mul(float4(input.pos, 1.0f), vp);
	output.col = output.col * 0.5f + 0.5f;

	return output;
}

