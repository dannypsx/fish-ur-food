using UnityEngine;

public sealed class LagoonWorld {
    public const float Edge=40f;
    public static float Bed(float x,float z){return -7+1.4f*Mathf.Sin(.135f*x)+1.2f*Mathf.Cos(.17f*z)-Mathf.SmoothStep(0,5,Mathf.InverseLerp(4,30,z));}
    public static Color Tint(string hex){Color c;ColorUtility.TryParseHtmlString("#"+hex,out c);return c;}
    public static GameObject Model(string name,Mesh mesh,Material material,Transform parent=null){
        var g=new GameObject(name);g.transform.SetParent(parent,false);g.AddComponent<MeshFilter>().sharedMesh=mesh;g.AddComponent<MeshRenderer>().sharedMaterial=material;return g;
    }
    static float R(float a,float b){return Random.Range(a,b);}
    static void Branch(ReefMesh m,Vector3 p,Vector3 dir,float length,int generation,Color c){
        Vector3 q=p+dir.normalized*length; Color end=Color.Lerp(c,Tint("FFDBAF"),.14f);
        m.Limb(p,q,length*.12f,length*(generation==0?.035f:.085f),c,end);
        if(generation==0)return;
        for(int i=-1;i<=1;i+=2)Branch(m,q,(dir+new Vector3(i*R(.36f,1),.05f,R(-.53f,.53f))).normalized,length*R(.58f,.8f),generation-1,end);
    }
    public static void Create(Material material){
        var terrain=new ReefMesh();int side=91;
        for(int z=0;z<side;z++)for(int x=0;x<side;x++){
            float wx=x-45,wz=z-45; float n=Mathf.PerlinNoise(x*.21f,z*.21f);
            terrain.Vertex(new Vector3(wx,Bed(wx,wz),wz),Color.Lerp(Tint("558A82"),Tint("DFC894"),n));
            if(x>0&&z>0){int i=z*side+x;terrain.Quad(i-side-1,i-1,i,i-side);}
        }
        Model("Rippled sand",terrain.Finish("Lagoon floor"),material);
        var garden=new ReefMesh();
        for(int i=0;i<172;i++){
            if(i>0 && i%12==0){
                Model("Coral colony",garden.Finish("Reef patch"),material);
                garden=new ReefMesh();
            }
            float x=R(-39,39),z=R(-39,39);
            if(i<24){x=(i%2==0?-1:1)*R(3.4f,9);z=R(-16,13);}
            var basePos=new Vector3(x,Bed(x,z)-.12f,z);float scale=R(.42f,1.4f);
            Color c=Tint(new[]{"E87662","D19D3F","836AC0","D65382","47B8A8"}[i%5]);
            garden.Limb(basePos,basePos+Vector3.up*.58f*scale,scale*1.3f,scale*.76f,Tint("466F6D"),Tint("829785"),9);
            Vector3 p=basePos+Vector3.up*.5f*scale;
            if(i%3==0){for(int j=0;j<5;j++)Branch(garden,p,new Vector3(R(-.6f,.6f),1,R(-.4f,.4f)),scale*R(.65f,1.18f),3,c);}
            else if(i%3==1){for(int j=0;j<7;j++){
                Vector3 a=p+new Vector3(R(-.65f,.65f),0,R(-.65f,.65f))*scale;
                Vector3 top=a+Vector3.up*R(.3f,1.3f)*scale;
                garden.Limb(a,top,.11f*scale,.30f*scale,c*.68f,c,12);
                garden.Limb(top,top+Vector3.up*.008f,.215f*scale,.20f*scale,c,Tint("603D51"),12);
            }}else{for(int j=0;j<7;j++){Vector3 a=p+new Vector3(R(-.75f,.75f),R(0,.7f),R(-.75f,.75f))*scale;
                garden.Limb(a,a+Vector3.up*.13f*scale,.19f*scale,R(.4f,.8f)*scale,c*.72f,Color.Lerp(c,Color.white,.27f),14);}}
        }
        Model("Staghorn, table and tube coral",garden.Finish("Coral colonies"),material);
        var shafts=new ReefMesh();
        for(int i=0;i<58;i++){
            var top=new Vector3(R(-37,37),.9f,R(-37,37));var bottom=top+new Vector3(-4,-13,1.8f);
            var across=new Vector3(.8f,0,.55f)*R(.35f,1.3f);
            int left=shafts.Vertex(top-across,Color.black),mid=shafts.Vertex(top,Color.white),right=shafts.Vertex(top+across,Color.black);
            int lo=shafts.Vertex(bottom-across*1.9f,Color.black),center=shafts.Vertex(bottom,Color.white),hi=shafts.Vertex(bottom+across*1.9f,Color.black);
            shafts.Quad(left,mid,center,lo);shafts.Quad(mid,right,hi,center);
        }
        Model("Filtered sunlight",shafts.Finish("Light shafts"),new Material(Resources.Load<Shader>("SunColumns")));
        var ceiling=new ReefMesh();int a0=ceiling.Vertex(new Vector3(-50,1,-50),Tint("70D9CC")),a1=ceiling.Vertex(new Vector3(-50,1,50),Tint("83DCCB")),a2=ceiling.Vertex(new Vector3(50,1,50),Tint("A0E5CD")),a3=ceiling.Vertex(new Vector3(50,1,-50),Tint("63C4C9"));
        ceiling.Quad(a0,a1,a2,a3);Model("Water surface",ceiling.Finish("Surface"),material);
    }
}


