Shader "Abyssborne/SunColumns" { SubShader {Tags {"Queue"="Transparent" "RenderType"="Transparent"} Blend SrcAlpha One Cull Off ZWrite Off
Pass {CGPROGRAM
#pragma vertex vert
#pragma fragment frag
#include "UnityCG.cginc"
struct A{float4 p:POSITION;float4 color:COLOR;};struct O{float4 p:SV_POSITION;float3 world:TEXCOORD0;float intensity:TEXCOORD1;};
O vert(A a){O o;o.p=UnityObjectToClipPos(a.p);o.world=mul(unity_ObjectToWorld,a.p).xyz;o.intensity=a.color.r;return o;}
fixed4 frag(O i):SV_Target{float fade=saturate((i.world.y+12)/13);float light=.6+.4*sin(i.world.x*.8+i.world.z*.6+_Time.y*.38);float dist=distance(i.world,_WorldSpaceCameraPos);return fixed4(.50,.88,.83,.075*i.intensity*fade*light*saturate(dist*.23)*exp(-.028*dist));}
ENDCG } } }
