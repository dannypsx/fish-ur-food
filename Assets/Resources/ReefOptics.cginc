#ifndef ABYSSBORNE_REEF_OPTICS
#define ABYSSBORNE_REEF_OPTICS

float4 _ReefWaterColor;
float3 _ReefSunDirection;

float3 ReefSunlight(float depth)
{
    return exp(-max(0, depth) * float3(.086, .043, .026));
}

float ReefCausticBand(float2 p, float time)
{
    float2 warp = sin(p.yx * float2(1.37, 1.61) + time * float2(.89, -.73));
    float2 waves = sin(mul(float2x2(2.22,.63,-.71,2.46), p) + warp * 1.44 + time * float2(1,-.69));
    return pow(saturate(1 - abs(waves.x + waves.y) * 1.48), 4) * (.48 + .52 * abs(waves.x));
}

float ReefCaustics(float3 position, float3 normal, float depth)
{
    float2 projection = position.xz + depth * _ReefSunDirection.xz / max(.1, _ReefSunDirection.y);
    float time = _Time.y;
    float primary = ReefCausticBand(projection * 1.50, time * .51);
    float detail = ReefCausticBand(projection.yx * 2.71 + 1.6, -time * .64);
    float fade = 1 - smoothstep(14, 32, distance(position, _WorldSpaceCameraPos));
    return (.73 * primary + .27 * detail) * (.18 + .82 * saturate(dot(normal, _ReefSunDirection))) * fade;
}

float3 ReefFishLighting(float3 albedo, float3 normal, float3 view, float3 position, float gloss, float shadow)
{
    float depth = max(0, 1 - position.y);
    float3 sun = ReefSunlight(depth) * shadow;
    float3 light = _ReefSunDirection;
    float3 halfway = normalize(light + view + float3(0,.0001,0));
    float rim = pow(1 - saturate(dot(normal, view)), 3);
    float broad = pow(saturate(dot(normal, halfway)), 13) * gloss * .18;
    float specular = pow(saturate(dot(normal, halfway)), 54) * gloss;
    float3 ambient = lerp(float3(.26,.30,.43), float3(.47,.63,.75), saturate(normal.y * .5 + .5));
    float caustic = ReefCaustics(position, normal, depth);
    float3 rgb = albedo * (ambient + saturate(dot(normal, light)) * sun * float3(1.12,1.13,1.12));
    rgb += sun * (caustic * float3(.24,.43,.49) + (broad + specular) * float3(.58,.77,.89));
    rgb += rim * gloss * float3(.06,.15,.22);
    return rgb;
}

float3 ThroughWater(float3 rgb, float3 worldPosition) {
    float pathLength = distance(worldPosition, _WorldSpaceCameraPos);
    float depth = max(0, 1 - .5 * (worldPosition.y + _WorldSpaceCameraPos.y));
    float density = lerp(.90, 1.38, smoothstep(4, 14, depth));
    float3 transmission = exp(-pathLength * density * float3(.061, .028, .016)
                              - pathLength * pathLength * .00063);
    return lerp(_ReefWaterColor.rgb, rgb, transmission);
}

#endif
