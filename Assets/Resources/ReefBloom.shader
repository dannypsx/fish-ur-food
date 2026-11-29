Shader "Hidden/Abyssborne/ReefBloom" {
    Properties {
        _MainTex ("Source", 2D) = "black" {}
        _ReefBloomTex ("Highlights", 2D) = "black" {}
        _BlurAxis ("Blur axis", Vector) = (1,0,0,0)
    }
    SubShader {
        Cull Off ZWrite Off ZTest Always
        CGINCLUDE
        #include "UnityCG.cginc"
        sampler2D _MainTex, _ReefBloomTex;
        float4 _MainTex_TexelSize;
        float2 _BlurAxis;

        float4 Highlights(v2f_img i) : SV_Target {
            float2 d=abs(_MainTex_TexelSize.xy);
            float3 c=(tex2D(_MainTex,i.uv+d).rgb+tex2D(_MainTex,i.uv-d).rgb+
                      tex2D(_MainTex,i.uv+d*float2(-1,1)).rgb+tex2D(_MainTex,i.uv+d*float2(1,-1)).rgb)*.25;
            float peak=max(c.r,max(c.g,c.b));
            return float4(c*smoothstep(.76,1.30,peak),1);
        }
        float4 Blur(v2f_img i) : SV_Target {
            float2 axis=_BlurAxis*abs(_MainTex_TexelSize.xy);
            float4 c=tex2D(_MainTex,i.uv)*.27;
            c+=(tex2D(_MainTex,i.uv+axis*1.45)+tex2D(_MainTex,i.uv-axis*1.45))*.24;
            c+=(tex2D(_MainTex,i.uv+axis*3.4)+tex2D(_MainTex,i.uv-axis*3.4))*.125;
            return c;
        }
        float4 Composite(v2f_img i) : SV_Target {
            float3 base=tex2D(_MainTex,i.uv).rgb;
            float3 glow=tex2D(_ReefBloomTex,i.uv).rgb;
            float3 exposed=base+glow*.33;
            float peak=max(exposed.r,max(exposed.g,exposed.b));
            return float4(exposed/(1+max(0,peak-.71)*.57),1);
        }
        ENDCG
        Pass {
            CGPROGRAM
            #pragma vertex vert_img
            #pragma fragment Highlights
            ENDCG
        }
        Pass {
            CGPROGRAM
            #pragma vertex vert_img
            #pragma fragment Blur
            ENDCG
        }
        Pass {
            CGPROGRAM
            #pragma vertex vert_img
            #pragma fragment Composite
            ENDCG
        }
    }
}
