using System.Collections.Generic;
using UnityEngine;


// Shared mesh builder for terrain, coral colonies and swimming animals.
public sealed class ReefMesh {
    readonly List<Vector3> points=new List<Vector3>();
    readonly List<Color> colors=new List<Color>();
    readonly List<Vector2> weights=new List<Vector2>();
    readonly List<Vector2> jawWeights=new List<Vector2>();
    readonly List<int> faces=new List<int>();
    public int Vertex(Vector3 p,Color c,float swing=0,float gloss=0,float jaw=0,float pattern=0){
        points.Add(p); colors.Add(c); weights.Add(new Vector2(swing,gloss)); jawWeights.Add(new Vector2(jaw,pattern)); return points.Count-1;
    }
    public void Tri(int a,int b,int c){faces.Add(a);faces.Add(b);faces.Add(c);}
    public void Quad(int a,int b,int c,int d){Tri(a,b,c);Tri(a,c,d);}
    public void Limb(Vector3 a,Vector3 b,float r,float end,Color baseColor,Color tip,int sides=7){
        Vector3 axis=(b-a).normalized,right=Vector3.Cross(axis,Mathf.Abs(axis.y)>.85f?Vector3.forward:Vector3.up).normalized;
        Vector3 front=Vector3.Cross(axis,right);
        int start=points.Count;
        for(int i=0;i<sides;i++){float angle=i*2*Mathf.PI/sides;
            Vector3 normal=right*Mathf.Cos(angle)+front*Mathf.Sin(angle);
            Vertex(a+normal*r,baseColor);Vertex(b+normal*end,tip);}
        int cap=Vertex(b,tip);
        for(int i=0;i<sides;i++){int j=start+2*i,k=start+2*((i+1)%sides);
            Quad(j,k,k+1,j+1);Tri(j+1,k+1,cap);}
    }
    public Mesh Finish(string label){
        var m=new Mesh{name=label};
        m.SetVertices(points);m.SetColors(colors);m.SetUVs(0,weights);m.SetUVs(1,jawWeights);m.SetTriangles(faces,0);
        m.RecalculateNormals();m.RecalculateBounds();return m;
    }
    static Color Hex(string h){Color value;ColorUtility.TryParseHtmlString("#"+h,out value);return value;}
    public static Mesh Fish(int kind){
        var m=new ReefMesh(); const int rings=25,sides=28,lipRings=4;
        int[,] lowerLip=new int[lipRings,2];
        Color back=Hex(new[]{"246B79","164967","703627","793A32"}[kind]);
        Color side=Hex(new[]{"9EE0CD","ECB34F","ED8062","DC8062"}[kind]);
        float depth=new[]{.24f,.43f,.46f,.28f}[kind];
        for(int j=0;j<=rings;j++){float t=j/(float)rings;
            float rad=Mathf.Max(.014f,Mathf.Pow(Mathf.Sin(Mathf.PI*t),.68f)*Mathf.Lerp(1.38f,.70f,t));
            for(int k=0;k<sides;k++){float a=2*Mathf.PI*k/sides;float y=Mathf.Sin(a);
                Color c=Color.Lerp(side,back,Mathf.SmoothStep(0,1,(y+.05f)*1.2f));
                if(y<-.35f)c=Color.Lerp(c,Hex("DFE1C6"),(-y-.35f)*1.45f);
                float stripe=Mathf.Pow(Mathf.Max(0,Mathf.Cos(t*39f+y*1.5f)),6);
                c=Color.Lerp(c,back,stripe*(kind==1?.58f:.27f)*Mathf.Sin(t*Mathf.PI));
                if(Mathf.Abs(y-.06f)<.10f)c=Color.Lerp(c,Hex("E7DCA4"),.42f);
                float jaw=k>sides/2?Mathf.SmoothStep(1,0,j/(float)lipRings):0;
                m.Vertex(new Vector3(Mathf.Cos(a)*rad*.23f,y*rad*depth,1-2*t),c,t*t*t*.22f,1,jaw,kind==3?1:0);
            }}
        for(int j=0;j<lipRings;j++){
            float jaw=Mathf.SmoothStep(1,0,j/(float)lipRings);
            lowerLip[j,0]=m.Vertex(m.points[j*sides],m.colors[j*sides],0,1,jaw);
            lowerLip[j,1]=m.Vertex(m.points[j*sides+sides/2],m.colors[j*sides+sides/2],0,1,jaw);
        }
        for(int j=0;j<rings;j++)for(int k=0;k<sides;k++){
            int next=(k+1)%sides;
            int a=j*sides+k,b=j*sides+next,c=(j+1)*sides+next,d=(j+1)*sides+k;
            if(j<lipRings&&k==sides/2){
                a=lowerLip[j,1];
                if(j+1<lipRings)d=lowerLip[j+1,1];
            }
            if(j<lipRings&&next==0){
                b=lowerLip[j,0];
                if(j+1<lipRings)c=lowerLip[j+1,0];
            }
            m.Quad(a,d,c,b);
        }
        Color cavity=Hex("392424");
        for(int j=0;j<lipRings;j++){
            Vector3 a=m.points[j*sides],b=m.points[j*sides+sides/2];
            Vector3 c=m.points[(j+1)*sides+sides/2],d=m.points[(j+1)*sides];
            float front=Mathf.SmoothStep(1,0,j/(float)lipRings);
            float rear=Mathf.SmoothStep(1,0,(j+1)/(float)lipRings);
            // Separate upper and lower lining so opening the jaw reveals a recessed surface.
            m.Quad(m.Vertex(a+Vector3.up*.002f,cavity),m.Vertex(d+Vector3.up*.002f,cavity),
                   m.Vertex(c+Vector3.up*.002f,cavity),m.Vertex(b+Vector3.up*.002f,cavity));
            m.Quad(m.Vertex(b-Vector3.up*.002f,cavity,0,0,front),m.Vertex(c-Vector3.up*.002f,cavity,0,0,rear),
                   m.Vertex(d-Vector3.up*.002f,cavity,0,0,rear),m.Vertex(a-Vector3.up*.002f,cavity,0,0,front));
        }
        for(int sign=-1;sign<=1;sign+=2){
            Vector3 root=new Vector3(0,0,-.86f);
            int a=m.Vertex(root,back,.15f),b=m.Vertex(new Vector3(0,sign*.48f,-1.43f),side,.56f),c=m.Vertex(new Vector3(0,sign*.085f,-1.24f),back,.41f);
            m.Tri(a,b,c);
            int f=m.Vertex(new Vector3(sign*.18f,0,.35f),side),g=m.Vertex(new Vector3(sign*.49f,-.14f,-.12f),back,.05f),h=m.Vertex(new Vector3(sign*.18f,-.11f,.12f),side);m.Tri(f,g,h);
            Vector3 eye=new Vector3(sign*.175f,.09f,.62f);
            m.Limb(eye,eye+Vector3.right*sign*.051f,.08f,.074f,side,Hex("F0CC77"),16);
            m.Limb(eye+Vector3.right*sign*.052f,eye+Vector3.right*sign*.057f,.048f,.047f,back,Hex("10232B"),16);
        }
        int x=m.Vertex(new Vector3(0,depth*.78f,.36f),back),y1=m.Vertex(new Vector3(0,depth*1.59f,-.32f),side,.08f),z=m.Vertex(new Vector3(0,depth*.42f,-.76f),back,.10f);
        m.Tri(x,y1,z);return m.Finish("Reef fish "+kind);
    }
}


