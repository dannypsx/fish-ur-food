#ifndef ABYSSBORNE_REEF_OPTICS
#define ABYSSBORNE_REEF_OPTICS

float4 _ReefWaterColor;
float3 _ReefSunDirection;

float3 ThroughWater(float3 rgb, float3 worldPosition) {
    float pathLength = distance(worldPosition, _WorldSpaceCameraPos);
    float3 transmission = exp(-pathLength * float3(.055, .031, .021)
                              - pathLength * pathLength * .00083);
    return lerp(_ReefWaterColor.rgb, rgb, transmission);
}

#endif
