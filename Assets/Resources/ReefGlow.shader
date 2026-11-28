Shader "Abyssborne/Reef Glow" {
    SubShader {
        Tags { "Queue"="Transparent+10" "RenderType"="Transparent" }
        Cull Off ZWrite Off Blend One One
        Pass {
            CGPROGRAM
            #pragma vertex vert
            #pragma fragment frag
            #include "UnityCG.cginc"

            struct Vertex {
                float4 position : POSITION;
                float4 color : COLOR;
                float2 corner : TEXCOORD0;
            };
            struct Pixel {
                float4 position : SV_POSITION;
                float3 color : COLOR;
                float2 uv : TEXCOORD0;
            };

            Pixel vert(Vertex input) {
                Pixel output;
                float phase = dot(input.position.xz,float2(1.81,2.43)) + input.position.y;
                float time = _Time.y;
                float4 view = mul(UNITY_MATRIX_MV,input.position);
                view.xy += float2(sin(phase+time*.42),cos(phase+time*.52))*.10 + input.corner;
                output.position = mul(UNITY_MATRIX_P,view);
                output.color = input.color.rgb * exp(-abs(view.z)*.079)
                             * (.43 + .40*sin(phase+time*.94));
                output.uv = sign(input.corner);
                return output;
            }

            float4 frag(Pixel input) : SV_Target {
                float d = length(input.uv);
                float glow = pow(saturate(1-d),2)*.74 + exp(-d*d*43)*1.10;
                return float4(input.color*glow,0);
            }
            ENDCG
        }
    }
}
