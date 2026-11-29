Shader "Abyssborne/Lagoon" {
    Properties { _JawOpen ("Jaw opening", Range(0,1)) = 0 }
    SubShader {
        Tags { "RenderType"="Opaque" }
        Cull Off
        CGINCLUDE
        #include "UnityCG.cginc"
        #include "ReefOptics.cginc"

        float _JawOpen;
        struct App {
            float4 vertex : POSITION;
            float3 normal : NORMAL;
            float4 color : COLOR;
            float2 uv : TEXCOORD0;
            float2 jaw : TEXCOORD1;
        };

        float2 RotateJaw(float2 value, float rotation) {
            float s,c;
            sincos(rotation,s,c);
            return float2(c*value.x-s*value.y,s*value.x+c*value.y);
        }

        void PoseFish(inout App v) {
            float phase=unity_ObjectToWorld._m03*1.6+unity_ObjectToWorld._m23;
            v.vertex.x+=v.uv.x*sin(_Time.y*6+phase+v.vertex.z*2.2);
            float rotation=_JawOpen*v.jaw.x*1.12;
            float2 hinge=float2(-.022,.69);
            v.vertex.yz=RotateJaw(v.vertex.yz-hinge,rotation)+hinge;
            v.normal.yz=RotateJaw(v.normal.yz,rotation);
        }
        ENDCG

        Pass {
            Tags { "LightMode"="ForwardBase" }
            CGPROGRAM
            #pragma target 3.0
            #pragma vertex vert
            #pragma fragment frag
            #pragma multi_compile_fwdbase nolightmap nodirlightmap nodynlightmap novertexlight
            #include "AutoLight.cginc"

            struct Out {
                float4 pos : SV_POSITION;
                float3 world : TEXCOORD0;
                float3 normal : TEXCOORD1;
                float gloss : TEXCOORD2;
                float4 color : COLOR;
                SHADOW_COORDS(3)
                float3 body : TEXCOORD4;
                float pattern : TEXCOORD5;
            };

            Out vert(App v) {
                float3 body=v.vertex.xyz;
                PoseFish(v);
                Out o;
                o.pos=UnityObjectToClipPos(v.vertex);
                o.world=mul(unity_ObjectToWorld,v.vertex).xyz;
                o.normal=UnityObjectToWorldNormal(v.normal);
                o.color=v.color;
                o.gloss=v.uv.y;
                o.body=body;
                o.pattern=v.jaw.y;
                TRANSFER_SHADOW(o);
                return o;
            }

            float4 frag(Out i, fixed facing : VFACE) : SV_Target {
                float3 normal=i.normal*rsqrt(max(dot(i.normal,i.normal),.000001))*(facing<0?-1:1);
                float3 view=normalize(_WorldSpaceCameraPos-i.world);
                float radius=max(.045,length(i.body.xy*float2(1.75,1)));
                float latitude=i.body.y/radius;
                float2 scales=float2(i.body.z*21,latitude*10);
                scales.x+=frac(floor(scales.y)*.5);
                float2 cut=frac(scales)-.5;
                float scaleShape=length(float2(cut.x*.79,cut.y+cut.x*cut.x*.35));
                float edging=smoothstep(.30,.42,scaleShape)*(1-smoothstep(.43,.52,scaleShape));
                float detail=(1-smoothstep(2.8,6.2,distance(_WorldSpaceCameraPos,i.world)))*i.gloss;
                detail*=1-smoothstep(.63,.96,abs(i.body.z));
                detail*=1-smoothstep(.86,1,abs(latitude));
                float gloss=i.gloss*(1-detail*edging*.35);
                float3 albedo=i.color.rgb*(1+detail*(edging*.30-saturate(scaleShape)*.23));
                float2 spots = float2(i.body.z * 10, latitude * 6);
                spots.x += frac(floor(spots.y)*.5);
                float2 shift = sin(floor(spots) * float2(8.3,5.4) + floor(spots.yx)) * .12;
                float spot = 1-smoothstep(.12,.23,length(frac(spots)-.5-shift));
                float bodyMask = (1-smoothstep(.76,.98,abs(i.body.z))) * (1-smoothstep(.80,.96,abs(latitude)));
                float patternFade = 1-smoothstep(6,15,distance(_WorldSpaceCameraPos,i.world));
                albedo=lerp(albedo,float3(.21,.56,.66),spot*bodyMask*i.pattern*patternFade*.78);
                float3 rgb=ReefFishLighting(albedo,normal,view,i.world,gloss,SHADOW_ATTENUATION(i));
                return float4(ThroughWater(rgb,i.world),1);
            }
            ENDCG
        }
        Pass {
            Tags { "LightMode"="ShadowCaster" }
            CGPROGRAM
            #pragma target 3.0
            #pragma vertex shadowVert
            #pragma fragment shadowFrag
            #pragma multi_compile_shadowcaster

            struct ShadowOut { V2F_SHADOW_CASTER; };
            ShadowOut shadowVert(App v) {
                PoseFish(v);
                ShadowOut o;
                TRANSFER_SHADOW_CASTER_NORMALOFFSET(o)
                return o;
            }
            float4 shadowFrag(ShadowOut i) : SV_Target { SHADOW_CASTER_FRAGMENT(i) }
            ENDCG
        }
    }
}
