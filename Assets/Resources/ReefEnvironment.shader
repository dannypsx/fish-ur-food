Shader "Abyssborne/Reef Environment" {
    Properties {
        _Sand ("Sand", Float) = 0
        _Current ("Current", Float) = 0
        _Tint ("Tint", Color) = (1,1,1,1)
        _Coral ("Coral", Float) = 0
        _Glow ("Fluorescence", Float) = 0
    }
    SubShader {
        Tags { "RenderType"="Opaque" }
        Cull Off
        Pass {
            Tags { "LightMode"="ForwardBase" }
            CGPROGRAM
            #pragma target 3.0
            #pragma vertex vert
            #pragma fragment frag
            #pragma multi_compile_fwdbase nolightmap nodirlightmap nodynlightmap novertexlight
            #include "UnityCG.cginc"
            #include "AutoLight.cginc"
            #include "ReefOptics.cginc"

            float _Sand, _Current, _Coral, _Glow;
            float4 _Tint;
            struct App {
                float4 vertex : POSITION;
                float3 normal : NORMAL;
                fixed4 color : COLOR;
            };
            struct Varyings {
                float4 pos : SV_POSITION;
                float3 world : TEXCOORD0;
                half3 normal : TEXCOORD1;
                fixed3 color : COLOR;
                float height : TEXCOORD2;
                SHADOW_COORDS(3)
            };

            Varyings vert(App v) {
                Varyings o;
                float3 anchor = unity_ObjectToWorld._m03_m13_m23;
                float3 world = mul(unity_ObjectToWorld, v.vertex).xyz;
                o.height = world.y - anchor.y;
                float bend = pow(saturate(o.height / lerp(1,3,step(1.5,_Current))), 2) * _Current;
                float time = _Time.y;
                world.x += bend * (.095 * sin(time * 1.3 + world.z * .59) + .045 * sin(time * 2.1 + world.x));
                world.z += bend * .055 * sin(time * 1.4 + world.x * .58);
                o.pos = UnityWorldToClipPos(world);
                o.world = world;
                o.normal = UnityObjectToWorldNormal(v.normal);
                o.color = v.color.rgb;
                v.vertex = mul(unity_WorldToObject, float4(world,1));
                TRANSFER_SHADOW(o);
                return o;
            }

            float hash2D(float2 samplePos) {
                samplePos = frac(samplePos * float2(123.34, 456.21));
                samplePos += dot(samplePos, samplePos + 45.32);
                return frac(samplePos.x * samplePos.y);
            }

            float valueNoise(float2 samplePos) {
                float2 cell = floor(samplePos);
                float2 f = frac(samplePos);
                float2 weight = f * f * (3.0 - 2.0 * f);
                return lerp(lerp(hash2D(cell), hash2D(cell + float2(1,0)), weight.x),
                            lerp(hash2D(cell + float2(0,1)), hash2D(cell + 1), weight.x), weight.y);
            }

            float caustic(float2 p, float time) {
                float2 warp = float2(sin(p.y * 1.5 + time), sin(p.x * 1.3 - time * .82));
                float a = sin(p.x * 2.2 + p.y * .6 + warp.x * 1.45 + time);
                float b = sin(p.y * 2.4 - p.x * .72 + warp.y * 1.5 - time * .68);
                return pow(saturate(1 - abs(a + b) * 1.9), 4) * (.35 + .65 * abs(a));
            }

            fixed4 frag(Varyings input, fixed facing : VFACE) : SV_Target {
                float3 normal = normalize(input.normal);
                if (facing < 0) normal = -normal;
                float2 p = input.world.xz;
                float depth = max(0, 1 - input.world.y);
                float distanceToCamera = distance(input.world, _WorldSpaceCameraPos);
                float grainFade = 1 - smoothstep(4, 16, distanceToCamera);
                float3 albedo = input.color;

                if (_Sand > .5) {
                    float broad = valueNoise(p * .32) * .66 + valueNoise(p * .94) * .34;
                    float sheltered = 1 - smoothstep(-7, 20, p.y + 3 * (broad - .5));
                    float ripple = dot(p, float2(3.6, 8.1)) + valueNoise(p * .29) * 6 + sin(p.x * 1.8) * .35;
                    float crest = sin(ripple) * .5 + .5;
                    float grain = (valueNoise(p * 85) - .5) * grainFade;
                    float shell = step(.91, hash2D(floor(p * 22))) * grainFade;
                    float3 openSand = lerp(float3(.42,.46,.46), float3(.77,.72,.62), broad);
                    float3 nurserySand = lerp(float3(.47,.35,.20), float3(.99,.79,.46), broad);
                    albedo = lerp(openSand, nurserySand, sheltered);
                    albedo *= .83 + .18 * crest + grain * .19 + shell * .11;
                    normal = normalize(normal + float3(.064,0,.125) * cos(ripple));
                } else {
                    float2 stone = (p + input.world.y * float2(.6,.83)) * 7.2;
                    float sediment = valueNoise(stone);
                    float grain = valueNoise((p - input.world.y * .47) * 55) - .5;
                    albedo = lerp(albedo * _Tint.rgb, _Tint.rgb * (.42 + .61 * max(albedo.r,albedo.g)), _Coral);
                    albedo *= .77 + sediment * .42 + grain * grainFade * .18;
                    float2 relief = float2(valueNoise(stone + float2(.29,0)), valueNoise(stone + float2(0,.29))) - sediment;
                    normal = normalize(normal + float3(relief.x,0,relief.y) * (.65 * grainFade));
                }

                float3 lightDirection = normalize(_ReefSunDirection);
                float lambert = saturate(dot(normal, lightDirection));
                float attenuation = exp(-depth * .052);
                float shadow = SHADOW_ATTENUATION(input);
                float2 projection = p + depth * lightDirection.xz / lightDirection.y;
                float caustics = .67 * caustic(projection * 1.57, _Time.y * .47);
                caustics += .33 * caustic(projection.yx * 2.83 + 1.6, -_Time.y * .63);
                caustics *= attenuation * (.23 + .77 * lambert);
                float3 rgb = albedo * (float3(.33,.45,.56) + lambert * float3(1.04,1.10,1.05) * attenuation * shadow);
                rgb += caustics * float3(.26,.39,.44) * shadow;
                float tip = smoothstep(.24,.87,input.height);
                float polyp = smoothstep(.57,.94,valueNoise(p * 23 + input.world.y * 14));
                rgb += _Tint.rgb * _Glow * tip * (.48 + .99 * polyp);
                return fixed4(ThroughWater(rgb, input.world), 1);
            }
            ENDCG
        }
        UsePass "Legacy Shaders/VertexLit/SHADOWCASTER"
    }
}
