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
        #include "ReefOptics.cginc"
        sampler2D _MainTex, _ReefBloomTex;
        float4 _MainTex_TexelSize;
        float2 _BlurAxis;
        UNITY_DECLARE_DEPTH_TEXTURE(_CameraDepthTexture);
        float3 _ReefViewRight, _ReefViewUp, _ReefViewForward, _ReefViewPosition;

        float3 UnderwaterScatter(float2 uv)
        {
            float2 depthUV = uv;
            #if UNITY_UV_STARTS_AT_TOP
            if (_MainTex_TexelSize.y < 0) depthUV.y = 1 - depthUV.y;
            #endif
            float2 clip = uv * 2 - 1;
            float3 direction = _ReefViewForward + _ReefViewRight * clip.x + _ReefViewUp * clip.y;
            float rayScale = length(direction);
            direction /= rayScale;
            float cameraDepth = max(0, 1 - _ReefViewPosition.y);
            float stop = LinearEyeDepth(SAMPLE_DEPTH_TEXTURE(_CameraDepthTexture,depthUV)) * rayScale;
            float surface = direction.y > .001 ? cameraDepth / direction.y : 36;
            float travel = min(30,min(stop,surface));
            float stepSize = travel * .25;
            float light = 0;
            float time = _Time.y * .45;
            [unroll]
            for (int tap = 0; tap < 4; tap++)
            {
                float distanceAlongRay = (tap + .5) * stepSize;
                float3 samplePosition = _ReefViewPosition + direction * distanceAlongRay;
                float depth = max(0,1-samplePosition.y);
                float2 source = samplePosition.xz + depth * _ReefSunDirection.xz / max(.1,_ReefSunDirection.y);
                float folds = ReefCausticBand(source*.53,time);
                float transmission = exp(-depth * .17 - distanceAlongRay * .08);
                light += (.13 + folds * .70) * transmission;
            }
            float forwardScatter = pow(saturate(dot(direction,_ReefSunDirection)*.5+.5),5);
            return light * stepSize * (.036 + .106*forwardScatter) * float3(.10,.55,.82);
        }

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
            float3 exposed=base+glow*.33+UnderwaterScatter(i.uv);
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
            #pragma target 3.0
            #pragma fragment Composite
            ENDCG
        }
    }
}
