Shader "Abyssborne/Plume" { SubShader {Tags {"Queue"="Transparent" "RenderType"="Transparent"} Blend SrcAlpha OneMinusSrcAlpha Cull Off ZWrite Off
Pass {CGPROGRAM
#pragma vertex vert
#pragma fragment frag
#include "UnityCG.cginc"
struct V{float4 p:POSITION;float2 uv:TEXCOORD0;float4 c:COLOR;};struct O{float4 p:SV_POSITION;float2 uv:TEXCOORD0;float4 c:COLOR;};
O vert(V v){O o;o.p=UnityObjectToClipPos(v.p);o.uv=v.uv;o.c=v.c;return o;}
fixed4 frag(O i):SV_Target{float d=length(i.uv-.5)*2;return fixed4(i.c.rgb,i.c.a*(1-smoothstep(.05,1,d)));}
ENDCG } } }
