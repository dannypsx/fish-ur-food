using UnityEngine;

public sealed class LagoonWorld {
    public const float Edge=40f;
    const int ReefLayer=8;
    internal const int ReefMask=1<<ReefLayer;
    internal const float ContactSkin=.025f, CapsuleHalfSegment=.43f, CapsuleRadius=.35f;
    public static float Bed(float x,float z){return -7+1.4f*Mathf.Sin(.135f*x)+1.2f*Mathf.Cos(.17f*z)-Mathf.SmoothStep(0,5,Mathf.InverseLerp(4,30,z));}
    public static Color Tint(string hex){Color c;ColorUtility.TryParseHtmlString("#"+hex,out c);return c;}
    public static GameObject Model(string name,Mesh mesh,Material material,Transform parent=null){
        var g=new GameObject(name);g.transform.SetParent(parent,false);g.AddComponent<MeshFilter>().sharedMesh=mesh;g.AddComponent<MeshRenderer>().sharedMaterial=material;return g;
    }

    public static void Create(){
        BuildSun();
        BuildSeabed();
        PlaceReef();
        Physics.SyncTransforms();
        BuildWater();
        AddMarineSnow();
    }

    static void Capsule(Vector3 centre,Vector3 forward,float scale,out Vector3 tail,out Vector3 head,out float radius){
        Vector3 body=forward*(CapsuleHalfSegment*scale);
        tail=centre-body;head=centre+body;radius=scale*CapsuleRadius;
    }

    public static bool CanFit(Vector3 centre,Vector3 forward,float scale){
        Capsule(centre,forward,scale,out Vector3 tail,out Vector3 head,out float radius);
        return !Physics.CheckCapsule(tail,head,radius,ReefMask,QueryTriggerInteraction.Ignore);
    }

    public static Vector3 FindOpenWater(Vector3 position,float scale){
        Vector3 candidate=position;
        for(int i=0;i<9;i++){
            if(CanFit(candidate,Vector3.forward,scale))return candidate;
            candidate.y=Mathf.Min(candidate.y+.46f,-.62f);
        }
        float offset=position.x<0?-.7f:.7f;
        for(int i=0;i<11;i++){
            candidate.x=Mathf.Clamp(offset*i,-39,39);
            if(CanFit(candidate,Vector3.forward,scale))return candidate;
        }
        return new Vector3(0,-3.8f,-12);
    }

    public static Vector3 Swim(Vector3 position, Vector3 next, Vector3 forward, float scale) =>
        Swim(position, next, forward, scale, null);

    internal static Vector3 Swim(Vector3 position,Vector3 next,Vector3 forward,float scale,ReefClearance clearance){
        for(int i=0;i<3;i++){
            next.x=Mathf.Clamp(next.x,-39,39);next.z=Mathf.Clamp(next.z,-39,39);
            next.y=Mathf.Clamp(next.y,Bed(next.x,next.z)+.56f,-.55f);
            Vector3 motion=next-position;
            if(motion.sqrMagnitude<=.000001f)break;
            if(clearance != null && clearance.IsClear(position, next, scale)) return next;
            Capsule(position,forward,scale,out Vector3 tail,out Vector3 head,out float radius);
            float distance=motion.magnitude;
            Vector3 direction=motion/distance;
            if(!Physics.CapsuleCast(tail,head,radius,direction,out RaycastHit hit,distance+ContactSkin,ReefMask,QueryTriggerInteraction.Ignore))
                return CanFit(next,forward,scale)?next:position;
            float travelled=Mathf.Clamp(hit.distance-ContactSkin,0,distance);
            Vector3 contact=position+direction*travelled;
            if(travelled>0&&!CanFit(contact,forward,scale))break;
            position=contact;
            next=position+Vector3.ProjectOnPlane(direction*(distance-travelled),hit.normal);
        }
        return position;
    }

    public static Vector3 ClearCamera(Vector3 focus,Vector3 desired){
        Vector3 offset=desired-focus;
        float distance=offset.magnitude;
        if(distance<.01f)return desired;
        Vector3 direction=offset/distance;
        if(Physics.SphereCast(focus,.17f,direction,out RaycastHit hit,distance,ReefMask,QueryTriggerInteraction.Ignore))
            return focus+direction*Mathf.Max(.025f,hit.distance-.065f);
        return desired;
    }

    public static bool BlocksSight(Vector3 start,Vector3 end)
        => Physics.Linecast(start,end,ReefMask,QueryTriggerInteraction.Ignore);

    static void BuildSun(){
        Vector3 towardSun=new Vector3(-.39f,.82f,.42f).normalized;
        Shader.SetGlobalVector("_ReefSunDirection",towardSun);
        var sun=new GameObject("Reef sunlight").AddComponent<Light>();
        sun.type=LightType.Directional;
        sun.transform.rotation=Quaternion.LookRotation(-towardSun);
        sun.shadows=LightShadows.Soft;
        sun.shadowStrength=.85f;
        sun.shadowBias=.08f;
        sun.shadowNormalBias=.25f;
        sun.renderMode=LightRenderMode.ForcePixel;
        QualitySettings.shadows=ShadowQuality.All;
        QualitySettings.shadowDistance=40;
        QualitySettings.shadowResolution=ShadowResolution.High;
        QualitySettings.shadowCascades=2;
    }

    static void BuildSeabed(){
        const int side=121;
        var terrain=new ReefMesh();
        for(int z=0;z<side;z++){
            for(int x=0;x<side;x++){
                float wx=(x-60)*.76f,wz=(z-60)*.76f;
                float relief=(Mathf.PerlinNoise(wx*.58f+20,wz*.58f+20)-.5f)*.16f;
                terrain.Vertex(new Vector3(wx,Bed(wx,wz)+relief,wz),Color.white);
                if(x>0&&z>0){
                    int i=z*side+x;
                    terrain.Quad(i-side-1,i-1,i,i-side);
                }
            }
        }
        var sand=new Material(Resources.Load<Shader>("ReefEnvironment"));
        sand.SetFloat("_Sand",1);
        Model("Rippling sand flats",terrain.Finish("Nursery seabed"),sand);
    }

    static float Range(System.Random random,float low,float high){
        return Mathf.Lerp(low,high,(float)random.NextDouble());
    }

    static void PlaceReef(){
        string[] names={"LimestoneShelf","LimestoneBoulder","Staghorn","PlateCoral","TubeSponges","Seagrass","Kelp"};
        var kit=new GameObject[names.Length];
        for(int i=0;i<names.Length;i++)kit[i]=Resources.Load<GameObject>("ReefKit/"+names[i]);

        var reefMaterial=new Material(Resources.Load<Shader>("ReefEnvironment"));
        var grassMaterial=new Material(reefMaterial);
        grassMaterial.SetFloat("_Current",1);
        grassMaterial.SetColor("_Tint",Tint("8FE36C"));
        var kelpMaterial=new Material(grassMaterial);
        kelpMaterial.SetFloat("_Current",1.9f);
        kelpMaterial.SetColor("_Tint",Tint("7EEBAF"));
        var coralMaterials=new Material[3];
        string[] coralColors={"FF689B","62DDE7","FFC76F"};
        for(int i=0;i<coralMaterials.Length;i++){
            coralMaterials[i]=new Material(reefMaterial);
            coralMaterials[i].SetColor("_Tint",Tint(coralColors[i]));
            coralMaterials[i].SetFloat("_Coral",1);
            coralMaterials[i].SetFloat("_Glow",i==2?.25f:.36f);
        }
        var parent=new GameObject("Nursery reef formations").transform;
        var random=new System.Random(731);

        // Leave the nursery and first hunting route open. Larger formations frame it from either side.
        Vector2[] formations={
            new Vector2(-7,-12),new Vector2(7,-9),new Vector2(-8,-3),new Vector2(8,0),
            new Vector2(-13,8),new Vector2(12,9),new Vector2(-18,17),new Vector2(18,16),
            new Vector2(-9,25),new Vector2(10,26),new Vector2(1,34),new Vector2(-22,-14),
            new Vector2(24,-11),new Vector2(-27,5),new Vector2(27,5),new Vector2(-26,23),
            new Vector2(29,23),new Vector2(-16,-27),new Vector2(16,-26)
        };
        for(int i=0;i<formations.Length;i++){
            Vector2 center=formations[i];
            var formation=new GameObject("Reef formation "+(i+1)).transform;
            formation.SetParent(parent,false);
            float size=i<4?1f:1.6f;
            Place(kit[i%2],reefMaterial,formation,center.x,center.y,size*1.9f,-.24f,random);

            for(int j=0;j<8;j++){
                float angle=(j+Range(random,-.25f,.25f))*Mathf.PI*.25f;
                float distance=Range(random,j<3?1.15f:2.35f,3.85f)*size;
                float x=center.x+Mathf.Cos(angle)*distance;
                float z=center.y+Mathf.Sin(angle)*distance;
                if(j<3){
                    Place(kit[j%2],reefMaterial,formation,x,z,Range(random,.65f,1.25f)*size,-.19f,random);
                }else{
                    int kind=j==7?5:2+(i+j)%3;
                    Place(kit[kind],kind==5?grassMaterial:coralMaterials[(i+j)%3],formation,x,z,Range(random,.80f,1.55f)*size,-.10f,random);
                }
            }
            for(int j=0;j<8;j++){
                float x=center.x+Range(random,-3,3)*size;
                float z=center.y+Range(random,-3,3)*size;
                int kind=j<5?5:2+(i+j)%3;
                Place(kit[kind],kind==5?grassMaterial:coralMaterials[(i+j+1)%3],formation,x,z,Range(random,.48f,.91f)*size,-.04f,random);
            }
            if(i%2==0)Place(kit[6],kelpMaterial,formation,center.x+1.3f,center.y+2,Range(random,.80f,1.15f),-.12f,random);
        }

        // Connected limestone ledges form tall silhouettes on the far side of the hunting channel.
        Place(kit[1],reefMaterial,parent,-12,14,3.15f,-.15f,random);
        Place(kit[0],reefMaterial,parent,-11.5f,14.3f,2.4f,1.15f,random);
        Place(kit[0],reefMaterial,parent,-10.6f,14.3f,2.12f,2.8f,random);
        Place(kit[0],reefMaterial,parent,13,19,3.5f,.1f,random);
        Place(kit[1],reefMaterial,parent,13.2f,19.4f,2.6f,1.68f,random);
        Place(kit[0],reefMaterial,parent,12.3f,19.6f,2.2f,3.08f,random);
        Place(kit[3],coralMaterials[0],parent,12.5f,19.1f,1.32f,4.2f,random);
        BuildReefGlow(formations);
    }

    static void BuildReefGlow(Vector2[] formations){
        var glints=new ReefMesh();
        var random=new System.Random(483);
        Color[] colors={Tint("73FEFF"),Tint("FF83E0"),Tint("FFD078")};
        for(int group=0;group<formations.Length;group++){
            for(int mote=0;mote<12;mote++){
                float angle=Range(random,0,Mathf.PI*2),offset=Range(random,.85f,3.8f);
                float x=formations[group].x+Mathf.Cos(angle)*offset;
                float z=formations[group].y+Mathf.Sin(angle)*offset;
                float size=Range(random,.034f,.083f);
                var center=new Vector3(x,Bed(x,z)+Range(random,.4f,1.9f),z);
                Color color=colors[(mote+group)%colors.Length];
                int a=glints.Vertex(center,color,-size,-size),b=glints.Vertex(center,color,size,-size);
                int c=glints.Vertex(center,color,size,size),d=glints.Vertex(center,color,-size,size);
                glints.Quad(a,b,c,d);
            }
        }
        var material=new Material(Resources.Load<Shader>("ReefGlow"));
        Model("Glowing reef plankton",glints.Finish("Reef plankton"),material);
    }

    static void Place(GameObject asset,Material material,Transform parent,float x,float z,float size,float sink,System.Random random){
        if(!asset)return;
        var instance=Object.Instantiate(asset,parent);
        instance.name=asset.name;
        instance.transform.localPosition=new Vector3(x,Bed(x,z)+sink,z);
        instance.transform.localRotation=Quaternion.Euler(0,Range(random,0,360),0);
        instance.transform.localScale=Vector3.one*size;
        foreach(var renderer in instance.GetComponentsInChildren<MeshRenderer>()){
            renderer.sharedMaterial=material;
            if(material.GetFloat("_Current")>0){
                renderer.shadowCastingMode=UnityEngine.Rendering.ShadowCastingMode.Off;
            }else{
                var filter=renderer.GetComponent<MeshFilter>();
                if(!filter||!filter.sharedMesh)continue;
                renderer.gameObject.layer=ReefLayer;
                renderer.gameObject.AddComponent<MeshCollider>().sharedMesh=filter.sharedMesh;
            }
        }
    }

    static void BuildWater(){
        var surface=new ReefMesh();
        int a=surface.Vertex(new Vector3(-54,1,-54),Color.white),b=surface.Vertex(new Vector3(-54,1,54),Color.white);
        int c=surface.Vertex(new Vector3(54,1,54),Color.white),d=surface.Vertex(new Vector3(54,1,-54),Color.white);
        surface.Quad(a,b,c,d);
        Model("Refracted water surface",surface.Finish("Nursery water surface"),new Material(Resources.Load<Shader>("WaterSurface")));

        var shafts=new ReefMesh();
        var random=new System.Random(393);
        for(int i=0;i<54;i++){
            var top=i<18?new Vector3(Range(random,-13,8),.94f,Range(random,-5,14)):
                new Vector3(Range(random,-37,37),.94f,Range(random,-37,37));
            var bottom=top+new Vector3(6.2f,-13,-6.65f);
            var width=new Vector3(.70f,0,.64f)*Range(random,.25f,1.65f);
            int left=shafts.Vertex(top-width,Color.black),mid=shafts.Vertex(top,Color.white),right=shafts.Vertex(top+width,Color.black);
            int lo=shafts.Vertex(bottom-width*1.8f,Color.black),center=shafts.Vertex(bottom,Color.white),hi=shafts.Vertex(bottom+width*1.8f,Color.black);
            shafts.Quad(left,mid,center,lo);shafts.Quad(mid,right,hi,center);
        }
        Model("Filtered sunlight",shafts.Finish("Light shafts"),new Material(Resources.Load<Shader>("SunColumns")));
    }

    static void AddMarineSnow(){
        var obj=new GameObject("Marine snow");
        obj.transform.position=new Vector3(0,-4.8f,0);
        var particles=obj.AddComponent<ParticleSystem>();
        particles.Stop(true,ParticleSystemStopBehavior.StopEmittingAndClear);
        particles.useAutoRandomSeed=false;
        particles.randomSeed=194;
        var main=particles.main;
        main.loop=true;
        main.duration=18;
        main.prewarm=true;
        main.startLifetime=new ParticleSystem.MinMaxCurve(10,18);
        main.startSpeed=0;
        main.startSize=new ParticleSystem.MinMaxCurve(.012f,.046f);
        main.startColor=new Color(.73f,.86f,.76f,.23f);
        main.maxParticles=1700;
        var shape=particles.shape;
        shape.shapeType=ParticleSystemShapeType.Box;
        shape.scale=new Vector3(78,11,78);
        var emission=particles.emission;
        emission.rateOverTime=115;
        var drift=particles.velocityOverLifetime;
        drift.enabled=true;
        drift.x=new ParticleSystem.MinMaxCurve(.035f,.11f);
        drift.y=new ParticleSystem.MinMaxCurve(-.035f,.03f);
        drift.z=new ParticleSystem.MinMaxCurve(.015f,.065f);
        var renderer=obj.GetComponent<ParticleSystemRenderer>();
        renderer.sharedMaterial=new Material(Resources.Load<Shader>("Plume"));
        renderer.maxParticleSize=.009f;
        particles.Play();
    }
}
