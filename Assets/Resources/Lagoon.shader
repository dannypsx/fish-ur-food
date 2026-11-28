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
                TRANSFER_SHADOW(o);
                return o;
            }

            float4 frag(Out i, fixed facing : VFACE) : SV_Target {
                float3 normal=i.normal*rsqrt(max(dot(i.normal,i.normal),.000001))*(facing<0?-1:1);
                float3 view=normalize(_WorldSpaceCameraPos-i.world);
                float3 light=normalize(_ReefSunDirection);
                float shade=SHADOW_ATTENUATION(i);
                float depth=max(0,1-i.world.y);
                float daylight=exp(-depth*.052)*shade;
                float2 p=(i.world.xz+depth*light.xz/light.y)*1.28;
                float time=_Time.y*.42;
                float net=sin(p.x*2.1+sin(p.y*1.5+time))+sin(p.y*2.5+cos(p.x*.9-time));
                float caustic=pow(saturate(1-abs(net)*2.2),4)*saturate(normal.y+.15);
                float rim=pow(1-saturate(dot(normal,view)),3);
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
                float3 halfVector=light+view;
                halfVector*=rsqrt(max(dot(halfVector,halfVector),.000001));
                float specular=pow(saturate(dot(normal,halfVector)),34)*i.gloss*(1-detail*edging*.30);
                float3 albedo=i.color.rgb*(1+detail*(edging*.24-saturate(scaleShape)*.22));
                float3 rgb=albedo*(float3(.33,.45,.57)+saturate(dot(normal,light))*daylight*float3(1.01,1.06,1.06));
                rgb+=daylight*(caustic*float3(.18,.29,.31)+specular*float3(.55,.63,.67));
                rgb+=rim*i.gloss*float3(.04,.12,.18);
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
