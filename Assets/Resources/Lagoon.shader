Shader "Abyssborne/Lagoon" {
SubShader { Tags { "RenderType"="Opaque" } Cull Off
Pass { CGPROGRAM
#pragma vertex vert
#pragma fragment frag
#pragma multi_compile_fog
#include "UnityCG.cginc"
struct App {float4 vertex:POSITION; float3 normal:NORMAL; float4 color:COLOR; float2 uv:TEXCOORD0;};
struct Out {float4 pos:SV_POSITION; float3 world:TEXCOORD0; float3 normal:TEXCOORD1; float4 color:COLOR; float2 uv:TEXCOORD2; UNITY_FOG_COORDS(3)};
Out vert(App a){ Out o; float phase=unity_ObjectToWorld._m03*1.6+unity_ObjectToWorld._m23;
a.vertex.x+=a.uv.x*sin(_Time.y*6+phase+a.vertex.z*2.2);
o.pos=UnityObjectToClipPos(a.vertex); o.world=mul(unity_ObjectToWorld,a.vertex).xyz;
o.normal=UnityObjectToWorldNormal(a.normal);o.color=a.color;o.uv=a.uv;UNITY_TRANSFER_FOG(o,o.pos);return o;}
fixed4 frag(Out i):SV_Target{
float3 n=normalize(i.normal),v=normalize(_WorldSpaceCameraPos-i.world),l=normalize(float3(.42,.85,.32));
float2 p=i.world.xz*.85+i.world.y*.23; float t=_Time.y*.37;
float c=sin(p.x+sin(p.y+t))+sin(p.y*1.3+cos(p.x*.79-t));
float net=pow(saturate(1-abs(c)*2.4),5)*saturate(n.y+.15);
float rim=pow(1-saturate(dot(n,v)),3);
float3 rgb=i.color.rgb*(.54+.61*saturate(dot(n,l)))+net*float3(.13,.22,.18);
rgb+=rim*float3(.025,.12,.14)+pow(saturate(dot(reflect(-l,n),v)),35)*(.13+i.uv.y*.3);
fixed4 col=fixed4(rgb,1); UNITY_APPLY_FOG(i.fogCoord,col);return col;}
ENDCG } } }
