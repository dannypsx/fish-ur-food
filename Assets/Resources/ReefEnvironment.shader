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

            float surfacePores(float2 p)
            {
                float2 cell = floor(p);
                float2 offset = float2(hash2D(cell), hash2D(cell + 12.4)) * .46 + .27;
                return 1 - smoothstep(.075, .19, length(frac(p) - offset));
            }

            float4 frag(Varyings input, fixed facing : VFACE) : SV_Target {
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
                    float ripple = dot(p, float2(3.1, 7.2)) + valueNoise(p * .31) * 8 + sin(p.x * 1.25) * .52;
                    float crossRipples = dot(p, float2(7.7,-2.4)) + broad * 8;
                    float crest = sin(ripple) * .5 + .5;
                    float rippleFade = 1 - smoothstep(10, 23, distanceToCamera);
                    float grain = (valueNoise(p * 68) - .5) * grainFade;
                    float fragments = surfacePores(p * 17) * grainFade;
                    float patch = smoothstep(.36,.78,valueNoise(p * .59 + 19));
                    float3 openSand = lerp(float3(.26,.34,.39), float3(.60,.65,.62), broad);
                    float3 nurserySand = lerp(float3(.42,.31,.24), float3(.87,.71,.48), broad);
                    albedo = lerp(openSand, nurserySand, sheltered);
                    albedo = lerp(albedo, albedo * float3(.56,.78,.82), patch * .55);
                    albedo *= .83 + .18 * crest + grain * .24 + fragments * .14;
                    normal = normalize(normal + rippleFade * (float3(.081,0,.166) * cos(ripple)
                        + float3(.049,0,-.024) * cos(crossRipples)));
                } else {
                    float2 stone = (p + input.world.y * float2(.6,.83)) * 7.2;
                    float sediment = valueNoise(stone);
                    float grain = valueNoise((p - input.world.y * .47) * 55) - .5;
                    float strata = sin(input.world.y * 17 + valueNoise(p * 1.7) * 6) * .5 + .5;
                    float algae = smoothstep(.38,.74,valueNoise(stone * .16));
                    float3 limestone = albedo * _Tint.rgb * lerp(float3(.66,.67,.81), float3(.78,1.03,.84), algae);
                    float tips = smoothstep(.08,.92,input.height);
                    float pores = surfacePores(stone * 2.45) * grainFade;
                    float3 coral = _Tint.rgb * (.34 + .47 * tips + .32 * max(albedo.r,albedo.g));
                    coral *= .98 - pores * .34;
                    albedo = lerp(limestone * (.88 + .20 * strata), coral, _Coral);
                    albedo *= .76 + sediment * .41 + grain * grainFade * .21;
                    float2 relief = float2(valueNoise(stone + float2(.29,0)), valueNoise(stone + float2(0,.29))) - sediment;
                    normal = normalize(normal + float3(relief.x,0,relief.y) * (.89 * grainFade));
                }

                float3 lightDirection = normalize(_ReefSunDirection);
                float lambert = saturate(dot(normal, lightDirection));
                float shadow = SHADOW_ATTENUATION(input);
                float3 sun = ReefSunlight(depth) * shadow;
                float caustics = ReefCaustics(input.world, normal, depth);
                float3 ambient = lerp(float3(.25,.32,.48), float3(.42,.56,.68), saturate(normal.y * .5 + .5));
                float cavity = lerp(.72, 1, saturate(input.height * 2 + .30 + normal.y * .28));
                float3 rgb = albedo * (ambient * lerp(cavity, 1, _Sand) + lambert * float3(1.13,1.18,1.15) * sun);
                rgb += caustics * float3(.39,.57,.66) * sun;
                float tip = smoothstep(.24,.87,input.height);
                float polyp = smoothstep(.57,.94,valueNoise(p * 23 + input.world.y * 14));
                rgb += _Tint.rgb * _Glow * tip * (.48 + .99 * polyp);
                return float4(ThroughWater(rgb, input.world), 1);
            }
            ENDCG
        }
        UsePass "Legacy Shaders/VertexLit/SHADOWCASTER"
    }
}
