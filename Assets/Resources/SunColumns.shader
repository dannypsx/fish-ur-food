Shader "Abyssborne/SunColumns" { SubShader {Tags {"Queue"="Transparent" "RenderType"="Transparent"} Blend SrcAlpha One Cull Off ZWrite Off
Pass {CGPROGRAM
#pragma vertex vert
#pragma fragment frag
#include "UnityCG.cginc"
struct A{float4 p:POSITION;float4 color:COLOR;};struct O{float4 p:SV_POSITION;float3 world:TEXCOORD0;float intensity:TEXCOORD1;};
O vert(A a){O o;o.p=UnityObjectToClipPos(a.p);o.world=mul(unity_ObjectToWorld,a.p).xyz;o.intensity=a.color.r;return o;}
fixed4 frag(O i):SV_Target{float depth=saturate((i.world.y+14)/15);float light=.70+.30*sin(i.world.x*.65+i.world.z*.54+_Time.y*.38);float dist=distance(i.world,_WorldSpaceCameraPos);return fixed4(.48,.82,1,.105*pow(saturate(i.intensity),2.4)*depth*light*saturate(dist*.20)*exp(-.034*dist));}
ENDCG } } }
