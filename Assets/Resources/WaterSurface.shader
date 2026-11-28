Shader "Abyssborne/Water Surface" {
    SubShader {
        Tags { "RenderType"="Opaque" }
        Cull Off
        Pass {
            CGPROGRAM
            #pragma target 3.0
            #pragma vertex vert
            #pragma fragment frag
            #include "UnityCG.cginc"
            #include "ReefOptics.cginc"

            struct Varyings {
                float4 position : SV_POSITION;
                float3 world : TEXCOORD0;
            };

            Varyings vert(float4 vertex : POSITION) {
                Varyings output;
                output.position = UnityObjectToClipPos(vertex);
                output.world = mul(unity_ObjectToWorld, vertex).xyz;
                return output;
            }

            float2 slope(float2 p, float2 direction, float frequency, float speed, float amplitude) {
                return direction * cos(dot(p, direction) * frequency + _Time.y * speed) * amplitude;
            }

            fixed4 frag(Varyings input) : SV_Target {
                float2 p = input.world.xz;
                float2 waves = slope(p, float2(.87,.49), 2.2, -1.2, .15)
                             + slope(p, float2(-.32,.95), 3.7, .83, .095)
                             + slope(p, float2(.98,-.20), 6.3, -1.65, .065)
                             + slope(p, float2(.57,-.82), 11.5, 2.10, .037)
                             + slope(p, float2(-.73,.68), 19.2, -2.9, .026);
                float3 normal = normalize(float3(waves.x, 1, waves.y));
                float3 direction = normalize(input.world - _WorldSpaceCameraPos);
                float incidence = saturate(dot(direction, normal));
                float window = smoothstep(.62,.74,incidence);
                float3 sun = normalize(_ReefSunDirection);
                float3 through = refract(direction, -normal, 1.333);
                float fromSun = saturate(dot(through,sun));
                float haze = pow(fromSun, 9);
                float glitter = pow(fromSun, 95);
                float sparkle = pow(saturate(.50 + dot(waves, float2(.9,-.7))), 3);
                float3 reflection = float3(.067,.33,.53) + incidence * float3(.12,.29,.33);
                reflection += sparkle * float3(.19,.36,.43);
                reflection = lerp(reflection, reflection * float3(1.19,1.08,.76),1-smoothstep(-11,16,p.y));
                float3 sky = lerp(float3(.35,.69,.89),float3(.65,.98,1.14),incidence);
                sky += haze * float3(.61,.64,.52) + glitter * float3(1.45,1.34,.95);
                return fixed4(ThroughWater(lerp(reflection,sky,window), input.world), 1);
            }
            ENDCG
        }
    }
}
