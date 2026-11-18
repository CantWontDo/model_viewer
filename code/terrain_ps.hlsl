struct PixelInput 
{
	float3 color : COLOR;
};

float4 TestPixelShader(PixelInput input) : SV_TARGET 
{
	return float4(input.color, 1.0);
}