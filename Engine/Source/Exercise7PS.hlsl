struct PhongMaterialData
{
    float4 diffuseColour;
    float Kd;
    float Ks;
    float shininess;
    bool hasDiffuseTex;
};

cbuffer PerInstance : register(b1)
{
    float4x4 modelMat;
    float4x4 normalMat;
    PhongMaterialData material;
};

cbuffer PerFrame : register(b2)
{
    float3 L; // Light direction, from the light to the surface
    float pad0;
    float3 Lc; // Light colour
    float pad1;
    float3 Ac; // Ambient colour
    float pad2;
    float3 viewPos; // Camera position
    float pad3;
};

Texture2D diffuseTex : register(t0);
SamplerState diffuseSamp : register(s0);

float4 exercise7PS(float3 worldPos : POSITION, float3 normal : NORMAL, float2 texCoord : TEXCOORD) : SV_TARGET
{
    const float3 Cd = material.hasDiffuseTex ? diffuseTex.Sample(diffuseSamp, texCoord).rgb * material.diffuseColour.rgb : material.diffuseColour.rgb;

    const float3 N = normalize(normal); // Interpolation changes its length
    const float NdotL = -dot(N, L);

    float3 colour = Ac * Cd;

    // Faces away from the light only receive the ambient colour
    if (NdotL > 0.0)
    {
        const float3 V = normalize(viewPos - worldPos);
        const float3 R = reflect(L, N);

        colour += material.Kd * Cd * Lc * NdotL + material.Ks * Lc * pow(max(dot(V, R), 0.0), material.shininess);
    }

    return float4(colour, 1.0);
}