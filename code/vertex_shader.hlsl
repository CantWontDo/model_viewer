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

	// combine individual object transformations with projection
	matrix vp = mul(world, proj);
	output.pos = mul(float4(input.pos, 1.0f), vp);
	// remap the normal values in a [-1, 1] range to a [0, 1] range so that it can be visualized properly.
	// red -> x slope
	// blue -> y slope
	// green -> z slope 
	// or some permutation of above I'm not too sure
	output.col = input.col * 0.5f + 0.5f;

	return output;
}

