struct PixelInput 
{
	float3 color : COLOR;
	float4 pos : POSITION;
};

float4 TestPixelShader(PixelInput input) : SV_TARGET 
{
	// the most simple pixel shader
	// just return whatever color it receives as input.
	return float4(input.color, 1.0);
}