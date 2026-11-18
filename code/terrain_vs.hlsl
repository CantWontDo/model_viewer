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
	output.pos = float4(input.pos, 1.0f);
	output.col = input.col;

	return output;
}

