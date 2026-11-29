Shader "Abyssborne/SunColumns" { SubShader {Tags {"Queue"="Transparent" "RenderType"="Transparent"} Blend SrcAlpha One Cull Off ZWrite Off
Pass {CGPROGRAM
#pragma vertex vert
#pragma fragment frag
#include "UnityCG.cginc"
struct A{float4 p:POSITION;float4 color:COLOR;};struct O{float4 p:SV_POSITION;float3 world:TEXCOORD0;float intensity:TEXCOORD1;};
O vert(A a){O o;o.p=UnityObjectToClipPos(a.p);o.world=mul(unity_ObjectToWorld,a.p).xyz;o.intensity=a.color.r;return o;}
float4 frag(O i):SV_Target
{
    float depth=max(0,.9-i.world.y);
    float dist=distance(i.world,_WorldSpaceCameraPos);
    float nearSurface=smoothstep(0,1.1,depth);
    float falloff=exp(-depth*.125-dist*.035);
    float drift=.70+.30*sin(i.world.x*.65+i.world.z*.54+_Time.y*.38);
    float alpha=.20*pow(saturate(i.intensity),2.2)*nearSurface*falloff*drift*smoothstep(1.1,6,dist);
    return float4(.35,.76,1,alpha);
}
ENDCG } } }
