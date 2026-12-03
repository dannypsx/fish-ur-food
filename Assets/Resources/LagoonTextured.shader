// Textured version of Lagoon.shader for hand-made creature models loaded by CreatureArt.
// UV0 = texture coordinates, UV1 = (body swing weight, jaw weight).
// _SwimRate / _SwimScale come from the species' motion_spec.json (CreatureArt); the defaults
// give the same wave as Lagoon.shader.
// Uses the same swim wave, sun, caustics and ReefOptics water fog as the procedural fish.
Shader "Abyssborne/Lagoon Textured" {
    Properties {
        _MainTex ("Albedo", 2D) = "white" {}
        _Color ("Tint", Color) = (1,1,1,1)
        [Normal] _BumpMap ("Normal map", 2D) = "bump" {}
        _BumpScale ("Normal strength", Range(0,2)) = 1
        _Gloss ("Gloss", Range(0,1)) = .6
        _JawOpen ("Jaw opening", Range(0,1)) = 0
        _JawHinge ("Jaw hinge (y, z)", Vector) = (-.022, .69, 0, 0)
        _JawAngle ("Jaw angle at full opening", Float) = .6
        _SwimRate ("Swim wave rate (rad/s)", Float) = 6
        _SwimScale ("Swim wave amplitude scale", Float) = 1
    }
    SubShader {
        Tags { "RenderType"="Opaque" }
        Cull Off
        CGINCLUDE
        #include "UnityCG.cginc"
        #include "ReefOptics.cginc"

        float _JawOpen, _JawAngle, _SwimRate, _SwimScale;
        float4 _JawHinge;
        struct App {
            float4 vertex : POSITION;
            float3 normal : NORMAL;
            float4 tangent : TANGENT;
            float2 uv : TEXCOORD0;
            float2 anim : TEXCOORD1;
        };

        float2 RotateJaw(float2 value, float rotation) {
            float s,c;
            sincos(rotation,s,c);
            return float2(c*value.x-s*value.y,s*value.x+c*value.y);
        }

        void PoseFish(inout App v) {
            float phase=unity_ObjectToWorld._m03*1.6+unity_ObjectToWorld._m23;
            v.vertex.x+=_SwimScale*v.anim.x*sin(_Time.y*_SwimRate+phase+v.vertex.z*2.2);
            float rotation=_JawOpen*v.anim.y*_JawAngle;
            float2 hinge=_JawHinge.xy;
            v.vertex.yz=RotateJaw(v.vertex.yz-hinge,rotation)+hinge;
            v.normal.yz=RotateJaw(v.normal.yz,rotation);
            v.tangent.yz=RotateJaw(v.tangent.yz,rotation);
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

            sampler2D _MainTex, _BumpMap;
            float4 _MainTex_ST, _Color;
            float _BumpScale, _Gloss;

            struct Out {
                float4 pos : SV_POSITION;
                float2 uv : TEXCOORD0;
                float3 world : TEXCOORD1;
                float3 normal : TEXCOORD2;
                float3 tangent : TEXCOORD3;
                float3 bitangent : TEXCOORD4;
                SHADOW_COORDS(5)
            };

            Out vert(App v) {
                PoseFish(v);
                Out o;
                o.pos=UnityObjectToClipPos(v.vertex);
                o.uv=TRANSFORM_TEX(v.uv,_MainTex);
                o.world=mul(unity_ObjectToWorld,v.vertex).xyz;
                o.normal=UnityObjectToWorldNormal(v.normal);
                o.tangent=UnityObjectToWorldDir(v.tangent.xyz);
                o.bitangent=cross(o.normal,o.tangent)*v.tangent.w*unity_WorldTransformParams.w;
                TRANSFER_SHADOW(o);
                return o;
            }

            float4 frag(Out i, fixed facing : VFACE) : SV_Target {
                float side=facing<0?-1:1;
                float3 tangentNormal=UnpackNormal(tex2D(_BumpMap,i.uv));
                tangentNormal.xy*=_BumpScale;
                float3 normal=normalize(tangentNormal.x*i.tangent+tangentNormal.y*i.bitangent+tangentNormal.z*i.normal)*side;
                float3 view=normalize(_WorldSpaceCameraPos-i.world);
                float3 albedo=tex2D(_MainTex,i.uv).rgb*_Color.rgb;
                float3 rgb=ReefFishLighting(albedo,normal,view,i.world,_Gloss,SHADOW_ATTENUATION(i));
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
